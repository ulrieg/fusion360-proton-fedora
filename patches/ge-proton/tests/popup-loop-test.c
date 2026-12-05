/* Wine-Wayland popup loop reproducer.
 *
 * Opens a normal window, then after 2 s an owned popup that doesn't touch it
 * (300 px beyond its bottom-right corner). The compositor dismisses such a
 * popup; Wine recreates it at the same place, it's dismissed again, and so on.
 * Watch the log for "Compositor dismissed popup". Close the window to quit.
 *
 * Build: x86_64-w64-mingw32-gcc -municode -mwindows popup-loop-test.c -o popup-loop-test.exe
 */
#include <windows.h>

static HWND owner;

static LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    if (hwnd == owner && msg == WM_TIMER)
    {
        RECT rect;
        HWND popup;

        KillTimer(hwnd, 1);
        GetWindowRect(owner, &rect);
        /* Owned, no caption, shown without activating: Wine-Wayland makes it an xdg_popup. */
        popup = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"PopupLoopTest", L"popup",
                                WS_POPUP, rect.right + 300, rect.bottom + 300, 20, 20,
                                owner, NULL, GetModuleHandleW(NULL), NULL);
        SetWindowPos(popup, HWND_TOP, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
        return 0;
    }
    if (hwnd == owner && msg == WM_DESTROY)
    {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE prev, PWSTR cmdline, int show)
{
    WNDCLASSW wc = {0};
    MSG msg;

    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"PopupLoopTest";
    RegisterClassW(&wc);

    owner = CreateWindowExW(0, L"PopupLoopTest", L"Popup loop test (close to quit)",
                            WS_OVERLAPPEDWINDOW, 50, 50, 300, 200, NULL, NULL, instance, NULL);
    ShowWindow(owner, SW_SHOW);
    /* Give the compositor time to map the owner before the popup appears. */
    SetTimer(owner, 1, 2000, NULL);

    while (GetMessageW(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
