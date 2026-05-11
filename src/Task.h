#pragma once
#include <string>

enum class TaskStatus { Waiting, Active, Done };

struct Task {
    int startSec   = 0;   // seconds from midnight
    int endSec     = 0;
    std::wstring description;
    bool notified  = false;

    TaskStatus GetStatus(int effectiveSec) const {
        if (effectiveSec < startSec)  return TaskStatus::Waiting;
        if (effectiveSec >= endSec)   return TaskStatus::Done;
        return TaskStatus::Active;
    }

    static std::wstring SecsToStr(int sec) {
        wchar_t buf[8];
        swprintf_s(buf, L"%02d:%02d", sec / 3600, (sec % 3600) / 60);
        return buf;
    }
};
