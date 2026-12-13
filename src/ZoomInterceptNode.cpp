#include "ZoomInterceptNode.hpp"

ZoomInterceptNode* ZoomInterceptNode::create(CCLayer* layer)
{
    auto pRet = new ZoomInterceptNode();
    pRet->layer = layer;
    if (pRet && pRet->init())
    {
        pRet->autorelease();
        return pRet;
    }
    CC_SAFE_DELETE(pRet);
    return nullptr;
}

ZoomInterceptNode* ZoomInterceptNode::get()
{
    return instance;
}

bool ZoomInterceptNode::init()
{
    if (!CCLayer::init())
        return false;

    instance = this;

    this->setTouchEnabled(true);
    this->setMouseEnabled(true);
    this->setKeypadEnabled(true);
    this->scheduleUpdate();

    Loader::get()->queueInMainThread([this]
    {
        if (instance == this && CCScene::get())
        {
            control = ZoomControl::create();
            CCScene::get()->addChild(control, CCScene::get()->getHighestChildZ() + 1);
        }
    });

    setPreviewPos(ccp(getContentSize().width / 2.f, getContentSize().height / 2.f));
    return true;
}

void ZoomInterceptNode::handleKeyboardPan(float dt)
{
    if (!Mod::get()->getSettingValue<bool>("enabled") ||
        !Mod::get()->getSettingValue<bool>("allow-panning") ||
        !isZooming())
        return;

    auto kb = CCDirector::sharedDirector()->getKeyboardDispatcher();
    bool shiftHeld = kb->getShiftKeyPressed();
    float speed = (shiftHeld ? 180.f : 520.f) * dt;

    auto isDown = [this](enumKeyCodes k) {
        return heldKeys.find(static_cast<int>(k)) != heldKeys.end();
    };

    CCPoint delta = ccp(0.f, 0.f);
    if (isDown(KEY_W) || isDown(KEY_Up))    delta.y -= speed;
    if (isDown(KEY_S) || isDown(KEY_Down))  delta.y += speed;
    if (isDown(KEY_A) || isDown(KEY_Left))  delta.x += speed;
    if (isDown(KEY_D) || isDown(KEY_Right)) delta.x -= speed;

    if (delta.x != 0.f || delta.y != 0.f)
    {
        useAnchorZoom = false;
        setPreviewPos(zoomedPos + delta);
    }
}

void ZoomInterceptNode::update(float dt)
{
    handleKeyboardPan(dt);

    bool smooth = Mod::get()->getSettingValue<bool>("smooth-zoom");
    float oldZoom = zoom;

    if (smooth && std::abs(targetZoom - zoom) > 0.0005f)
    {
        float t = 1.f - std::exp(-22.f * dt);
        zoom = zoom + (targetZoom - zoom) * t;
    }
    else
    {
        zoom = targetZoom;
    }

    CCPoint center = ccp(getContentSize().width / 2.f, getContentSize().height / 2.f);

    if (zoom != oldZoom)
    {
        float oldScale = 1.f + oldZoom;
        float newScale = 1.f + zoom;

        if (oldScale > 0.f)
        {
            float scaleRatio = newScale / oldScale;
            CCPoint anchor = useAnchorZoom ? zoomAnchorScreen : center;
            zoomedPos.x = anchor.x - (anchor.x - zoomedPos.x) * scaleRatio;
            zoomedPos.y = anchor.y - (anchor.y - zoomedPos.y) * scaleRatio;
        }

        if (zoom <= 0.0005f && targetZoom == 0.f)
        {
            zoom = 0.f;
            zoomedPos = center;
        }

        updatePositions();
    }

    if (layer)
    {
        if (isZooming())
        {
            layer->setScale(1.0f + zoom);
            layer->setPosition(zoomedPos - center);
        }
        else
        {
            layer->setScale(1.f);
            layer->setPosition(ccp(0, 0));
        }
    }
}

ZoomInterceptNode::~ZoomInterceptNode()
{
    if (layer)
    {
        layer->setScale(1.f);
        layer->setPosition(ccp(0, 0));
    }

    if (instance == this)
        instance = nullptr;
}

void ZoomInterceptNode::onExit()
{
    heldKeys.clear();
    CCLayer::onExit();
    CCTouchDispatcher::get()->removeDelegate(this);
}

void ZoomInterceptNode::keyDown(enumKeyCodes key, double timestamp)
{
    heldKeys.insert(static_cast<int>(key));

    if (!Mod::get()->getSettingValue<bool>("enabled"))
        return;

    if (key == KEY_R)
    {
        setTargetZoom(0.f);
    }
    else if (key == KEY_H)
    {
        bool cur = Mod::get()->getSettingValue<bool>("show-hud");
        Mod::get()->setSettingValue<bool>("show-hud", !cur);
    }
    else if (key == KEY_OEMPlus || key == KEY_Add)
    {
        float step = static_cast<float>(Mod::get()->getSettingValue<double>("button-zoom-step"));
        setTargetZoom(targetZoom + step);
    }
    else if (key == KEY_OEMMinus || key == KEY_Subtract)
    {
        float step = static_cast<float>(Mod::get()->getSettingValue<double>("button-zoom-step"));
        setTargetZoom(targetZoom - step);
    }
}

void ZoomInterceptNode::keyUp(enumKeyCodes key, double timestamp)
{
    heldKeys.erase(static_cast<int>(key));
}

bool ZoomInterceptNode::scrollWheel(float y, float x)
{
    if (!Mod::get()->getSettingValue<bool>("enabled") ||
        !Mod::get()->getSettingValue<bool>("zoom-with-scroll"))
        return false;

    auto kb = CCDirector::sharedDirector()->getKeyboardDispatcher();
    float mult = kb->getShiftKeyPressed() ? 0.35f : 1.0f;
    float sensitivity = static_cast<float>(Mod::get()->getSettingValue<double>("scroll-sensitivity")) * mult;

    float scaleFactor = std::max(1.f, 1.f + targetZoom * 0.65f);
    float delta = (y * -sensitivity) * scaleFactor;

    float prevTarget = targetZoom;
    zoomAnchorScreen = getMousePos();
    useAnchorZoom = true;
    setTargetZoom(targetZoom + delta, true);

    return targetZoom != prevTarget;
}

void ZoomInterceptNode::registerWithTouchDispatcher()
{
    CCTouchDispatcher::get()->addTargetedDelegate(this, -503, false);
}

bool ZoomInterceptNode::ccTouchBegan(CCTouch* pTouch, CCEvent* pEvent)
{
    if (!Mod::get()->getSettingValue<bool>("enabled"))
        return false;

    if (touch1 && touch2)
        return false;

    if (!touch1)
    {
        if (isZooming())
            isPanning = true;

        touch1 = pTouch;
    }
    else if (!touch2)
    {
        if (pTouch == touch1)
            return false;

        touch2 = pTouch;
        lastPinchDis = ccpDistance(touch1->getLocation(), touch2->getLocation());
    }

    return true;
}

void ZoomInterceptNode::ccTouchMoved(CCTouch* pTouch, CCEvent* pEvent)
{
    if (touch1 && touch2 && Mod::get()->getSettingValue<bool>("zoom-with-touch"))
    {
        CCPoint p1 = touch1->getLocation();
        CCPoint p2 = touch2->getLocation();

        float newDistance = ccpDistance(p1, p2);
        if (lastPinchDis == 0.f)
        {
            lastPinchDis = newDistance;
            return;
        }

        float ratio = newDistance / lastPinchDis;
        lastPinchDis = newDistance;

        float oldScale = 1.0f + targetZoom;
        float newScale2 = oldScale * ratio;

        zoomAnchorScreen = ccpMidpoint(p1, p2);
        useAnchorZoom = true;
        setTargetZoom(newScale2 - 1.0f, true);
    }

    if (isPanning && Mod::get()->getSettingValue<bool>("allow-panning"))
    {
        useAnchorZoom = false;
        setPreviewPos(zoomedPos + pTouch->getDelta());
    }
}

void ZoomInterceptNode::ccTouchEnded(CCTouch* pTouch, CCEvent* pEvent)
{
    if (pTouch == touch1)
    {
        touch1 = nullptr;
        isPanning = false;
    }

    if (pTouch == touch2)
        touch2 = nullptr;
}

void ZoomInterceptNode::setPreviewPos(CCPoint pos)
{
    this->zoomedPos = pos;
    updatePositions();
}

void ZoomInterceptNode::setTargetZoom(float zool, bool anchorToCursor)
{
    useAnchorZoom = anchorToCursor;
    bool noLimit = Mod::get()->getSettingValue<bool>("no-zoom-limit");
    float maxZoomVal = static_cast<float>(Mod::get()->getSettingValue<double>("max-zoom")) - 1.f;
    targetZoom = std::clamp<float>(zool, 0.f, noLimit ? std::max(0.f, zool) : std::max(0.f, maxZoomVal));
}

void ZoomInterceptNode::updatePositions()
{
    if (!layer)
        return;

    auto win = CCDirector::sharedDirector()->getWinSize();
    auto size = layer->getContentSize();
    auto scale = 1.f + zoom;

    auto half = ccp(size.width * scale / 2.f, size.height * scale / 2.f);

    auto bl = zoomedPos - half;
    auto tr = zoomedPos + half;

    if (bl.x > 0.f)
        zoomedPos.x -= bl.x;

    if (bl.y > 0.f)
        zoomedPos.y -= bl.y;

    if (tr.x < win.width)
        zoomedPos.x += win.width - tr.x;

    if (tr.y < win.height)
        zoomedPos.y += win.height - tr.y;
}

bool ZoomInterceptNode::isZooming()
{
    if (!Mod::get()->getSettingValue<bool>("enabled"))
        return false;

    return zoom > 0.0005f || targetZoom > 0.0005f;
}

float ZoomInterceptNode::getZoom()
{
    return zoom;
}

float ZoomInterceptNode::getTargetZoom()
{
    return targetZoom;
}

CCPoint ZoomInterceptNode::getPreviewPos()
{
    return zoomedPos;
}
