#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <string>

#include "Task.h"
#include "TaskManager.h"
#include "Notification.h"
#include "AddTaskDialog.h"

// Use Common Controls v6 for modern visuals (visual styles, double-buffering).
#pragma comment(linker, "/manifestdependency:\"type='win32' "  \
    "name='Microsoft.Windows.Common-Controls' version='6.0.0.0' " \
    "processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

// ── Control IDs ──────────────────────────────────────────────────────────────
#define IDC_LISTVIEW    1001
#define IDC_BTN_ADD     1002
#define IDC_BTN_DEL     1003
#define IDC_BTN_PAUSE   1004
#define IDC_LBL_TIME    1005
#define IDC_LBL_EFF     1006
#define ID_TIMER        1010
#define ID_TRAY         1011

#define WM_TRAY         (WM_USER + 1)

// ── ListView columns ─────────────────────────────────────────────────────────
#define COL_START   0
#define COL_END     1
#define COL_DESC    2
#define COL_STATUS  3

// ── Globals ───────────────────────────────────────────────────────────────────
static HWND           g_hWnd;
static HWND           g_hList;
static HWND           g_hBtnPause;
static HWND           g_hLblTime;
static HWND           g_hLblEff;
static HINSTANCE      g_hInst;
static HFONT          g_hTimeFnt = nullptr;
static NOTIFYICONDATA g_nid      = {};
static TaskManager    g_tm;

// ── Helpers ───────────────────────────────────────────────────────────────────
static void RefreshList() {
    int eff = g_tm.GetEffectiveSec();
    const auto& tasks = g_tm.Tasks();

    // Preserve selection index across refresh.
    int sel = ListView_GetNextItem(g_hList, -1, LVNI_SELECTED);

    ListView_DeleteAllItems(g_hList);

    int i = 0;
    for (const auto& t : tasks) {
        LVITEMW lvi = {};
        lvi.mask    = LVIF_TEXT;
        lvi.iItem   = i;

        std::wstring sStart = Task::SecsToStr(t.startSec);
        lvi.pszText = const_cast<LPWSTR>(sStart.c_str());
        ListView_InsertItem(g_hList, &lvi);

        std::wstring sEnd = Task::SecsToStr(t.endSec);
        ListView_SetItemText(g_hList, i, COL_END,  const_cast<LPWSTR>(sEnd.c_str()));
        ListView_SetItemText(g_hList, i, COL_DESC, const_cast<LPWSTR>(t.description.c_str()));

        LPCWSTR status = L"";
        switch (t.GetStatus(eff)) {
        case TaskStatus::Waiting: status = L"Ожидание"; break;
        case TaskStatus::Active:  status = L">> Активна"; break;
        case TaskStatus::Done:    status = L"Завершена";  break;
        }
        ListView_SetItemText(g_hList, i, COL_STATUS, const_cast<LPWSTR>(status));
        ++i;
    }

    // Restore selection.
    if (sel >= 0 && sel < ListView_GetItemCount(g_hList))
        ListView_SetItemState(g_hList, sel, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
}

static void UpdateTimeLabels() {
    SYSTEMTIME st;
    GetLocalTime(&st);

    wchar_t buf[64];
    swprintf_s(buf, L"%02d:%02d:%02d", st.wHour, st.wMinute, st.wSecond);
    SetWindowTextW(g_hLblTime, buf);

    int eff  = g_tm.GetEffectiveSec();
    int real = st.wHour * 3600 + st.wMinute * 60 + st.wSecond;
    int diff = real - eff;   // total pause offset in seconds

    if (g_tm.IsPaused()) {
        swprintf_s(buf, L"[ ПАУЗА ]  Эфф: %02d:%02d", eff / 3600, (eff % 3600) / 60);
    } else if (diff >= 60) {
        swprintf_s(buf, L"Сдвиг: +%d мин", diff / 60);
    } else {
        buf[0] = L'\0';
    }
    SetWindowTextW(g_hLblEff, buf);
}

// ── Window procedure ─────────────────────────────────────────────────────────
static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {

    // ── Creation ──────────────────────────────────────────────────────────────
    case WM_CREATE: {
        INITCOMMONCONTROLSEX icex = { sizeof(icex), ICC_LISTVIEW_CLASSES };
        InitCommonControlsEx(&icex);

        HFONT hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);

        // Bold larger font for the clock.
        g_hTimeFnt = CreateFontW(24, 0, 0, 0, FW_BOLD, 0, 0, 0,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                  CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                                  DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

        // Helper: create a child control with the default GUI font.
        auto Ctrl = [&](LPCWSTR cls, LPCWSTR txt, DWORD style,
                        int x, int y, int w, int h, int id) -> HWND {
            HWND hw = CreateWindowW(cls, txt,
                                    WS_CHILD | WS_VISIBLE | style,
                                    x, y, w, h, hWnd,
                                    (HMENU)(UINT_PTR)id, g_hInst, nullptr);
            SendMessageW(hw, WM_SETFONT, (WPARAM)hFont, 0);
            return hw;
        };

        Ctrl(L"BUTTON", L"Добавить задачу",  BS_PUSHBUTTON, 10,  10, 155, 32, IDC_BTN_ADD);
        Ctrl(L"BUTTON", L"Удалить выбранную", BS_PUSHBUTTON, 175, 10, 155, 32, IDC_BTN_DEL);
        g_hBtnPause = Ctrl(L"BUTTON", L"Пауза", BS_PUSHBUTTON, 340, 10, 120, 32, IDC_BTN_PAUSE);

        g_hLblTime = Ctrl(L"STATIC", L"00:00:00", SS_RIGHT, 470,  6, 300, 26, IDC_LBL_TIME);
        g_hLblEff  = Ctrl(L"STATIC", L"",          SS_RIGHT, 470, 32, 300, 18, IDC_LBL_EFF);
        SendMessageW(g_hLblTime, WM_SETFONT, (WPARAM)g_hTimeFnt, 0);

        // Task list.
        g_hList = CreateWindowExW(0, WC_LISTVIEW, L"",
                                   WS_CHILD | WS_VISIBLE | LVS_REPORT |
                                   LVS_SHOWSELALWAYS | WS_BORDER,
                                   10, 58, 760, 460,
                                   hWnd, (HMENU)IDC_LISTVIEW, g_hInst, nullptr);
        SendMessageW(g_hList, WM_SETFONT, (WPARAM)hFont, 0);
        ListView_SetExtendedListViewStyle(g_hList,
            LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);

        auto AddCol = [&](int idx, LPCWSTR txt, int w) {
            LVCOLUMNW c = {};
            c.mask    = LVCF_TEXT | LVCF_WIDTH;
            c.pszText = const_cast<LPWSTR>(txt);
            c.cx      = w;
            ListView_InsertColumn(g_hList, idx, &c);
        };
        AddCol(COL_START,  L"Начало",   80);
        AddCol(COL_END,    L"Конец",    80);
        AddCol(COL_DESC,   L"Задача",  470);
        AddCol(COL_STATUS, L"Статус",  120);

        // System-tray icon (used for balloon notifications).
        g_nid.cbSize           = sizeof(g_nid);
        g_nid.hWnd             = hWnd;
        g_nid.uID              = ID_TRAY;
        g_nid.uFlags           = NIF_ICON | NIF_TIP | NIF_MESSAGE;
        g_nid.uCallbackMessage = WM_TRAY;
        g_nid.hIcon            = LoadIconW(nullptr, IDI_APPLICATION);
        wcscpy_s(g_nid.szTip, L"Time Manager");
        Shell_NotifyIconW(NIM_ADD, &g_nid);

        g_tm.SetNotifyCallback([](const Task& t) {
            NotifyTaskDone(g_nid, t.description);
        });

        SetTimer(hWnd, ID_TIMER, 1000, nullptr);
        return 0;
    }

    // ── Resize: stretch the list to fill the window ───────────────────────────
    case WM_SIZE: {
        int W = LOWORD(lParam), H = HIWORD(lParam);
        SetWindowPos(g_hList,    nullptr, 10, 58, W - 20, H - 68, SWP_NOZORDER);
        SetWindowPos(g_hLblTime, nullptr, W - 310, 6,  300, 26, SWP_NOZORDER);
        SetWindowPos(g_hLblEff,  nullptr, W - 310, 32, 300, 18, SWP_NOZORDER);
        return 0;
    }

    // ── 1-second tick ────────────────────────────────────────────────────────
    case WM_TIMER:
        g_tm.Tick();
        UpdateTimeLabels();
        RefreshList();
        return 0;

    // ── Buttons ───────────────────────────────────────────────────────────────
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_BTN_ADD: {
            int s = 0, e = 0;
            std::wstring desc;
            if (ShowAddTaskDialog(hWnd, g_hInst, s, e, desc))
                g_tm.AddTask(s, e, desc);
            RefreshList();
            break;
        }
        case IDC_BTN_DEL: {
            int sel = ListView_GetNextItem(g_hList, -1, LVNI_SELECTED);
            if (sel >= 0) g_tm.RemoveTask(sel);
            RefreshList();
            break;
        }
        case IDC_BTN_PAUSE:
            if (g_tm.IsPaused()) {
                g_tm.Resume();
                SetWindowTextW(g_hBtnPause, L"Пауза");
            } else {
                g_tm.Pause();
                SetWindowTextW(g_hBtnPause, L"Продолжить");
            }
            UpdateTimeLabels();
            break;
        }
        return 0;

    // ── Custom-draw: colour active rows green, done rows grey ─────────────────
    case WM_NOTIFY: {
        LPNMHDR nm = reinterpret_cast<LPNMHDR>(lParam);
        if (nm->idFrom == IDC_LISTVIEW && nm->code == NM_CUSTOMDRAW) {
            auto* cd = reinterpret_cast<LPNMLVCUSTOMDRAW>(lParam);
            switch (cd->nmcd.dwDrawStage) {
            case CDDS_PREPAINT:
                return CDRF_NOTIFYITEMDRAW;
            case CDDS_ITEMPREPAINT: {
                int idx = static_cast<int>(cd->nmcd.dwItemSpec);
                if (idx >= 0 && idx < static_cast<int>(g_tm.Tasks().size())) {
                    int eff = g_tm.GetEffectiveSec();
                    switch (g_tm.Tasks()[idx].GetStatus(eff)) {
                    case TaskStatus::Active:
                        cd->clrTextBk = RGB(198, 239, 206);
                        cd->clrText   = RGB(0, 97, 0);
                        break;
                    case TaskStatus::Done:
                        cd->clrTextBk = RGB(242, 242, 242);
                        cd->clrText   = RGB(130, 130, 130);
                        break;
                    default:
                        break;
                    }
                }
                return CDRF_NEWFONT;
            }
            }
        }
        return CDRF_DODEFAULT;
    }

    // ── Tray: double-click restores window ────────────────────────────────────
    case WM_TRAY:
        if (lParam == WM_LBUTTONDBLCLK) {
            ShowWindow(hWnd, SW_RESTORE);
            SetForegroundWindow(hWnd);
        }
        return 0;

    // ── Cleanup ───────────────────────────────────────────────────────────────
    case WM_DESTROY:
        KillTimer(hWnd, ID_TIMER);
        Shell_NotifyIconW(NIM_DELETE, &g_nid);
        if (g_hTimeFnt) DeleteObject(g_hTimeFnt);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

// ── Entry point ───────────────────────────────────────────────────────────────
int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int nCmdShow) {
    g_hInst = hInst;

    WNDCLASSEXW wc    = {};
    wc.cbSize         = sizeof(wc);
    wc.lpfnWndProc    = WndProc;
    wc.hInstance      = hInst;
    wc.hCursor        = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground  = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName  = L"TimeManagerWnd";
    wc.hIcon          = LoadIconW(nullptr, IDI_APPLICATION);
    wc.hIconSm        = LoadIconW(nullptr, IDI_APPLICATION);
    RegisterClassExW(&wc);

    g_hWnd = CreateWindowExW(0, L"TimeManagerWnd", L"Time Manager",
                              WS_OVERLAPPEDWINDOW,
                              CW_USEDEFAULT, CW_USEDEFAULT, 820, 580,
                              nullptr, nullptr, hInst, nullptr);

    ShowWindow(g_hWnd, nCmdShow);
    UpdateWindow(g_hWnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}
