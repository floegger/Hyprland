#pragma once

#include "../TouchGestureManager.hpp"
#include "../../../../helpers/signal/Signal.hpp"

/*
 * CWorkspaceSwipeTouchGesture handles workspace switching via touch gestures.
 * Typically triggered by 2-finger horizontal swipe on touchscreen.
 */
class CWorkspaceSwipeTouchGesture {
  public:
    CWorkspaceSwipeTouchGesture();
    ~CWorkspaceSwipeTouchGesture();

  private:
    void                onGestureEnd(const CTouchGestureManager::SGestureEvent& ev);
    CHyprSignalListener m_endListener;
};

inline UP<CWorkspaceSwipeTouchGesture> g_pWorkspaceSwipeTouchGesture = makeUnique<CWorkspaceSwipeTouchGesture>();
