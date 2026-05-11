#pragma once
#include <vector>
#include <functional>
#include <windows.h>
#include "Task.h"

class TaskManager {
public:
    using NotifyCallback = std::function<void(const Task&)>;

    void SetNotifyCallback(NotifyCallback cb) { m_notify = cb; }

    void AddTask(int startSec, int endSec, const std::wstring& desc);
    void RemoveTask(int index);

    // Called every second by the timer; fires notifications when tasks expire.
    void Tick();

    void Pause();
    void Resume();
    bool IsPaused() const { return m_paused; }

    // Real wall-clock time minus accumulated pause duration.
    int GetEffectiveSec() const;

    const std::vector<Task>& Tasks() const { return m_tasks; }

private:
    std::vector<Task>  m_tasks;
    bool               m_paused        = false;
    ULONGLONG          m_pauseStartMs  = 0;
    ULONGLONG          m_totalPausedMs = 0;
    NotifyCallback     m_notify;

    static int RealSecFromMidnight();
};
