#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include "QueuePopup.hpp"

using namespace geode::prelude;

class $modify(ChatLevelsMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto sprite = ButtonSprite::create("Chat");
        sprite->setScale(0.8f);
        auto button = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(ChatLevelsMenu::onChatLevels));

        auto size = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        button->setPosition({ 45.f, size.height / 2.f });
        menu->addChild(button);
        this->addChild(menu, 10);
        return true;
    }

    void onChatLevels(CCObject*) {
        QueuePopup::create()->show();
    }
};
