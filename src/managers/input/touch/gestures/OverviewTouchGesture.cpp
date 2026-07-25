#include "OverviewTouchGesture.hpp"

#include "../../../Compositor.hpp"
#include "../../../config/shared/actions/ConfigActions.hpp"

COverviewTouchGesture::COverviewTouchGesture() {
    m_beginListener = g_pTouchGestureManager->gestureBegin.listen([this](const auto& ev) { onGestureBegin(ev); });
}

COverviewTouchGesture::~COverviewTouchGesture() {
    ;
}

void COverviewTouchGesture::onGestureBegin(const CTouchGestureManager::SGestureEvent& ev) {
    // Check for configured finger count
    if (ev.fingers != g_pConfigValue->getConfigValue("touch:gestures:overview_fingers")->intVal)
        return;

    // Dispatch the overview action using existing infrastructure
    Config::Actions::overview();
}
