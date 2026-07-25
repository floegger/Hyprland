#pragma once

#include "../TouchGestureManager.hpp"
#include "../../../../helpers/signal/Signal.hpp"

/*
 * COverviewTouchGesture is a touch-native gesture that shows an overview/expose of all windows.
 * It's triggered by a configured multi-finger tap on a touchscreen.
 */
class COverviewTouchGesture {
  public:
    COverviewTouchGesture();
    ~COverviewTouchGesture();

  private:
    void                onTouchTap(const CTouchGestureManager::SGestureEvent& ev);
    CHyprSignalListener m_tapListener;
};

inline UP<COverviewTouchGesture> g_pOverviewTouchGesture = makeUnique<COverviewTouchGesture>();
