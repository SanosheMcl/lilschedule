#pragma once
#include <windows.h>
#include <shellapi.h>
#include <string>

// Shows a balloon tip from the system-tray icon and plays a system sound.
void NotifyTaskDone(NOTIFYICONDATA& nid, const std::wstring& taskDesc);
