#include "WorkspaceSwipeTouchGesture.hpp"

#include "../../../../Compositor.hpp"
#include "../../../../config/ConfigValue.hpp"
#include "../../../../config/shared/actions/ConfigActions.hpp"

CWorkspaceSwipeTouchGesture::CWorkspaceSwipeTouchGesture() {
    m_endListener = g_pTouchGestureManager->gestureEnd.listen([this](const auto& ev) { onGestureEnd(ev); });
}

CWorkspaceSwipeTouchGesture::~CWorkspaceSwipeTouchGesture() {
    ;
}

void CWorkspaceSwipeTouchGesture::onGestureEnd(const CTouchGestureManager::SGestureEvent& ev) {
    static auto PWORKSPACE_SWIPE_ENABLED = CConfigValue<Config::BOOL>("touch:gestures:workspace_swipe_enabled");

    if (!*PWORKSPACE_SWIPE_ENABLED)
        return;

    // Only handle 2-finger swipes for workspace switching.
    if (ev.fingers != 2 || ev.type != CTouchGestureManager::GESTURE_TYPE_SWIPE)
        return;

    // Map swipe direction to relative workspace name.
    std::string target;
    switch (ev.direction) {
        case CTouchGestureManager::GESTURE_DIRECTION_LEFT: target = "r-1"; break;
        case CTouchGestureManager::GESTURE_DIRECTION_RIGHT: target = "r+1"; break;
        default: return;
    }

    Config::Actions::changeWorkspace(target);
}
