#include "TaskManager.h"
#include <algorithm>

int TaskManager::RealSecFromMidnight() {
    SYSTEMTIME st;
    GetLocalTime(&st);
    return st.wHour * 3600 + st.wMinute * 60 + st.wSecond;
}

int TaskManager::GetEffectiveSec() const {
    int real = RealSecFromMidnight();
    ULONGLONG paused = m_totalPausedMs;
    if (m_paused)
        paused += GetTickCount64() - m_pauseStartMs;
    int pausedSec = static_cast<int>(paused / 1000);
    return real - pausedSec;
}

void TaskManager::AddTask(int startSec, int endSec, const std::wstring& desc) {
    Task t;
    t.startSec   = startSec;
    t.endSec     = endSec;
    t.description = desc;
    t.notified   = false;
    m_tasks.push_back(t);
    std::sort(m_tasks.begin(), m_tasks.end(), [](const Task& a, const Task& b) {
        return a.startSec < b.startSec;
    });
}

void TaskManager::RemoveTask(int index) {
    if (index >= 0 && index < static_cast<int>(m_tasks.size()))
        m_tasks.erase(m_tasks.begin() + index);
}

void TaskManager::Tick() {
    if (m_paused) return;
    int eff = GetEffectiveSec();
    for (auto& task : m_tasks) {
        if (!task.notified && task.GetStatus(eff) == TaskStatus::Done) {
            task.notified = true;
            if (m_notify) m_notify(task);
        }
    }
}

void TaskManager::Pause() {
    if (!m_paused) {
        m_paused       = true;
        m_pauseStartMs = GetTickCount64();
    }
}

void TaskManager::Resume() {
    if (m_paused) {
        m_totalPausedMs += GetTickCount64() - m_pauseStartMs;
        m_paused = false;
    }
}
