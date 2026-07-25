#pragma once

#include "../defines.hpp"
#include "../helpers/signal/Signal.hpp"

#include <optional>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

class COSKManager {
  public:
    COSKManager();
    ~COSKManager();

    void show();
    void hide();
    void toggle();

    bool isRunning() const;

  private:
    void                 start();
    void                 stop();
    bool                 sendSignal(int sig);
    void                 markDead();

    std::optional<pid_t> m_pid;

    struct {
        CHyprSignalListener start;
        CHyprSignalListener exit;
    } m_listeners;
};

inline UP<COSKManager> g_pOSKManager;
