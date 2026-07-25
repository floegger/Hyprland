#include "WindowManagementTouchGesture.hpp"

#include "../../../Compositor.hpp"
#include "../../../config/shared/actions/ConfigActions.hpp"
#include "../../../config/ConfigManager.hpp"

CWindowManagementTouchGesture::CWindowManagementTouchGesture() {
    m_updateListener = g_pTouchGestureManager->gestureUpdate.listen([this](const auto& ev) { onGestureUpdate(ev); });
}

CWindowManagementTouchGesture::~CWindowManagementTouchGesture() {
    ;
}

void CWindowManagementTouchGesture::onGestureUpdate(const CTouchGestureManager::SGestureEvent& ev) {
    // Check if window management gestures are enabled (use configured finger count)
    int requiredFingers = g_pConfigValue->getConfigValue("touch:gestures:window_management_fingers")->intVal;

    if (ev.fingers != requiredFingers) {
        return;
    }

    switch (ev.type) {
        case CTouchGestureManager::GESTURE_TYPE_SWIPE:
            // 3-finger swipe down → minimize
            if (ev.direction == CTouchGestureManager::GESTURE_DIRECTION_DOWN) {
                Config::Actions::minimizeWindow();
            }
            // 3-finger swipe up → maximize/restore
            else if (ev.direction == CTouchGestureManager::GESTURE_DIRECTION_UP) {
                Config::Actions::toggleFloating();
            }
            break;

        case CTouchGestureManager::GESTURE_TYPE_PINCH:
            // 2-finger pinch → snap to edges/corners
            if (ev.fingers == 2 && ev.type == CTouchGestureManager::GESTURE_TYPE_PINCH) {
                Config::Actions::sizeToGroupOrMonitor();
            }
            break;

        default:
            // Ignore other gesture types for window management
            break;
    }
}
