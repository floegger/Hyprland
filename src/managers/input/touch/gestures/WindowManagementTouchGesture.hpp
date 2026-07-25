#pragma once

#include "../TouchGestureManager.hpp"
#include "../../../../helpers/signal/Signal.hpp"

/*
 * CWindowManagementTouchGesture handles touch-based window management swipes.
 * Supports:
 * - Swipe down: toggle floating
 * - Swipe up:   toggle maximized fullscreen
 */
class CWindowManagementTouchGesture {
  public:
    CWindowManagementTouchGesture();
    ~CWindowManagementTouchGesture();

  private:
    void                onGestureEnd(const CTouchGestureManager::SGestureEvent& ev);
    CHyprSignalListener m_endListener;
};

inline UP<CWindowManagementTouchGesture> g_pWindowManagementTouchGesture = makeUnique<CWindowManagementTouchGesture>();
