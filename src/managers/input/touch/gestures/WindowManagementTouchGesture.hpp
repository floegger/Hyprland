#pragma once

#include "../../TouchGestureManager.hpp"
#include "../../../helpers/signal/Signal.hpp"
#include "../../../config/ConfigValues.hpp"

/*
 * CWindowManagementTouchGesture handles touch-based window management operations.
 * Supports:
 * - Minimize: 3-finger swipe down
 * - Maximize: 3-finger swipe up
 * - Snap: 2-finger pinch for edge snapping
 */
class CWindowManagementTouchGesture {
  public:
    CWindowManagementTouchGesture();
    ~CWindowManagementTouchGesture();

  private:
    void                onGestureUpdate(const CTouchGestureManager::SGestureEvent& ev);
    CHyprSignalListener m_updateListener;
};
