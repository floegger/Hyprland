#include "OSKToggleTouchGesture.hpp"

#include "../../../../Compositor.hpp"
#include "../../../../config/ConfigValue.hpp"
#include "../../../../config/shared/actions/ConfigActions.hpp"

COSKToggleTouchGesture::COSKToggleTouchGesture() {
    m_tapListener = g_pTouchGestureManager->touchTap.listen([this](const auto& ev) { onTouchTap(ev); });
}

COSKToggleTouchGesture::~COSKToggleTouchGesture() {
    ;
}

void COSKToggleTouchGesture::onTouchTap(const CTouchGestureManager::SGestureEvent& ev) {
    static auto POSK_FINGERS = CConfigValue<Config::INTEGER>("touch:gestures:osk_toggle_fingers");

    if (ev.fingers != *POSK_FINGERS)
        return;

    Config::Actions::osKToggle();
}
