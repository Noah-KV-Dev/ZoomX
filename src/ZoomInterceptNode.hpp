#pragma once

#include <Geode/Geode.hpp>
#include <unordered_set>
#include "ZoomControl.hpp"

using namespace geode::prelude;

class ZoomInterceptNode : public CCLayer
{
protected:
    float zoom = 0.f;
    float targetZoom = 0.f;
    CCPoint zoomedPos = ccp(0, 0);
    CCPoint zoomAnchorScreen = ccp(0, 0);
    bool useAnchorZoom = false;

    bool isPanning = false;
    CCLayer* layer = nullptr;
    CCTouch* touch1 = nullptr;
    CCTouch* touch2 = nullptr;
    float lastPinchDis = 0.f;
    ZoomControl* control = nullptr;
    std::unordered_set<int> heldKeys;
    static inline ZoomInterceptNode* instance = nullptr;

    bool ccTouchBegan(CCTouch* pTouch, CCEvent* pEvent) override;
    void ccTouchMoved(CCTouch* pTouch, CCEvent* pEvent) override;
    void ccTouchEnded(CCTouch* pTouch, CCEvent* pEvent) override;

    bool scrollWheel(float y, float x) override;
    void keyDown(enumKeyCodes key, double timestamp) override;
    void keyUp(enumKeyCodes key, double timestamp) override;
    void registerWithTouchDispatcher() override;
    void onExit() override;
    ~ZoomInterceptNode() override;

    void handleKeyboardPan(float dt);

public:
    static ZoomInterceptNode* create(CCLayer* layer);
    static ZoomInterceptNode* get();

    void setPreviewPos(CCPoint pos);
    void setTargetZoom(float zool, bool anchorToCursor = false);
    void updatePositions();
    bool isZooming();

    CCPoint getPreviewPos();
    float getZoom();
    float getTargetZoom();

    void update(float dt) override;
    bool init() override;
};
