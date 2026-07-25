#include "WorkspaceSwipeTouchGesture.hpp"

#include "../../../Compositor.hpp"
#include "../../../config/shared/actions/ConfigActions.hpp"
#include "../../../config/ConfigManager.hpp"

CWorkspaceSwipeTouchGesture::CWorkspaceSwipeTouchGesture() {
    m_updateListener = g_pTouchGestureManager->gestureUpdate.listen([this](const auto& ev) { onGestureUpdate(ev); });
}

CWorkspaceSwipeTouchGesture::~CWorkspaceSwipeTouchGesture() {
    ;
}

void CWorkspaceSwipeTouchGesture::onGestureUpdate(const CTouchGestureManager::SGestureEvent& ev) {
    // Check if workspace switch gesture is enabled
    bool workspaceSwipeEnabled = g_pConfigValue->getConfigValue("touch:gestures:workspace_swipe_enabled")->boolVal;

    if (!workspaceSwipeEnabled) {
        return;
    }

    // Only handle 2-finger swipes for workspace switching
    if (ev.fingers != 2 || ev.type != GESTURE_TYPE_SWIPE)
        return;

    // Use existing action system to switch workspaces by direction
    Config::Actions::changeWorkspaceByDirection(ev.direction);
}
