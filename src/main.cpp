#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include "ZoomInterceptNode.hpp"
#include "ZoomSettingsPopup.hpp"

using namespace geode::prelude;

class $modify(ZoomXMenuLayer, MenuLayer)
{
    bool init() override
    {
        if (!MenuLayer::init())
            return false;

        if (!Mod::get()->getSettingValue<bool>("show-main-menu-btn"))
            return true;

        if (auto bottomMenu = this->getChildByID("bottom-menu"))
        {
            auto spr = CircleButtonSprite::createWithSpriteFrameName(
                "GJ_zoomInBtn_001.png",
                1.0f,
                CircleBaseColor::Cyan,
                CircleBaseSize::MediumAlt
            );

            auto btn = CCMenuItemSpriteExtra::create(
                spr,
                this,
                menu_selector(ZoomXMenuLayer::onOpenZoomX)
            );
            btn->setID("zoomx-settings-btn"_spr);

            bottomMenu->addChild(btn);
            bottomMenu->updateLayout();
        }

        return true;
    }

    void onOpenZoomX(CCObject*)
    {
        ZoomSettingsPopup::create()->show();
    }
};

class $modify(ZoomXPauseLayer, PauseLayer)
{
    struct Fields
    {
        ZoomInterceptNode* node = nullptr;
    };

    bool shouldHidePause()
    {
        if (!Mod::get()->getSettingValue<bool>("enabled"))
            return false;

        if (Mod::get()->getSettingValue<bool>("always-hide-pause"))
            return true;

        if (Mod::get()->getSettingValue<bool>("auto-hide-pause") &&
            m_fields->node && m_fields->node->isZooming())
            return true;

        return false;
    }

    void updateVisibility(float dt)
    {
        this->setVisible(!shouldHidePause());
    }

    void onToggleZoomHud(CCObject*)
    {
        bool cur = Mod::get()->getSettingValue<bool>("show-hud");
        Mod::get()->setSettingValue<bool>("show-hud", !cur);
    }

    void customSetup() override
    {
        PauseLayer::customSetup();

        m_fields->node = ZoomInterceptNode::create(PlayLayer::get());
        this->addChild(m_fields->node);

        if (Mod::get()->getSettingValue<bool>("show-pause-menu-btn"))
        {
            if (auto leftMenu = this->getChildByID("left-button-menu"))
            {
                auto spr = CircleButtonSprite::createWithSpriteFrameName(
                    "GJ_zoomInBtn_001.png",
                    0.95f,
                    CircleBaseColor::Cyan,
                    CircleBaseSize::Small
                );
                auto btn = CCMenuItemSpriteExtra::create(
                    spr,
                    this,
                    menu_selector(ZoomXPauseLayer::onToggleZoomHud)
                );
                btn->setID("zoomx-pause-toggle-btn"_spr);
                leftMenu->addChild(btn);
                leftMenu->updateLayout();
            }
        }

        this->schedule(schedule_selector(ZoomXPauseLayer::updateVisibility));
        updateVisibility(0.f);
    }
};
