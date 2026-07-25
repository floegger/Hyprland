#pragma once

#include "../../TouchGestureManager.hpp"
#include "../../../helpers/signal/Signal.hpp"

/*
 * COSCToggleTouchGesture is a touch-native gesture that toggles the on-screen keyboard (OSK).
 * It can be bound to any touch gesture pattern, e.g., 4-finger tap.
 */
class COSCToggleTouchGesture {
  public:
    COSCToggleTouchGesture();
    ~COSKToggleTouchGesture();

  private:
    void                onGestureBegin(const CTouchGestureManager::SGestureEvent& ev);
    CHyprSignalListener m_beginListener;
};

inline UP<COSCToggleTouchGesture> g_pOSCToggleTouchGesture = makeUnique<COSCToggleTouchGesture>();
