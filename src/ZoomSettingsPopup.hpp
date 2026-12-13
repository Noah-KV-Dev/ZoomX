#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

class ZoomSettingsPopup : public geode::Popup
{
protected:
    struct SliderEntry
    {
        Slider* slider = nullptr;
        CCLabelBMFont* valLbl = nullptr;
        std::string key;
        float minVal = 0.f;
        float maxVal = 1.f;
        std::string suffix;
    };

    CCNode* contentContainer = nullptr;
    int currentTab = 0;
    std::vector<CCMenuItemSpriteExtra*> tabButtons;
    std::vector<SliderEntry> sliders;

    bool init();
    void update(float dt) override;
    void selectTab(int tab);
    void onTabBtn(CCObject* sender);
    void onToggleBtn(CCObject* sender);
    void onResetDefaults(CCObject* sender);
    void onResetHudPos(CCObject* sender);

    void addToggle(CCNode* parent, float& y, const std::string& key, const std::string& label, const std::string& desc);
    void addSlider(CCNode* parent, float& y, const std::string& key, const std::string& label, float minVal, float maxVal, const std::string& suffix);

public:
    static ZoomSettingsPopup* create();
};
