#pragma once

#include "../../TouchGestureManager.hpp"
#include "../../../helpers/signal/Signal.hpp"

/*
 * COverviewTouchGesture is a touch-native gesture that shows an overview/expose of all windows.
 * It's triggered by a 3-finger tap or swipe (configurable) on a touchscreen.
 */
class COverviewTouchGesture {
  public:
    COverviewTouchGesture();
    ~COverviewTouchGesture();

  private:
    void                onGestureBegin(const CTouchGestureManager::SGestureEvent& ev);
    CHyprSignalListener m_beginListener;
};

inline UP<COverviewTouchGesture> g_pOverviewTouchGesture = makeUnique<COverviewTouchGesture>();
