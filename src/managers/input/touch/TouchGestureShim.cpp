#include "TouchGestureShim.hpp"

#include "../trackpad/TrackpadGestures.hpp"
#include "../../../devices/IPointer.hpp"

CTouchGestureShim::CTouchGestureShim() {
    m_beginListener  = g_pTouchGestureManager->gestureBegin.listen([this](const auto& ev) { onGestureBegin(ev); });
    m_updateListener = g_pTouchGestureManager->gestureUpdate.listen([this](const auto& ev) { onGestureUpdate(ev); });
    m_endListener    = g_pTouchGestureManager->gestureEnd.listen([this](const auto& ev) { onGestureEnd(ev); });
}

CTouchGestureShim::~CTouchGestureShim() {
    ;
}

void CTouchGestureShim::onGestureBegin(const CTouchGestureManager::SGestureEvent& ev) {
    switch (ev.type) {
        case CTouchGestureManager::GESTURE_TYPE_SWIPE:
        case CTouchGestureManager::GESTURE_TYPE_EDGE_SWIPE: g_pTrackpadGestures->gestureBegin(IPointer::SSwipeBeginEvent{.timeMs = ev.timeMs, .fingers = ev.fingers}); break;
        case CTouchGestureManager::GESTURE_TYPE_PINCH: g_pTrackpadGestures->gestureBegin(IPointer::SPinchBeginEvent{.timeMs = ev.timeMs, .fingers = ev.fingers}); break;
        default: break;
    }
}

void CTouchGestureShim::onGestureUpdate(const CTouchGestureManager::SGestureEvent& ev) {
    switch (ev.type) {
        case CTouchGestureManager::GESTURE_TYPE_SWIPE:
        case CTouchGestureManager::GESTURE_TYPE_EDGE_SWIPE:
            g_pTrackpadGestures->gestureUpdate(IPointer::SSwipeUpdateEvent{.timeMs = ev.timeMs, .fingers = ev.fingers, .delta = ev.delta});
            break;
        case CTouchGestureManager::GESTURE_TYPE_PINCH:
            g_pTrackpadGestures->gestureUpdate(IPointer::SPinchUpdateEvent{.timeMs = ev.timeMs, .fingers = ev.fingers, .scale = ev.scale, .rotation = ev.rotation});
            break;
        default: break;
    }
}

void CTouchGestureShim::onGestureEnd(const CTouchGestureManager::SGestureEvent& ev) {
    switch (ev.type) {
        case CTouchGestureManager::GESTURE_TYPE_SWIPE:
        case CTouchGestureManager::GESTURE_TYPE_EDGE_SWIPE: g_pTrackpadGestures->gestureEnd(IPointer::SSwipeEndEvent{.timeMs = ev.timeMs, .cancelled = ev.cancelled}); break;
        case CTouchGestureManager::GESTURE_TYPE_PINCH: g_pTrackpadGestures->gestureEnd(IPointer::SPinchEndEvent{.timeMs = ev.timeMs, .cancelled = ev.cancelled}); break;
        default: break;
    }
}
