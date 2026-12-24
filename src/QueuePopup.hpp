#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>

class QueuePopup : public geode::Popup {
public:
    static QueuePopup* create();

private:
    bool init();
    void refresh();
    void watch(float);
    void addButton(cocos2d::CCMenu* menu, char const* text, cocos2d::CCPoint pos, float scale, geode::Function<void()> action);

    cocos2d::CCNode* m_content = nullptr;
    int m_page = 0;
    int m_shown = -1;
};
