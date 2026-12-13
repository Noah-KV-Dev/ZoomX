#pragma once

#include <Geode/Geode.hpp>

using namespace geode::prelude;

class ZoomControl : public cocos2d::CCLayer
{
protected:
    CCScale9Sprite* bg = nullptr;
    CCScale9Sprite* headerBg = nullptr;
    CCLabelBMFont* titleLbl = nullptr;
    CCLabelBMFont* zoomLbl = nullptr;
    CCLabelBMFont* coordLbl = nullptr;
    CCMenu* mainMenu = nullptr;
    CCMenu* presetMenu = nullptr;
    bool isDragging = false;
    CCPoint dragOffset = ccp(0, 0);

    ~ZoomControl() override = default;

public:
    CREATE_FUNC(ZoomControl);

    void onZoomIn(CCObject* sender);
    void onZoomOut(CCObject* sender);
    void onResetZoom(CCObject* sender);
    void onPresetZoom(CCObject* sender);
    void onOpenSettings(CCObject* sender);
    void onHideHud(CCObject* sender);

    bool init() override;
    void update(float dt) override;

    bool ccTouchBegan(CCTouch* pTouch, CCEvent* pEvent) override;
    void ccTouchMoved(CCTouch* pTouch, CCEvent* pEvent) override;
    void ccTouchEnded(CCTouch* pTouch, CCEvent* pEvent) override;
    void registerWithTouchDispatcher() override;
};
