#pragma once

#include "../../TouchGestureManager.hpp"
#include "../../../helpers/signal/Signal.hpp"
#include "../../../config/shared/ConfigValues.hpp"

/*
 * CWorkspaceSwipeTouchGesture handles workspace switching via touch gestures.
 * Typically triggered by 2-finger horizontal swipe on touchscreen.
 */
class CWorkspaceSwipeTouchGesture {
  public:
    CWorkspaceSwipeTouchGesture();
    ~CWorkspaceSwipeTouchGesture();

  private:
    void                onGestureUpdate(const CTouchGestureManager::SGestureEvent& ev);
    CHyprSignalListener m_updateListener;
};
