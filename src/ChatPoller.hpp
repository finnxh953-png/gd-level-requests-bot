#pragma once
#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/async.hpp>
#include <set>

struct QueuedLevel {
    int id;
    std::string author;
};

// Lives for the whole game, so chat is still read while you play
class ChatPoller : public cocos2d::CCObject {
public:
    static ChatPoller* get();
    void start();
    void stop();
    void remove(int id);
    void clear();
    bool running() const { return m_running; }
    int revision() const { return m_revision; }
    std::string const& status() const { return m_status; }
    std::vector<QueuedLevel> const& queue() const { return m_queue; }

private:
    ChatPoller();
    void tick(float);
    void requestChatID();
    void requestMessages();
    void handleMessages(matjson::Value const& json);
    void fail(std::string const& why);
    void setStatus(std::string const& text);
    void save();

    geode::async::TaskHolder<geode::utils::web::WebResponse> m_request;
    std::vector<QueuedLevel> m_queue;
    std::set<int> m_seen;
    std::string m_chatID, m_pageToken, m_videoID;
    std::string m_status = "Not connected";
    float m_wait = 0.f;
    int m_revision = 0;
    bool m_running = false;
    bool m_busy = false;
};
