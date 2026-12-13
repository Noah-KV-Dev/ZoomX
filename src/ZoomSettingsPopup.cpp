#include "ZoomSettingsPopup.hpp"

ZoomSettingsPopup* ZoomSettingsPopup::create()
{
    auto ret = new ZoomSettingsPopup();
    if (ret && ret->init())
    {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool ZoomSettingsPopup::init()
{
    if (!Popup::init(410.f, 275.f, "GJ_square01.png"))
        return false;

    this->setTitle("ZoomX Settings");
    m_title->setScale(0.75f);
    this->scheduleUpdate();

    auto winSize = m_mainLayer->getContentSize();

    // Subtitle badge
    auto sub = CCLabelBMFont::create("PRO CAMERA & INSPECTION SUITE", "goldFont.fnt");
    sub->setScale(0.38f);
    sub->setPosition(ccp(winSize.width / 2.f, winSize.height - 34.f));
    m_mainLayer->addChild(sub);

    // Tab bar
    auto tabMenu = CCMenu::create();
    tabMenu->setPosition(ccp(winSize.width / 2.f, winSize.height - 58.f));
    m_mainLayer->addChild(tabMenu);

    const char* tabNames[3] = { "General", "HUD & Style", "Camera" };
    for (int i = 0; i < 3; i++)
    {
        auto spr = ButtonSprite::create(tabNames[i], 85, true, "bigFont.fnt", "GJ_button_04.png", 24.f, 0.45f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(ZoomSettingsPopup::onTabBtn));
        btn->setTag(i);
        btn->setPosition(ccp((i - 1) * 105.f, 0.f));
        tabMenu->addChild(btn);
        tabButtons.push_back(btn);
    }

    // Inner dark panel
    auto panelBg = CCScale9Sprite::create("square02b_001.png");
    panelBg->setColor(ccc3(0, 0, 0));
    panelBg->setOpacity(95);
    panelBg->setContentSize(ccp(376.f, 162.f));
    panelBg->setPosition(ccp(winSize.width / 2.f, 122.f));
    m_mainLayer->addChild(panelBg);

    contentContainer = CCNode::create();
    contentContainer->setContentSize(panelBg->getContentSize());
    contentContainer->setPosition(panelBg->getPosition() - panelBg->getContentSize() / 2.f);
    m_mainLayer->addChild(contentContainer);

    // Bottom utility buttons
    auto bottomMenu = CCMenu::create();
    bottomMenu->setPosition(ccp(winSize.width / 2.f, 24.f));
    m_mainLayer->addChild(bottomMenu);

    auto resetHudSpr = ButtonSprite::create("Reset HUD Pos", 105, true, "bigFont.fnt", "GJ_button_05.png", 22.f, 0.4f);
    auto resetHudBtn = CCMenuItemSpriteExtra::create(resetHudSpr, this, menu_selector(ZoomSettingsPopup::onResetHudPos));
    resetHudBtn->setPosition(ccp(-75.f, 0.f));
    bottomMenu->addChild(resetHudBtn);

    auto resetAllSpr = ButtonSprite::create("Reset Defaults", 105, true, "bigFont.fnt", "GJ_button_06.png", 22.f, 0.4f);
    auto resetAllBtn = CCMenuItemSpriteExtra::create(resetAllSpr, this, menu_selector(ZoomSettingsPopup::onResetDefaults));
    resetAllBtn->setPosition(ccp(75.f, 0.f));
    bottomMenu->addChild(resetAllBtn);

    selectTab(0);
    return true;
}

void ZoomSettingsPopup::onTabBtn(CCObject* sender)
{
    selectTab(sender->getTag());
}

void ZoomSettingsPopup::onToggleBtn(CCObject* sender)
{
    auto item = static_cast<CCMenuItemToggler*>(sender);
    if (auto keyObj = static_cast<CCString*>(item->getUserObject("setting-key"_spr)))
    {
        bool nextState = !item->isToggled();
        Mod::get()->setSettingValue<bool>(keyObj->getCString(), nextState);
    }
}

void ZoomSettingsPopup::update(float dt)
{
    for (auto& entry : sliders)
    {
        if (!entry.slider || !entry.valLbl)
            continue;

        float norm = std::clamp(entry.slider->getThumb()->getValue(), 0.f, 1.f);
        float mapped = entry.minVal + norm * (entry.maxVal - entry.minVal);
        float prev = static_cast<float>(Mod::get()->getSettingValue<double>(entry.key));
        if (std::abs(mapped - prev) > 0.001f)
        {
            Mod::get()->setSettingValue<double>(entry.key, static_cast<double>(mapped));
            entry.valLbl->setString(fmt::format("{:.2f}{}", mapped, entry.suffix).c_str());
        }
    }
}

void ZoomSettingsPopup::selectTab(int tab)
{
    currentTab = tab;
    for (int i = 0; i < static_cast<int>(tabButtons.size()); i++)
    {
        auto spr = static_cast<ButtonSprite*>(tabButtons[i]->getNormalImage());
        spr->updateBGImage(i == tab ? "GJ_button_01.png" : "GJ_button_04.png");
    }

    sliders.clear();
    contentContainer->removeAllChildren();
    float y = contentContainer->getContentHeight() - 20.f;

    if (tab == 0)
    {
        addToggle(contentContainer, y, "enabled", "Enable ZoomX", "Master switch for pause zooming");
        addToggle(contentContainer, y, "show-pause-menu-btn", "Pause Menu Quick-Toggle", "Adds HUD toggle button inside pause menu");
        addToggle(contentContainer, y, "show-main-menu-btn", "Main Menu Settings Button", "Shows ZoomX icon beside Geode/Globed");
        addToggle(contentContainer, y, "auto-hide-pause", "Auto-Hide Pause Menu", "Fades pause buttons out when zoomed > 100%");
        addToggle(contentContainer, y, "always-hide-pause", "Always Hide Pause Menu", "Hides pause menu immediately upon pausing");
    }
    else if (tab == 1)
    {
        addToggle(contentContainer, y, "show-hud", "Show Floating Pro HUD", "Displays live zoom %, presets, and controls");
        addToggle(contentContainer, y, "hud-presets", "Quick Preset Pills", "Show 1x, 2x, 4x, 8x instant zoom buttons");
        addSlider(contentContainer, y, "hud-scale", "HUD Scale", 0.5f, 1.8f, "x");
        addSlider(contentContainer, y, "hud-opacity", "HUD Background Opacity", 0.2f, 1.0f, "");
    }
    else if (tab == 2)
    {
        addToggle(contentContainer, y, "smooth-zoom", "Smooth Camera Interpolation", "Fluid exponential zoom & pan easing");
        addToggle(contentContainer, y, "zoom-with-scroll", "Mouse Scroll Zoom", "Zoom smoothly toward mouse cursor");
        addToggle(contentContainer, y, "allow-panning", "Drag & WASD/Arrow Panning", "Move camera via mouse drag or keyboard");
        addSlider(contentContainer, y, "scroll-sensitivity", "Scroll Speed", 0.02f, 0.40f, "");
        addSlider(contentContainer, y, "max-zoom", "Max Zoom Multiplier", 2.0f, 30.0f, "x");
    }
}

void ZoomSettingsPopup::addToggle(CCNode* parent, float& y, const std::string& key, const std::string& label, const std::string& desc)
{
    auto menu = CCMenu::create();
    menu->setPosition(ccp(22.f, y));
    parent->addChild(menu);

    bool val = Mod::get()->getSettingValue<bool>(key);
    auto toggler = CCMenuItemToggler::createWithStandardSprites(
        this,
        menu_selector(ZoomSettingsPopup::onToggleBtn),
        0.65f
    );
    toggler->toggle(val);
    toggler->setUserObject("setting-key"_spr, CCString::create(key));
    menu->addChild(toggler);

    auto titleLbl = CCLabelBMFont::create(label.c_str(), "bigFont.fnt");
    titleLbl->setAnchorPoint(ccp(0.f, 0.5f));
    titleLbl->setScale(0.38f);
    titleLbl->setPosition(ccp(42.f, y + 4.f));
    parent->addChild(titleLbl);

    auto descLbl = CCLabelBMFont::create(desc.c_str(), "chatFont.fnt");
    descLbl->setAnchorPoint(ccp(0.f, 0.5f));
    descLbl->setScale(0.55f);
    descLbl->setColor(ccc3(190, 190, 200));
    descLbl->setPosition(ccp(42.f, y - 7.f));
    parent->addChild(descLbl);

    y -= 30.f;
}

void ZoomSettingsPopup::addSlider(CCNode* parent, float& y, const std::string& key, const std::string& label, float minVal, float maxVal, const std::string& suffix)
{
    float current = static_cast<float>(Mod::get()->getSettingValue<double>(key));

    auto titleLbl = CCLabelBMFont::create(label.c_str(), "bigFont.fnt");
    titleLbl->setAnchorPoint(ccp(0.f, 0.5f));
    titleLbl->setScale(0.36f);
    titleLbl->setPosition(ccp(16.f, y));
    parent->addChild(titleLbl);

    auto valLbl = CCLabelBMFont::create(fmt::format("{:.2f}{}", current, suffix).c_str(), "goldFont.fnt");
    valLbl->setAnchorPoint(ccp(1.f, 0.5f));
    valLbl->setScale(0.42f);
    valLbl->setPosition(ccp(360.f, y));
    parent->addChild(valLbl);

    auto slider = Slider::create(this, nullptr, 0.65f);
    slider->setPosition(ccp(245.f, y));
    slider->setValue((current - minVal) / (maxVal - minVal));
    parent->addChild(slider);

    sliders.push_back({ slider, valLbl, key, minVal, maxVal, suffix });

    y -= 29.f;
}

void ZoomSettingsPopup::onResetHudPos(CCObject*)
{
    Mod::get()->setSavedValue<float>("positions/zoom-hud.x", 24.f);
    Mod::get()->setSavedValue<float>("positions/zoom-hud.y", 24.f);
    FLAlertLayer::create("ZoomX", "HUD position reset to bottom-left corner.", "OK")->show();
}

void ZoomSettingsPopup::onResetDefaults(CCObject*)
{
    Mod::get()->setSettingValue<bool>("enabled", true);
    Mod::get()->setSettingValue<bool>("show-main-menu-btn", true);
    Mod::get()->setSettingValue<bool>("show-pause-menu-btn", true);
    Mod::get()->setSettingValue<bool>("show-hud", true);
    Mod::get()->setSettingValue<bool>("hud-presets", true);
    Mod::get()->setSettingValue<bool>("smooth-zoom", true);
    Mod::get()->setSettingValue<double>("hud-opacity", 0.85);
    Mod::get()->setSettingValue<double>("hud-scale", 1.0);
    Mod::get()->setSettingValue<bool>("zoom-with-scroll", true);
    Mod::get()->setSettingValue<double>("scroll-sensitivity", 0.12);
    Mod::get()->setSettingValue<double>("button-zoom-step", 0.5);
    Mod::get()->setSettingValue<bool>("zoom-with-touch", true);
    Mod::get()->setSettingValue<bool>("allow-panning", true);
    Mod::get()->setSettingValue<double>("max-zoom", 12.0);
    Mod::get()->setSettingValue<bool>("no-zoom-limit", false);
    Mod::get()->setSettingValue<bool>("auto-hide-pause", true);
    Mod::get()->setSettingValue<bool>("always-hide-pause", false);

    selectTab(currentTab);
    FLAlertLayer::create("ZoomX", "All ZoomX settings restored to defaults.", "OK")->show();
}
