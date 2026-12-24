#include "QueuePopup.hpp"
#include "ChatPoller.hpp"
#include <Geode/ui/GeodeUI.hpp>
#include <algorithm>

using namespace geode::prelude;

constexpr int PER_PAGE = 5;

QueuePopup* QueuePopup::create() {
    auto popup = new QueuePopup();
    if (popup->init()) {
        popup->autorelease();
        return popup;
    }
    delete popup;
    return nullptr;
}

bool QueuePopup::init() {
    if (!Popup::init(400.f, 270.f)) return false;
    this->setTitle("Chat Levels");
    m_content = CCNode::create();
    m_mainLayer->addChild(m_content);
    this->refresh();
    this->schedule(schedule_selector(QueuePopup::watch), 0.5f);
    return true;
}

void QueuePopup::watch(float) {
    if (m_shown != ChatPoller::get()->revision()) this->refresh();
}

void QueuePopup::addButton(CCMenu* menu, char const* text, CCPoint pos, float scale, geode::Function<void()> action) {
    auto sprite = ButtonSprite::create(text);
    sprite->setScale(scale);
    auto button = CCMenuItemExt::createSpriteExtra(sprite,
        [action = std::move(action)](CCMenuItemSpriteExtra*) mutable { action(); });
    button->setPosition(pos);
    menu->addChild(button);
}

void QueuePopup::refresh() {
    auto poller = ChatPoller::get();
    m_shown = poller->revision();
    m_content->removeAllChildren();

    auto menu = CCMenu::create();
    menu->setPosition({ 0.f, 0.f });
    m_content->addChild(menu);

    auto addLabel = [this](std::string const& text, CCPoint pos, float scale, float maxWidth) {
        auto label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
        label->setPosition(pos);
        label->limitLabelWidth(maxWidth, scale, 0.1f);
        m_content->addChild(label);
    };

    auto const& queue = poller->queue();
    int pages = std::max(1, (static_cast<int>(queue.size()) + PER_PAGE - 1) / PER_PAGE);
    m_page = std::clamp(m_page, 0, pages - 1);

    addLabel(poller->status(), { 200.f, 228.f }, 0.35f, 360.f);

    if (queue.empty()) addLabel("No levels yet", { 200.f, 140.f }, 0.5f, 300.f);

    for (int row = 0; row < PER_PAGE; row++) {
        int index = m_page * PER_PAGE + row;
        if (index >= static_cast<int>(queue.size())) break;
        auto level = queue[index];
        float y = 200.f - row * 30.f;

        addLabel(fmt::format("{}. {}  ({})", index + 1, level.id, level.author), { 148.f, y }, 0.4f, 250.f);

        addButton(menu, "Play", { 312.f, y }, 0.55f, [this, id = level.id] {
            auto search = GJSearchObject::create(SearchType::Search, std::to_string(id));
            auto scene = LevelBrowserLayer::scene(search);
            this->onClose(nullptr);
            CCDirector::get()->pushScene(CCTransitionFade::create(0.5f, scene));
        });
        addButton(menu, "X", { 364.f, y }, 0.55f, [this, id = level.id] {
            // wait a frame so the button is not deleted while it is being clicked
            Loader::get()->queueInMainThread([self = Ref(this), id] {
                ChatPoller::get()->remove(id);
                self->refresh();
            });
        });
    }

    auto later = [this](geode::Function<void()> change) {
        Loader::get()->queueInMainThread([self = Ref(this), change = std::move(change)]() mutable {
            change();
            self->refresh();
        });
    };

    addLabel(fmt::format("Page {}/{}", m_page + 1, pages), { 200.f, 48.f }, 0.35f, 100.f);
    addButton(menu, "<", { 130.f, 48.f }, 0.5f, [this, later] { later([this] { m_page--; }); });
    addButton(menu, ">", { 270.f, 48.f }, 0.5f, [this, later] { later([this] { m_page++; }); });

    addButton(menu, poller->running() ? "Stop" : "Start", { 80.f, 20.f }, 0.65f, [later] {
        later([] {
            auto p = ChatPoller::get();
            p->running() ? p->stop() : p->start();
        });
    });
    addButton(menu, "Settings", { 200.f, 20.f }, 0.65f, [] { openSettingsPopup(Mod::get()); });
    addButton(menu, "Clear", { 320.f, 20.f }, 0.65f, [later] {
        later([] { ChatPoller::get()->clear(); });
    });
}
