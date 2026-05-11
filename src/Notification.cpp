#include "Notification.h"
#include <mmsystem.h>

void NotifyTaskDone(NOTIFYICONDATA& nid, const std::wstring& taskDesc) {
    PlaySound(L"SystemAsterisk", nullptr, SND_ALIAS | SND_ASYNC);

    nid.uFlags     = NIF_ICON | NIF_TIP | NIF_INFO | NIF_MESSAGE;
    nid.dwInfoFlags = NIIF_INFO;
    nid.uTimeout   = 8000;

    wcscpy_s(nid.szInfoTitle, L"Задача завершена");

    std::wstring msg = taskDesc.size() > 200 ? taskDesc.substr(0, 200) + L"..." : taskDesc;
    wcscpy_s(nid.szInfo, msg.c_str());

    Shell_NotifyIconW(NIM_MODIFY, &nid);
}
