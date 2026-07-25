#include "OSKManager.hpp"

#include "../Compositor.hpp"
#include "../config/ConfigValue.hpp"
#include "../config/supplementary/executor/Executor.hpp"
#include "../event/EventBus.hpp"

#include <cerrno>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

COSKManager::COSKManager() {
    m_listeners.start = Event::bus()->m_events.start.listen([this] {
        static auto P_ENABLED = CConfigValue<Config::BOOL>("general:onscreen_keyboard");
        if (!*P_ENABLED)
            return;

        if (!isRunning())
            start();
    });

    m_listeners.exit = Event::bus()->m_events.exit.listen([this] { stop(); });
}

COSKManager::~COSKManager() {
    stop();
}

void COSKManager::markDead() {
    if (m_pid.has_value()) {
        // Non-blocking reap so we don't leave a zombie.
        int status = 0;
        waitpid(m_pid.value(), &status, WNOHANG);
    }

    m_pid.reset();
}

void COSKManager::start() {
    if (isRunning())
        return;

    static auto P_COMMAND = CConfigValue<Config::STRING>("general:onscreen_keyboard_command");

    const auto  CMD = std::string{*P_COMMAND};
    if (CMD.empty()) {
        Log::logger->log(Log::WARN, "OSK enabled but no command configured");
        return;
    }

    const auto PID = Config::Supplementary::executor()->spawnRaw(CMD);
    if (!PID || !*PID) {
        Log::logger->log(Log::ERR, "Failed to start on-screen keyboard: {}", CMD);
        return;
    }

    m_pid = static_cast<pid_t>(*PID);
    Log::logger->log(Log::DEBUG, "Started on-screen keyboard (pid {})", m_pid.value());
}

void COSKManager::stop() {
    if (!m_pid.has_value())
        return;

    const auto PID = m_pid.value();

    if (kill(PID, SIGTERM) == 0) {
        int status = 0;
        waitpid(PID, &status, WNOHANG);
    }

    // If the process is still alive after a non-blocking wait, force kill it.
    if (kill(PID, 0) == 0)
        kill(PID, SIGKILL);

    markDead();
}

bool COSKManager::isRunning() const {
    if (!m_pid.has_value())
        return false;

    if (kill(m_pid.value(), 0) != 0) {
        const_cast<COSKManager*>(this)->markDead();
        return false;
    }

    return true;
}

bool COSKManager::sendSignal(int sig) {
    if (!isRunning())
        return false;

    const auto PID = m_pid.value();
    if (kill(PID, sig) == 0)
        return true;

    Log::logger->log(Log::WARN, "Failed to send signal {} to on-screen keyboard (pid {}): {}", sig, PID, errno);
    markDead();
    return false;
}

void COSKManager::show() {
    static auto P_ENABLED = CConfigValue<Config::BOOL>("general:onscreen_keyboard");
    if (!*P_ENABLED)
        return;

    if (!isRunning())
        start();
    else
        sendSignal(SIGUSR2);
}

void COSKManager::hide() {
    if (!isRunning())
        return;

    sendSignal(SIGUSR1);
}

void COSKManager::toggle() {
    static auto P_ENABLED = CConfigValue<Config::BOOL>("general:onscreen_keyboard");
    if (!*P_ENABLED)
        return;

    if (!isRunning())
        start();
    else
        sendSignal(SIGRTMIN);
}
