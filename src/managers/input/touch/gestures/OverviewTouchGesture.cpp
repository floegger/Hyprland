#include "OverviewTouchGesture.hpp"

#include "../../../../Compositor.hpp"
#include "../../../../config/ConfigValue.hpp"
#include "../../../../config/shared/actions/ConfigActions.hpp"

COverviewTouchGesture::COverviewTouchGesture() {
    m_tapListener = g_pTouchGestureManager->touchTap.listen([this](const auto& ev) { onTouchTap(ev); });
}

COverviewTouchGesture::~COverviewTouchGesture() {
    ;
}

void COverviewTouchGesture::onTouchTap(const CTouchGestureManager::SGestureEvent& ev) {
    static auto POVERVIEW_FINGERS = CConfigValue<Config::INTEGER>("touch:gestures:overview_fingers");

    if (ev.fingers != *POVERVIEW_FINGERS)
        return;

    Config::Actions::overview();
}
