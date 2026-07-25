#pragma once

#include "../../../devices/ITouch.hpp"
#include "../../../desktop/DesktopTypes.hpp"
#include "../../../helpers/math/Math.hpp"
#include "../../../helpers/memory/Memory.hpp"
#include "../../../helpers/signal/Signal.hpp"

#include <cstdint>
#include <map>
#include <vector>

class CEventLoopTimer;

/*
 * CTouchGestureManager routes raw ITouch events into higher-level touch
 * gestures. It is intended to be the tablet/touchscreen counterpart to
 * CTrackpadGestures.
 *
 * When a gesture is recognized, the manager returns true from onTouchDown/
 * onTouchMove/onTouchUp and the caller must NOT forward that event to the
 * focused surface. If a gesture activates after some touch points were already
 * forwarded, sendCancelEventsToFocused() must be called.
 */

class CTouchGestureManager {
  public:
    enum eGestureType : uint8_t {
        GESTURE_TYPE_NONE = 0,
        GESTURE_TYPE_SWIPE,
        GESTURE_TYPE_EDGE_SWIPE,
        GESTURE_TYPE_LONG_PRESS,
        GESTURE_TYPE_PINCH,
        GESTURE_TYPE_TAP,
    };

    enum eGestureDirection : uint8_t {
        GESTURE_DIRECTION_NONE = 0,
        GESTURE_DIRECTION_LEFT,
        GESTURE_DIRECTION_RIGHT,
        GESTURE_DIRECTION_UP,
        GESTURE_DIRECTION_DOWN,
        GESTURE_DIRECTION_PINCH_IN,
        GESTURE_DIRECTION_PINCH_OUT,
    };

    enum eEdge : uint8_t {
        EDGE_NONE = 0,
        EDGE_TOP,
        EDGE_BOTTOM,
        EDGE_LEFT,
        EDGE_RIGHT,
    };

    struct SGestureEvent {
        eGestureType      type      = GESTURE_TYPE_NONE;
        eGestureDirection direction = GESTURE_DIRECTION_NONE;
        eEdge             edge      = EDGE_NONE;
        uint32_t          fingers   = 0;
        uint32_t          timeMs    = 0;
        Vector2D          delta;             // logical px since last update
        Vector2D          center;            // logical px, current centroid
        double            scale     = 1.0;   // for pinch, relative to start
        double            rotation  = 0.0;   // for pinch, degrees
        bool              completed = false; // true for tap/long-press completion
        bool              cancelled = false; // true if the gesture ended because of touch cancel
    };

    struct STouchPoint {
        int32_t    id = 0;
        SP<ITouch> device; // the touch device this point belongs to
        Vector2D   start;  // logical px where it first landed
        Vector2D   pos;    // logical px current
        Vector2D   prev;   // logical px previous frame
        uint32_t   timeDownMs = 0;
        bool       didFling   = false; // true once the point has moved enough to no longer be a tap
    };

    CTouchGestureManager();
    ~CTouchGestureManager();

    // Process a touch event. Return true if the event is consumed by a
    // gesture and must not be forwarded to the focused client.
    bool onTouchDown(const ITouch::SDownEvent& e);
    bool onTouchUp(const ITouch::SUpEvent& e);
    bool onTouchMove(const ITouch::SMotionEvent& e);
    bool onTouchCancel(const ITouch::SCancelEvent& e);

    // True when all fingers on every monitor have been lifted without
    // triggering a gesture; emitted as GESTURE_TYPE_TAP with the number
    // of fingers that participated.
    CSignalT<SGestureEvent> touchTap;

    // True while any gesture is active and touch events should be blocked.
    bool isGestureActive() const;

    // True if touch gesture recognition is enabled.
    bool enabled() const;

    // Reload values from the config system.
    void reloadConfig();

    // True if the manager has already forwarded some touch points to a client
    // and a gesture has now activated. Call sendCancelEventsToFocused() when
    // this becomes true.
    bool needsCancel() const;

    // Send touch.cancel for all tracked points to whichever surface currently
    // owns the touch focus. The caller is responsible for resetting its focus
    // state afterwards.
    void sendCancelEventsToFocused();

    // Optional: hook for the caller to listen to recognized gestures.
    // This can later be replaced by integration with CTrackpadGestures via a
    // shim.
    CSignalT<SGestureEvent> gestureBegin;
    CSignalT<SGestureEvent> gestureUpdate;
    CSignalT<SGestureEvent> gestureEnd;

  private:
    struct SMonitorTouches {
        PHLMONITORREF                  monitor;
        std::map<int32_t, STouchPoint> points;
        Vector2D                       centroidStart;
        Vector2D                       centroidPrev;
        Vector2D                       centroidCur;
        double                         startSpan          = 0.0; // avg distance from centroid at start
        bool                           gestureActive      = false;
        eGestureType                   activeType         = GESTURE_TYPE_NONE;
        eGestureDirection              activeDirection    = GESTURE_DIRECTION_NONE;
        uint32_t                       gestureStartTimeMs = 0;
        bool                           hadFling           = false; // true if any point moved beyond the tap threshold
        SP<CEventLoopTimer>            longPressTimer;
    };

    SP<SMonitorTouches>              getTouchesForMonitor(PHLMONITOR monitor);

    void                             updateCentroid(SMonitorTouches& t);
    void                             startLongPressTimer(SMonitorTouches& t);
    void                             stopLongPressTimer(SMonitorTouches& t);
    void                             onLongPressTimeout(SMonitorTouches& t);

    void                             tryEmitTap(SMonitorTouches& t, uint32_t fingers, uint32_t timeMs, const Vector2D& center);

    bool                             tryBeginEdgeSwipe(SMonitorTouches& t, const STouchPoint& first, uint32_t timeMs);
    bool                             tryBeginMultiFingerGesture(SMonitorTouches& t, uint32_t timeMs);
    eGestureDirection                directionFromDelta(const Vector2D& delta) const;
    eEdge                            edgeFromPosition(const Vector2D& pos, PHLMONITOR monitor) const;

    std::vector<SP<SMonitorTouches>> m_monitorTouches;
    bool                             m_enabled        = true;
    bool                             m_needsCancel    = false;
    bool                             m_blockOnGesture = true;

    // configuration, loaded from config in reloadConfig()
    int   m_edgeMargin       = 10;  // px
    int   m_swipeThreshold   = 30;  // px before a swipe is recognized
    int   m_longPressDelayMs = 400; // ms
    float m_sensitivity      = 1.0F;
};

inline UP<CTouchGestureManager> g_pTouchGestureManager = makeUnique<CTouchGestureManager>();
