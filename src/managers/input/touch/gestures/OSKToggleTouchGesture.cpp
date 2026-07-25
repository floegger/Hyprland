#include "OSKToggleTouchGesture.hpp"

#include "../../../Compositor.hpp"
#include "../../../config/shared/actions/ConfigActions.hpp"

COSCToggleTouchGesture::COSCToggleTouchGesture() {
    m_beginListener = g_pTouchGestureManager->gestureBegin.listen([this](const auto& ev) { onGestureBegin(ev); });
}

COSKToggleTouchGesture::~COSKToggleTouchGesture() {
    ;
}

void COSCToggleTouchGesture::onGestureBegin(const CTouchGestureManager::SGestureEvent& ev) {
    // Check for configured finger count
    if (ev.fingers != g_pConfigValue->getConfigValue("touch:gestures:osk_toggle_fingers")->intVal)
        return;

    // Dispatch the OSK toggle action using existing infrastructure
    Config::Actions::osCToggle();
}
