#include "TouchGestureManager.hpp"
#include "../../../output/Monitor.hpp"
#include "../../../state/MonitorState.hpp"
#include "../../../desktop/state/FocusState.hpp"
#include "../../../managers/SeatManager.hpp"
#include "../../../managers/eventLoop/EventLoopManager.hpp"
#include "../../../config/ConfigValue.hpp"
#include "../../../helpers/time/Time.hpp"

CTouchGestureManager::CTouchGestureManager() {
    ;
}

CTouchGestureManager::~CTouchGestureManager() {
    // Cancel any outstanding long-press timers. Do not touch the event loop
    // manager here because it may already be destroyed during global teardown.
    for (auto& t : m_monitorTouches) {
        if (t->longPressTimer)
            t->longPressTimer->cancel();
    }
}

void CTouchGestureManager::reloadConfig() {
    static auto PGESTURES_ENABLED = CConfigValue<Config::BOOL>("touch:gestures:enabled");
    static auto PEDGEMARGIN       = CConfigValue<Config::INTEGER>("touch:gestures:edge_margin");
    static auto PSWIPETHRESHOLD   = CConfigValue<Config::INTEGER>("touch:gestures:swipe_threshold");
    static auto PLONGPRESSDELAY   = CConfigValue<Config::INTEGER>("touch:gestures:long_press_delay");
    static auto PSENSITIVITY      = CConfigValue<Config::FLOAT>("touch:gestures:sensitivity");
    static auto PBLOCKONGESTURE   = CConfigValue<Config::BOOL>("touch:gestures:block_on_gesture");

    m_enabled          = *PGESTURES_ENABLED;
    m_edgeMargin       = *PEDGEMARGIN;
    m_swipeThreshold   = *PSWIPETHRESHOLD;
    m_longPressDelayMs = *PLONGPRESSDELAY;
    m_sensitivity      = *PSENSITIVITY;
    m_blockOnGesture   = *PBLOCKONGESTURE;
}

bool CTouchGestureManager::enabled() const {
    return m_enabled;
}

static PHLMONITOR monitorForTouchEvent(SP<ITouch> device) {
    if (!device)
        return nullptr;

    auto PMONITOR = State::monitorState()->query().name(!device->m_boundOutput.empty() ? device->m_boundOutput : "").run();
    if (PMONITOR)
        return PMONITOR;

    // Fall back to the currently focused monitor so unbound touch devices
    // still participate in gesture recognition.
    return Desktop::focusState()->monitor();
}

SP<CTouchGestureManager::SMonitorTouches> CTouchGestureManager::getTouchesForMonitor(PHLMONITOR monitor) {
    for (const auto& t : m_monitorTouches)
        if (!t->monitor.expired() && t->monitor.lock() == monitor)
            return t;

    auto newT     = makeShared<SMonitorTouches>();
    newT->monitor = monitor;
    m_monitorTouches.emplace_back(newT);
    return newT;
}

void CTouchGestureManager::updateCentroid(SMonitorTouches& t) {
    if (t.points.empty()) {
        t.centroidCur = {};
        return;
    }

    Vector2D sum;
    for (const auto& [id, p] : t.points)
        sum += p.pos;

    t.centroidCur = sum / t.points.size();
}

CTouchGestureManager::eEdge CTouchGestureManager::edgeFromPosition(const Vector2D& pos, PHLMONITOR monitor) const {
    if (!monitor)
        return eEdge::EDGE_NONE;

    const auto BOX = monitor->logicalBox();

    if (pos.x < BOX.x + m_edgeMargin)
        return eEdge::EDGE_LEFT;
    if (pos.x > BOX.x + BOX.w - m_edgeMargin)
        return eEdge::EDGE_RIGHT;
    if (pos.y < BOX.y + m_edgeMargin)
        return eEdge::EDGE_TOP;
    if (pos.y > BOX.y + BOX.h - m_edgeMargin)
        return eEdge::EDGE_BOTTOM;

    return eEdge::EDGE_NONE;
}

CTouchGestureManager::eGestureDirection CTouchGestureManager::directionFromDelta(const Vector2D& delta) const {
    if (std::abs(delta.x) > std::abs(delta.y)) {
        if (delta.x < 0)
            return eGestureDirection::GESTURE_DIRECTION_LEFT;
        return eGestureDirection::GESTURE_DIRECTION_RIGHT;
    }

    if (delta.y < 0)
        return eGestureDirection::GESTURE_DIRECTION_UP;
    return eGestureDirection::GESTURE_DIRECTION_DOWN;
}

static double pointsSpan(const std::map<int32_t, CTouchGestureManager::STouchPoint>& points, const Vector2D& center) {
    if (points.size() < 2)
        return 0.0;

    double sum = 0.0;
    for (const auto& [id, p] : points)
        sum += p.pos.distance(center);

    return sum / points.size();
}

void CTouchGestureManager::startLongPressTimer(SMonitorTouches& t) {
    if (t.longPressTimer)
        return;

    // The SMonitorTouches object lives on the heap inside m_monitorTouches and
    // is never moved or destroyed while the timer may fire, because the timer
    // is cancelled when the last touch point leaves. A raw pointer is safe
    // here for the same reason timers in other managers use raw this-pointers.
    t.longPressTimer = makeShared<CEventLoopTimer>(
        std::optional<Time::steady_dur>{std::chrono::milliseconds(m_longPressDelayMs)},
        [this](SP<CEventLoopTimer> self, void* data) {
            const auto touches = static_cast<SMonitorTouches*>(data);
            onLongPressTimeout(*touches);
            self->cancel();
        },
        &t);

    g_pEventLoopManager->addTimer(t.longPressTimer);
}

void CTouchGestureManager::stopLongPressTimer(SMonitorTouches& t) {
    if (!t.longPressTimer)
        return;

    t.longPressTimer->cancel();
    g_pEventLoopManager->removeTimer(t.longPressTimer);
    t.longPressTimer.reset();
}

void CTouchGestureManager::onLongPressTimeout(SMonitorTouches& t) {
    if (t.points.empty() || t.gestureActive)
        return;

    // Only long-press with a single finger is supported in this first pass.
    if (t.points.size() != 1)
        return;

    t.gestureActive      = true;
    t.activeType         = eGestureType::GESTURE_TYPE_LONG_PRESS;
    t.activeDirection    = eGestureDirection::GESTURE_DIRECTION_NONE;
    t.gestureStartTimeMs = t.points.begin()->second.timeDownMs;

    SGestureEvent ev;
    ev.type      = eGestureType::GESTURE_TYPE_LONG_PRESS;
    ev.fingers   = t.points.size();
    ev.timeMs    = Time::millis(Time::steadyNow());
    ev.center    = t.centroidCur;
    ev.completed = true;

    // The down event was forwarded to the client; cancel it before emitting
    // the gesture so listeners can clear their touch focus.
    m_needsCancel = true;
    gestureBegin.emit(ev);
}

bool CTouchGestureManager::tryBeginEdgeSwipe(SMonitorTouches& t, const STouchPoint& first, uint32_t gestureTimeMs) {
    const auto EDGE = edgeFromPosition(first.start, t.monitor.lock());
    if (EDGE == eEdge::EDGE_NONE)
        return false;

    t.gestureActive      = true;
    t.activeType         = eGestureType::GESTURE_TYPE_EDGE_SWIPE;
    t.activeDirection    = eGestureDirection::GESTURE_DIRECTION_NONE;
    t.gestureStartTimeMs = gestureTimeMs;

    SGestureEvent ev;
    ev.type    = eGestureType::GESTURE_TYPE_EDGE_SWIPE;
    ev.edge    = EDGE;
    ev.fingers = t.points.size();
    ev.timeMs  = gestureTimeMs;
    ev.center  = t.centroidCur;

    gestureBegin.emit(ev);
    return true;
}

bool CTouchGestureManager::tryBeginMultiFingerGesture(SMonitorTouches& t, uint32_t gestureTimeMs) {
    if (t.points.size() < 2)
        return false;

    const auto DELTA = t.centroidCur - t.centroidStart;

    if (std::abs(DELTA.x) < m_swipeThreshold && std::abs(DELTA.y) < m_swipeThreshold) {
        // Check for pinch: average finger distance changed significantly.
        const auto curSpan   = pointsSpan(t.points, t.centroidCur);
        const auto spanDelta = std::abs(curSpan - t.startSpan);

        if (spanDelta < m_swipeThreshold)
            return false;

        t.gestureActive      = true;
        t.activeType         = eGestureType::GESTURE_TYPE_PINCH;
        t.activeDirection    = curSpan > t.startSpan ? eGestureDirection::GESTURE_DIRECTION_PINCH_OUT : eGestureDirection::GESTURE_DIRECTION_PINCH_IN;
        t.gestureStartTimeMs = gestureTimeMs;

        SGestureEvent ev;
        ev.type      = eGestureType::GESTURE_TYPE_PINCH;
        ev.direction = t.activeDirection;
        ev.fingers   = t.points.size();
        ev.timeMs    = gestureTimeMs;
        ev.center    = t.centroidCur;
        ev.scale     = t.startSpan > 0.0 ? curSpan / t.startSpan : 1.0;
        gestureBegin.emit(ev);
        return true;
    }

    t.gestureActive      = true;
    t.activeType         = eGestureType::GESTURE_TYPE_SWIPE;
    t.activeDirection    = directionFromDelta(DELTA);
    t.gestureStartTimeMs = gestureTimeMs;

    SGestureEvent ev;
    ev.type      = eGestureType::GESTURE_TYPE_SWIPE;
    ev.direction = t.activeDirection;
    ev.fingers   = t.points.size();
    ev.timeMs    = gestureTimeMs;
    ev.center    = t.centroidCur;
    ev.delta     = DELTA * m_sensitivity;
    gestureBegin.emit(ev);
    return true;
}

bool CTouchGestureManager::onTouchDown(const ITouch::SDownEvent& e) {
    if (!enabled())
        return false;

    const auto PMONITOR = monitorForTouchEvent(e.device);
    if (!PMONITOR)
        return false;

    const auto TOUCH_COORDS = PMONITOR->m_position + (e.pos * PMONITOR->m_size);

    auto       touches = getTouchesForMonitor(PMONITOR);

    // If a gesture is already active on this monitor, the new finger is part
    // of it. Absorb the event and update the gesture.
    if (touches->gestureActive) {
        STouchPoint point;
        point.id         = e.touchID;
        point.device     = e.device;
        point.start      = TOUCH_COORDS;
        point.pos        = TOUCH_COORDS;
        point.prev       = TOUCH_COORDS;
        point.timeDownMs = e.timeMs;
        point.didFling   = false;
        touches->points.emplace(e.touchID, point);
        updateCentroid(*touches);

        SGestureEvent ev;
        ev.type    = touches->activeType;
        ev.fingers = touches->points.size();
        ev.timeMs  = e.timeMs;
        ev.center  = touches->centroidCur;
        gestureUpdate.emit(ev);
        return true;
    }

    // New contact while no gesture is active.
    STouchPoint point;
    point.id         = e.touchID;
    point.device     = e.device;
    point.start      = TOUCH_COORDS;
    point.pos        = TOUCH_COORDS;
    point.prev       = TOUCH_COORDS;
    point.timeDownMs = e.timeMs;
    point.didFling   = false;
    touches->points.emplace(e.touchID, point);

    const bool wasEmpty = touches->points.size() == 1;
    updateCentroid(*touches);

    if (wasEmpty) {
        touches->centroidStart = touches->centroidCur;
        touches->centroidPrev  = touches->centroidCur;
        touches->startSpan     = 0.0;

        // Single-finger down is not consumed yet. We wait for onTouchMove to
        // decide whether this is an edge swipe, or for the long-press timer to
        // fire. This keeps simple taps and the legacy edge workspace swipe
        // working until gesture actions are fully wired in.
        startLongPressTimer(*touches);
        return false;
    }

    // Second or later finger: stop the single-finger long-press timer.
    stopLongPressTimer(*touches);

    // Multi-finger down: update start geometry so the gesture can be recognized
    // from the current positions.
    touches->centroidStart = touches->centroidCur;
    touches->centroidPrev  = touches->centroidCur;
    touches->startSpan     = pointsSpan(touches->points, touches->centroidCur);

    // Don't claim multi-finger downs yet. The app receives them until
    // onTouchMove recognizes a compositor gesture. If a gesture activates,
    // onTouchMove sets m_needsCancel and returns true for subsequent events.
    return false;
}

bool CTouchGestureManager::onTouchMove(const ITouch::SMotionEvent& e) {
    if (!enabled())
        return false;

    // Find the monitor by the stored device for this touch ID.
    SP<SMonitorTouches> touches;
    for (const auto& t : m_monitorTouches) {
        auto it = t->points.find(e.touchID);
        if (it != t->points.end()) {
            touches = t;
            break;
        }
    }

    if (!touches)
        return false;

    const auto PMONITOR = touches->monitor.lock();
    if (!PMONITOR)
        return false;

    const auto TOUCH_COORDS = PMONITOR->m_position + (e.pos * PMONITOR->m_size);

    auto       it = touches->points.find(e.touchID);
    if (it == touches->points.end())
        return false;

    it->second.prev = it->second.pos;
    it->second.pos  = TOUCH_COORDS;

    const auto PREV_CENTROID = touches->centroidCur;
    updateCentroid(*touches);

    if (touches->gestureActive) {
        SGestureEvent ev;
        ev.type    = touches->activeType;
        ev.fingers = touches->points.size();
        ev.timeMs  = e.timeMs;
        ev.center  = touches->centroidCur;
        ev.delta   = (touches->centroidCur - PREV_CENTROID) * m_sensitivity;

        if (touches->activeType == eGestureType::GESTURE_TYPE_PINCH) {
            const auto curSpan = pointsSpan(touches->points, touches->centroidCur);
            ev.scale           = touches->startSpan > 0.0 ? curSpan / touches->startSpan : 1.0;
        }

        gestureUpdate.emit(ev);
        return m_blockOnGesture;
    }

    // Mark the moved point as having flung so a later lift cannot emit a tap.
    it->second.didFling = true;
    touches->hadFling   = true;

    // Single finger: edge-swipe activation or cancellation of long-press.
    if (touches->points.size() == 1) {
        const auto DELTA = it->second.pos - it->second.start;

        if (std::abs(DELTA.x) >= m_swipeThreshold || std::abs(DELTA.y) >= m_swipeThreshold) {
            stopLongPressTimer(*touches);

            // The down was forwarded to the client; cancel it if a gesture
            // activates.
            m_needsCancel = true;
            if (tryBeginEdgeSwipe(*touches, it->second, e.timeMs))
                return true;

            m_needsCancel = false;
        }

        return false;
    }

    // The multi-finger downs were forwarded to the client; cancel them if a
    // gesture activates.
    m_needsCancel = true;
    if (!tryBeginMultiFingerGesture(*touches, e.timeMs)) {
        m_needsCancel = false;
        return false;
    }

    return true;
}

bool CTouchGestureManager::onTouchUp(const ITouch::SUpEvent& e) {
    if (!enabled())
        return false;

    bool consumed = false;

    for (const auto& touches : m_monitorTouches) {
        auto it = touches->points.find(e.touchID);
        if (it == touches->points.end())
            continue;

        const bool wasActive   = touches->gestureActive;
        const auto fingerCount = touches->points.size();
        const bool hadFling    = touches->hadFling || it->second.didFling;
        const auto tapCenter   = touches->centroidCur;
        touches->points.erase(it);
        updateCentroid(*touches);

        if (wasActive) {
            SGestureEvent ev;
            ev.type    = touches->activeType;
            ev.fingers = fingerCount;
            ev.timeMs  = e.timeMs;
            ev.center  = touches->centroidCur;
            gestureEnd.emit(ev);
            consumed = true;
        } else if (touches->points.empty()) {
            // Last finger lifted without any gesture activating. If no point
            // moved beyond the tap threshold, emit a tap.
            if (!hadFling)
                tryEmitTap(*touches, fingerCount, e.timeMs, tapCenter);
        }

        if (touches->points.empty()) {
            stopLongPressTimer(*touches);
            touches->gestureActive = false;
            touches->activeType    = eGestureType::GESTURE_TYPE_NONE;
            touches->hadFling      = false;
        } else if (touches->gestureActive) {
            // Gesture ended implicitly when the last active finger is removed;
            // reset state so remaining fingers can start a new gesture.
            touches->gestureActive = false;
            touches->activeType    = eGestureType::GESTURE_TYPE_NONE;

            // Any still-held points become the new gesture baseline.
            touches->centroidStart = touches->centroidCur;
            touches->centroidPrev  = touches->centroidCur;
            touches->startSpan     = pointsSpan(touches->points, touches->centroidCur);
            for (auto& [id, p] : touches->points)
                p.didFling = false;
        }

        m_needsCancel = false;

        break;
    }

    return consumed;
}

bool CTouchGestureManager::onTouchCancel(const ITouch::SCancelEvent& e) {
    if (!enabled())
        return false;

    for (const auto& touches : m_monitorTouches) {
        auto it = touches->points.find(e.touchID);
        if (it == touches->points.end())
            continue;

        const bool wasActive   = touches->gestureActive;
        const auto fingerCount = touches->points.size();
        touches->points.erase(it);
        updateCentroid(*touches);

        if (wasActive) {
            SGestureEvent ev;
            ev.type      = touches->activeType;
            ev.fingers   = fingerCount;
            ev.timeMs    = e.timeMs;
            ev.center    = touches->centroidCur;
            ev.cancelled = true;
            gestureEnd.emit(ev);
        }

        if (touches->points.empty()) {
            stopLongPressTimer(*touches);
            touches->gestureActive = false;
            touches->activeType    = eGestureType::GESTURE_TYPE_NONE;
            touches->hadFling      = false;
        }

        // Cancelled touch points should never produce a tap.
        break;
    }

    return false;
}

void CTouchGestureManager::tryEmitTap(SMonitorTouches& t, uint32_t fingers, uint32_t timeMs, const Vector2D& center) {
    if (t.gestureActive || t.hadFling)
        return;

    SGestureEvent ev;
    ev.type      = eGestureType::GESTURE_TYPE_TAP;
    ev.fingers   = fingers;
    ev.timeMs    = timeMs;
    ev.center    = center;
    ev.completed = true;
    touchTap.emit(ev);
}

bool CTouchGestureManager::isGestureActive() const {
    return std::ranges::any_of(m_monitorTouches, [](const auto& t) { return t->gestureActive; });
}

bool CTouchGestureManager::needsCancel() const {
    return m_needsCancel;
}

void CTouchGestureManager::sendCancelEventsToFocused() {
    if (!m_needsCancel)
        return;

    g_pSeatManager->sendTouchCancel();
    m_needsCancel = false;
}
