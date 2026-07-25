#include "WindowManagementTouchGesture.hpp"

#include "../../../../Compositor.hpp"
#include "../../../../config/ConfigValue.hpp"
#include "../../../../config/shared/actions/ConfigActions.hpp"
#include "../../../../managers/fullscreen/FullscreenController.hpp"

CWindowManagementTouchGesture::CWindowManagementTouchGesture() {
    m_endListener = g_pTouchGestureManager->gestureEnd.listen([this](const auto& ev) { onGestureEnd(ev); });
}

CWindowManagementTouchGesture::~CWindowManagementTouchGesture() {
    ;
}

void CWindowManagementTouchGesture::onGestureEnd(const CTouchGestureManager::SGestureEvent& ev) {
    static auto PWM_FINGERS = CConfigValue<Config::INTEGER>("touch:gestures:window_management_fingers");

    // Only handle the configured finger count for window management swipes.
    if (ev.fingers != *PWM_FINGERS)
        return;

    if (ev.type != CTouchGestureManager::GESTURE_TYPE_SWIPE)
        return;

    // Swipe down → toggle floating
    if (ev.direction == CTouchGestureManager::GESTURE_DIRECTION_DOWN) {
        Config::Actions::floatWindow(Config::Actions::TOGGLE_ACTION_TOGGLE);
    }
    // Swipe up → toggle maximized fullscreen
    else if (ev.direction == CTouchGestureManager::GESTURE_DIRECTION_UP) {
        Config::Actions::fullscreenWindow(Fullscreen::FSMODE_MAXIMIZED, false);
    }
}
