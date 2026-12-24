#include "ChatPoller.hpp"
#include "Parse.hpp"
#include <matjson/std.hpp>
#include <algorithm>

using namespace geode::prelude;

ChatPoller* ChatPoller::get() {
    static auto instance = new ChatPoller(); // never freed on purpose
    return instance;
}

ChatPoller::ChatPoller() {
    auto ids = Mod::get()->getSavedValue<std::vector<int>>("ids");
    auto names = Mod::get()->getSavedValue<std::vector<std::string>>("names");
    for (size_t i = 0; i < ids.size(); i++) {
        m_queue.push_back({ ids[i], i < names.size() ? names[i] : "?" });
        m_seen.insert(ids[i]);
    }
}

void ChatPoller::start() {
    if (m_running) return;
    auto video = findVideoID(Mod::get()->getSettingValue<std::string>("stream-link"));
    if (Mod::get()->getSettingValue<std::string>("api-key").empty()) return setStatus("Add your API key in Settings");
    if (video.empty()) return setStatus("Add your livestream link in Settings");

    if (video != m_videoID) {
        m_videoID = video;
        m_chatID.clear();
        m_pageToken.clear();
    }
    m_running = true;
    m_wait = 0.f;
    setStatus("Connecting...");
    CCScheduler::get()->scheduleSelector(schedule_selector(ChatPoller::tick), this, 1.f, false);
}

void ChatPoller::stop() {
    m_running = false;
    m_busy = false;
    m_request.cancel();
    CCScheduler::get()->unscheduleSelector(schedule_selector(ChatPoller::tick), this);
    setStatus("Stopped");
}

void ChatPoller::tick(float) {
    if (!m_running || m_busy) return;
    m_wait -= 1.f;
    if (m_wait > 0.f) return;
    m_busy = true;
    if (m_chatID.empty()) requestChatID();
    else requestMessages();
}

static std::string apiError(web::WebResponse const& res) {
    auto parsed = res.json();
    if (parsed) {
        auto json = parsed.unwrap();
        auto message = json["error"]["message"].asString();
        if (message) return message.unwrap();
    }
    return fmt::format("Request failed (code {})", res.code());
}

void ChatPoller::requestChatID() {
    auto req = web::WebRequest();
    req.param("part", "liveStreamingDetails");
    req.param("id", m_videoID);
    req.param("key", Mod::get()->getSettingValue<std::string>("api-key"));

    m_request.spawn(req.get("https://www.googleapis.com/youtube/v3/videos"), [this](web::WebResponse res) {
        m_busy = false;
        if (!res.ok()) return fail(apiError(res));
        auto parsed = res.json();
        if (!parsed) return fail("Bad reply from YouTube");
        auto json = parsed.unwrap();
        auto chat = json["items"][0]["liveStreamingDetails"]["activeLiveChatId"].asString();
        if (!chat) return fail("No live chat found. Is the stream live?");
        m_chatID = chat.unwrap();
        m_wait = 0.f;
        setStatus("Connected! Reading chat");
    });
}

void ChatPoller::requestMessages() {
    auto req = web::WebRequest();
    req.param("part", "snippet,authorDetails");
    req.param("liveChatId", m_chatID);
    req.param("maxResults", "200");
    req.param("key", Mod::get()->getSettingValue<std::string>("api-key"));
    if (!m_pageToken.empty()) req.param("pageToken", m_pageToken);

    m_request.spawn(req.get("https://www.googleapis.com/youtube/v3/liveChat/messages"), [this](web::WebResponse res) {
        m_busy = false;
        if (!res.ok()) return fail(apiError(res));
        auto parsed = res.json();
        if (!parsed) return fail("Bad reply from YouTube");
        handleMessages(parsed.unwrap());
    });
}

void ChatPoller::handleMessages(matjson::Value const& json) {
    bool commandOnly = Mod::get()->getSettingValue<bool>("require-command");
    int added = 0;

    if (auto items = json.get("items")) {
        for (auto const& item : items.unwrap()) {
            auto text = item.get("snippet")
                .andThen([](auto const& s) { return s.get("displayMessage"); })
                .andThen([](auto const& s) { return s.asString(); });
            if (!text) continue;
            std::string message = text.unwrap();
            if (commandOnly && message.rfind("!lvl", 0) != 0) continue;

            std::string author = "viewer";
            auto name = item.get("authorDetails")
                .andThen([](auto const& a) { return a.get("displayName"); })
                .andThen([](auto const& a) { return a.asString(); });
            if (name) author = name.unwrap();

            for (int id : findLevelIDs(message)) {
                if (m_queue.size() >= 200 || !m_seen.insert(id).second) continue;
                m_queue.push_back({ id, author });
                added++;
            }
        }
    }

    if (auto token = json.get("nextPageToken").andThen([](auto const& v) { return v.asString(); })) {
        m_pageToken = token.unwrap();
    }

    float wait = static_cast<float>(Mod::get()->getSettingValue<int64_t>("poll-seconds"));
    if (auto ms = json.get("pollingIntervalMillis").andThen([](auto const& v) { return v.asInt(); })) {
        wait = std::max(wait, ms.unwrap() / 1000.f);
    }
    m_wait = wait;

    if (added > 0) {
        save();
        m_revision++;
        if (!PlayLayer::get()) {
            Notification::create(fmt::format("{} new level(s) from chat", added), NotificationIcon::Success)->show();
        }
    }
    if (json.contains("offlineAt")) fail("The stream has ended");
}

void ChatPoller::fail(std::string const& why) {
    // Stop on errors so a bad key or ended stream does not waste quota
    stop();
    setStatus(why);
    log::warn("{}", why);
    Notification::create("Chat Levels stopped", NotificationIcon::Error)->show();
}

void ChatPoller::setStatus(std::string const& text) {
    m_status = text;
    m_revision++;
}

void ChatPoller::remove(int id) {
    std::erase_if(m_queue, [id](auto const& level) { return level.id == id; });
    save();
    m_revision++;
}

void ChatPoller::clear() {
    m_queue.clear();
    save();
    m_revision++;
}

void ChatPoller::save() {
    std::vector<int> ids;
    std::vector<std::string> names;
    for (auto const& level : m_queue) {
        ids.push_back(level.id);
        names.push_back(level.author);
    }
    Mod::get()->setSavedValue("ids", ids);
    Mod::get()->setSavedValue("names", names);
}
