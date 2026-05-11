#include "AddTaskDialog.h"

struct DlgData {
    bool         confirmed  = false;
    int          startSec   = 0;
    int          endSec     = 0;
    std::wstring description;
    HWND         hEditStart = nullptr;
    HWND         hEditEnd   = nullptr;
    HWND         hEditDesc  = nullptr;
};

static bool ParseTime(HWND hEdit, int& outSec) {
    wchar_t buf[32] = {};
    GetWindowTextW(hEdit, buf, 32);
    int h = 0, m = 0;
    if (swscanf_s(buf, L"%d:%d", &h, &m) != 2) return false;
    if (h < 0 || h > 23 || m < 0 || m > 59)    return false;
    outSec = h * 3600 + m * 60;
    return true;
}

static LRESULT CALLBACK DlgWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    DlgData* d = reinterpret_cast<DlgData*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));

    switch (msg) {
    case WM_CREATE: {
        auto cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        d = reinterpret_cast<DlgData*>(cs->lpCreateParams);
        SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(d));

        HFONT     hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
        HINSTANCE hInst = cs->hInstance;

        auto lbl = [&](LPCWSTR t, int x, int y, int w, int h) {
            HWND hw = CreateWindowW(L"STATIC", t, WS_CHILD | WS_VISIBLE,
                                    x, y, w, h, hWnd, nullptr, hInst, nullptr);
            SendMessageW(hw, WM_SETFONT, (WPARAM)hFont, 0);
        };
        auto edt = [&](int x, int y, int w, int h, DWORD extra = 0) -> HWND {
            HWND hw = CreateWindowW(L"EDIT", L"",
                                    WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL | extra,
                                    x, y, w, h, hWnd, nullptr, hInst, nullptr);
            SendMessageW(hw, WM_SETFONT, (WPARAM)hFont, 0);
            return hw;
        };
        auto btn = [&](LPCWSTR t, int id, int x, int y, int w, int h) {
            HWND hw = CreateWindowW(L"BUTTON", t, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                    x, y, w, h, hWnd, (HMENU)(UINT_PTR)id, hInst, nullptr);
            SendMessageW(hw, WM_SETFONT, (WPARAM)hFont, 0);
        };

        lbl(L"Начало (ЧЧ:ММ):",   10, 18, 120, 18);
        d->hEditStart = edt(135, 15, 80, 22);
        SetWindowTextW(d->hEditStart, L"09:00");

        lbl(L"Конец (ЧЧ:ММ):",    10, 50, 120, 18);
        d->hEditEnd = edt(135, 47, 80, 22);
        SetWindowTextW(d->hEditEnd, L"10:00");

        lbl(L"Описание:",          10, 82, 120, 18);
        d->hEditDesc = edt(10, 102, 330, 65, ES_MULTILINE | ES_WANTRETURN | ES_AUTOVSCROLL);

        btn(L"Добавить", IDOK,     205, 182, 135, 28);
        btn(L"Отмена",   IDCANCEL,  65, 182, 130, 28);
        return 0;
    }

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK) {
            int s = 0, e = 0;
            if (!ParseTime(d->hEditStart, s) || !ParseTime(d->hEditEnd, e)) {
                MessageBoxW(hWnd,
                    L"Неверный формат. Используйте ЧЧ:ММ (например, 09:30)",
                    L"Ошибка", MB_OK | MB_ICONERROR);
                return 0;
            }
            if (e <= s) {
                MessageBoxW(hWnd,
                    L"Время окончания должно быть позже начала",
                    L"Ошибка", MB_OK | MB_ICONERROR);
                return 0;
            }
            wchar_t desc[2048] = {};
            GetWindowTextW(d->hEditDesc, desc, 2048);
            d->startSec   = s;
            d->endSec     = e;
            d->description = desc;
            d->confirmed  = true;
            DestroyWindow(hWnd);
        } else if (LOWORD(wParam) == IDCANCEL) {
            DestroyWindow(hWnd);
        }
        return 0;

    case WM_CLOSE:
        DestroyWindow(hWnd);
        return 0;

    case WM_DESTROY:
        // Wake up the nested message loop below.
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

bool ShowAddTaskDialog(HWND hParent, HINSTANCE hInst,
                       int& outStartSec, int& outEndSec,
                       std::wstring& outDesc) {
    static bool registered = false;
    if (!registered) {
        WNDCLASSW wc    = {};
        wc.lpfnWndProc  = DlgWndProc;
        wc.hInstance    = hInst;
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.lpszClassName = L"TM_AddTaskDlg";
        wc.hCursor      = LoadCursorW(nullptr, IDC_ARROW);
        RegisterClassW(&wc);
        registered = true;
    }

    DlgData data;

    RECT r;
    GetWindowRect(hParent, &r);
    const int W = 370, H = 230;
    int cx = (r.left + r.right) / 2 - W / 2;
    int cy = (r.top  + r.bottom) / 2 - H / 2;

    HWND hDlg = CreateWindowW(L"TM_AddTaskDlg", L"Новая задача",
                               WS_POPUP | WS_CAPTION | WS_SYSMENU,
                               cx, cy, W, H,
                               hParent, nullptr, hInst, &data);
    if (!hDlg) return false;

    EnableWindow(hParent, FALSE);
    ShowWindow(hDlg, SW_SHOW);
    UpdateWindow(hDlg);

    // Nested message loop — runs until DlgWndProc posts WM_QUIT on destroy.
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    EnableWindow(hParent, TRUE);
    SetForegroundWindow(hParent);

    if (data.confirmed) {
        outStartSec = data.startSec;
        outEndSec   = data.endSec;
        outDesc     = data.description;
        return true;
    }
    return false;
}
