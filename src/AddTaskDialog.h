#pragma once
#include <windows.h>
#include <string>

// Shows a modal "Add Task" popup centred over hParent.
// Returns true and fills the out-params when the user clicks "Добавить".
bool ShowAddTaskDialog(HWND hParent, HINSTANCE hInst,
                       int& outStartSec, int& outEndSec,
                       std::wstring& outDesc);
