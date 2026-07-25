#pragma once

#include "../TouchGestureManager.hpp"
#include "../../../../helpers/signal/Signal.hpp"

/*
 * COSKToggleTouchGesture is a touch-native gesture that toggles the on-screen keyboard (OSK).
 * It is triggered by a configured multi-finger tap.
 */
class COSKToggleTouchGesture {
  public:
    COSKToggleTouchGesture();
    ~COSKToggleTouchGesture();

  private:
    void                onTouchTap(const CTouchGestureManager::SGestureEvent& ev);
    CHyprSignalListener m_tapListener;
};

inline UP<COSKToggleTouchGesture> g_pOSKToggleTouchGesture = makeUnique<COSKToggleTouchGesture>();
