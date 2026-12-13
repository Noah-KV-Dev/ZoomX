#include "ZoomControl.hpp"
#include "ZoomInterceptNode.hpp"
#include "ZoomSettingsPopup.hpp"

bool ZoomControl::init()
{
    if (!CCLayer::init())
        return false;

    this->setPosition(ccp(
        Mod::get()->getSavedValue<float>("positions/zoom-hud.x", 24.f),
        Mod::get()->getSavedValue<float>("positions/zoom-hud.y", 24.f)
    ));
    this->setContentSize(ccp(138.f, 88.f));
    this->setTouchEnabled(true);
    this->scheduleUpdate();

    // Sleek dark glass body
    bg = CCScale9Sprite::create("square02b_001.png");
    bg->setColor(ccc3(14, 16, 22));
    bg->setContentSize(this->getContentSize());
    bg->setAnchorPoint(ccp(0, 0));
    bg->setPosition(ccp(0, 0));
    this->addChild(bg);

    // Draggable top header bar
    headerBg = CCScale9Sprite::create("square02b_001.png");
    headerBg->setColor(ccc3(32, 38, 52));
    headerBg->setContentSize(ccp(138.f, 18.f));
    headerBg->setAnchorPoint(ccp(0, 1.f));
    headerBg->setPosition(ccp(0.f, 88.f));
    this->addChild(headerBg);

    titleLbl = CCLabelBMFont::create("ZOOMX HUD", "bigFont.fnt");
    titleLbl->setScale(0.28f);
    titleLbl->setColor(ccc3(120, 220, 255));
    titleLbl->setAnchorPoint(ccp(0.f, 0.5f));
    titleLbl->setPosition(ccp(7.f, 79.f));
    this->addChild(titleLbl);

    // Live zoom readout & coordinates
    zoomLbl = CCLabelBMFont::create("100%", "bigFont.fnt");
    zoomLbl->setScale(0.52f);
    zoomLbl->setPosition(ccp(69.f, 56.f));
    this->addChild(zoomLbl);

    coordLbl = CCLabelBMFont::create("POS: 0, 0", "chatFont.fnt");
    coordLbl->setScale(0.50f);
    coordLbl->setColor(ccc3(170, 180, 195));
    coordLbl->setPosition(ccp(69.f, 41.f));
    this->addChild(coordLbl);

    // Primary control buttons (-, +, Reset, Settings, Close)
    mainMenu = CCMenu::create();
    mainMenu->setPosition(ccp(0, 0));
    this->addChild(mainMenu);

    auto outSpr = CCSprite::createWithSpriteFrameName("GJ_zoomOutBtn_001.png");
    outSpr->setScale(0.45f);
    auto outBtn = CCMenuItemSpriteExtra::create(outSpr, this, menu_selector(ZoomControl::onZoomOut));
    outBtn->setPosition(ccp(22.f, 56.f));
    mainMenu->addChild(outBtn);

    auto inSpr = CCSprite::createWithSpriteFrameName("GJ_zoomInBtn_001.png");
    inSpr->setScale(0.45f);
    auto inBtn = CCMenuItemSpriteExtra::create(inSpr, this, menu_selector(ZoomControl::onZoomIn));
    inBtn->setPosition(ccp(116.f, 56.f));
    mainMenu->addChild(inBtn);

    // Header mini buttons (Settings gear & Hide HUD X)
    auto gearSpr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
    gearSpr->setScale(0.26f);
    auto gearBtn = CCMenuItemSpriteExtra::create(gearSpr, this, menu_selector(ZoomControl::onOpenSettings));
    gearBtn->setPosition(ccp(113.f, 79.f));
    mainMenu->addChild(gearBtn);

    auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
    closeSpr->setScale(0.26f);
    auto closeBtn = CCMenuItemSpriteExtra::create(closeSpr, this, menu_selector(ZoomControl::onHideHud));
    closeBtn->setPosition(ccp(129.f, 79.f));
    mainMenu->addChild(closeBtn);

    // Quick preset pills (1x, 2x, 4x, 8x)
    presetMenu = CCMenu::create();
    presetMenu->setPosition(ccp(69.f, 17.f));
    this->addChild(presetMenu);

    const float presets[4] = { 0.f, 1.f, 3.f, 7.f };
    const char* labels[4] = { "1x", "2x", "4x", "8x" };
    for (int i = 0; i < 4; i++)
    {
        auto pSpr = ButtonSprite::create(labels[i], 24, true, "bigFont.fnt", "GJ_button_04.png", 18.f, 0.34f);
        auto pBtn = CCMenuItemSpriteExtra::create(pSpr, this, menu_selector(ZoomControl::onPresetZoom));
        pBtn->setTag(static_cast<int>(presets[i] * 100));
        pBtn->setPosition(ccp((i - 1.5f) * 32.f, 0.f));
        presetMenu->addChild(pBtn);
    }

    return true;
}

void ZoomControl::registerWithTouchDispatcher()
{
    CCTouchDispatcher::get()->addTargetedDelegate(this, -505, true);
}

bool ZoomControl::ccTouchBegan(CCTouch* pTouch, CCEvent* pEvent)
{
    if (!this->isVisible())
        return false;

    auto localPos = this->convertTouchToNodeSpace(pTouch);
    CCRect headerZone = CCRectMake(0.f, getContentHeight() - 20.f, getContentWidth() - 32.f, 20.f);

    if (headerZone.containsPoint(localPos))
    {
        isDragging = true;
        dragOffset = this->getPosition() - pTouch->getLocation();
        return true;
    }
    return false;
}

void ZoomControl::ccTouchMoved(CCTouch* pTouch, CCEvent* pEvent)
{
    if (isDragging)
        this->setPosition(pTouch->getLocation() + dragOffset);
}

void ZoomControl::ccTouchEnded(CCTouch* pTouch, CCEvent* pEvent)
{
    if (isDragging)
    {
        isDragging = false;
        Mod::get()->setSavedValue<float>("positions/zoom-hud.x", this->getPositionX());
        Mod::get()->setSavedValue<float>("positions/zoom-hud.y", this->getPositionY());
    }
}

void ZoomControl::update(float dt)
{
    bool enabled = Mod::get()->getSettingValue<bool>("enabled");
    bool showHud = Mod::get()->getSettingValue<bool>("show-hud");
    this->setVisible(enabled && showHud);

    float scale = static_cast<float>(Mod::get()->getSettingValue<double>("hud-scale"));
    this->setScale(scale);

    float opacity = static_cast<float>(Mod::get()->getSettingValue<double>("hud-opacity"));
    bg->setOpacity(static_cast<GLubyte>(opacity * 255.f));
    headerBg->setOpacity(static_cast<GLubyte>(std::min(1.f, opacity + 0.1f) * 255.f));

    bool showPresets = Mod::get()->getSettingValue<bool>("hud-presets");
    presetMenu->setVisible(showPresets);

    auto intercept = ZoomInterceptNode::get();
    if (!intercept)
    {
        this->removeFromParent();
        return;
    }

    int pct = static_cast<int>(std::round((intercept->getZoom() + 1.f) * 100.f));
    zoomLbl->setString(fmt::format("{}%", pct).c_str());
    zoomLbl->limitLabelWidth(64.f, 0.52f, 0.25f);

    auto pos = intercept->getPreviewPos();
    coordLbl->setString(fmt::format("CAM: {}, {}", static_cast<int>(pos.x), static_cast<int>(pos.y)).c_str());
}

void ZoomControl::onZoomIn(CCObject*)
{
    if (auto intercept = ZoomInterceptNode::get())
    {
        float step = static_cast<float>(Mod::get()->getSettingValue<double>("button-zoom-step"));
        intercept->setTargetZoom(intercept->getTargetZoom() + step);
    }
}

void ZoomControl::onZoomOut(CCObject*)
{
    if (auto intercept = ZoomInterceptNode::get())
    {
        float step = static_cast<float>(Mod::get()->getSettingValue<double>("button-zoom-step"));
        intercept->setTargetZoom(intercept->getTargetZoom() - step);
    }
}

void ZoomControl::onResetZoom(CCObject*)
{
    if (auto intercept = ZoomInterceptNode::get())
        intercept->setTargetZoom(0.f);
}

void ZoomControl::onPresetZoom(CCObject* sender)
{
    if (auto intercept = ZoomInterceptNode::get())
    {
        float target = static_cast<float>(sender->getTag()) / 100.f;
        intercept->setTargetZoom(target);
    }
}

void ZoomControl::onOpenSettings(CCObject*)
{
    ZoomSettingsPopup::create()->show();
}

void ZoomControl::onHideHud(CCObject*)
{
    Mod::get()->setSettingValue<bool>("show-hud", false);
}
