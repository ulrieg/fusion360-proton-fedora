/* opengl32 reproducer: a context left current by an exiting thread.
 *
 * A worker thread makes a context current and exits without releasing it.
 * Afterwards the main thread tries to make the same context current again.
 * Windows: OK. Wine without the fix: FAIL (the context stays bound to the
 * dead thread).
 *
 * The output also goes to gl-thread-exit-test.txt next to the .exe, since
 * Proton doesn't show a console program's output.
 *
 * Build: x86_64-w64-mingw32-gcc gl-thread-exit-test.c -o gl-thread-exit-test.exe -lopengl32 -lgdi32
 */
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static FILE *out;

static void report(const char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
    if (out)
    {
        va_start(args, fmt);
        vfprintf(out, fmt, args);
        va_end(args);
        fflush(out);
    }
}

static HDC dc;
static HGLRC ctx;

static DWORD WINAPI worker(void *arg)
{
    BOOL ret = wglMakeCurrent(dc, ctx);
    report("worker thread: wglMakeCurrent %s, exiting without releasing\n", ret ? "OK" : "FAILED");
    return 0; /* no wglMakeCurrent(NULL, NULL) */
}

int main(void)
{
    PIXELFORMATDESCRIPTOR pfd = { sizeof(pfd), 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
                                  PFD_TYPE_RGBA, 32 };
    HWND hwnd;
    HANDLE thread;
    BOOL ret;
    char path[MAX_PATH], *p;

    GetModuleFileNameA(NULL, path, MAX_PATH);
    if ((p = strrchr(path, '.'))) strcpy(p, ".txt");
    out = fopen(path, "w");

    hwnd = CreateWindowA("static", "gl-thread-exit-test", WS_POPUP, 0, 0, 64, 64, NULL, NULL, NULL, NULL);
    dc = GetDC(hwnd);
    if (!SetPixelFormat(dc, ChoosePixelFormat(dc, &pfd), &pfd) || !(ctx = wglCreateContext(dc)))
    {
        report("setup failed (error %lu)\n", GetLastError());
        return 2;
    }

    ret = wglMakeCurrent(dc, ctx);
    report("main thread:   wglMakeCurrent %s\n", ret ? "OK" : "FAILED");
    wglMakeCurrent(NULL, NULL);

    thread = CreateThread(NULL, 0, worker, NULL, 0, NULL);
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);

    SetLastError(0);
    ret = wglMakeCurrent(dc, ctx);
    report("main thread:   wglMakeCurrent after the worker exited: %s (error %lu)\n",
           ret ? "OK" : "FAILED", ret ? 0 : GetLastError());
    report("RESULT: %s\n", ret ? "OK - context usable again" : "FAIL - context still bound to the exited thread");

    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(ctx);
    ReleaseDC(hwnd, dc);
    DestroyWindow(hwnd);
    if (out) fclose(out);
    return ret ? 0 : 1;
}
