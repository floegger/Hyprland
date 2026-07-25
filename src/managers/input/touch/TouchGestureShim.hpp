#pragma once

#include "TouchGestureManager.hpp"

/*
 * CTouchGestureShim bridges CTouchGestureManager and CTrackpadGestures.
 *
 * It listens to the touch gesture manager's recognized swipe/pinch events and
 * feeds them into the existing trackpad gesture engine as synthetic
 * IPointer::SSwipe* / SPinch* events. This lets `hl.gesture()` actions such as
 * workspace swipe, move, resize, etc. work out of the box with touchscreen
 * input without duplicating gesture actions.
 */

class CTouchGestureShim {
  public:
    CTouchGestureShim();
    ~CTouchGestureShim();

  private:
    void                onGestureBegin(const CTouchGestureManager::SGestureEvent& ev);
    void                onGestureUpdate(const CTouchGestureManager::SGestureEvent& ev);
    void                onGestureEnd(const CTouchGestureManager::SGestureEvent& ev);

    CHyprSignalListener m_beginListener;
    CHyprSignalListener m_updateListener;
    CHyprSignalListener m_endListener;
};

inline UP<CTouchGestureShim> g_pTouchGestureShim;
