// xscreenstest_win32.cpp -- [patched] CowKit 0.39.20, requested by Forrest Cowcat: Windows' half of xscreenstest.c (windows.h and X's
// headers do not go together).  Part of CowKit (MIT), Copyright (c) 2026 Forrest Cowcat.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <stdlib.h>

extern "C" {

void screensBegin(void)
{
#ifdef __CYGWIN__   // [patched] 0.39.23, requested by Forrest Cowcat
    unsetenv("COWKIT_X11_SCALE");
    setenv("COWKIT_X11_DPI", "screens", 1);
#else
    _putenv("COWKIT_X11_SCALE=");
    _putenv("COWKIT_X11_DPI=screens");
#endif     // as on Windows 10 1703 and newer, whatever this Windows (or Wine) says
}

void screensWait(void)
{
    Sleep(25);
}

void* screensWindow(const char* title)
{
    return FindWindowA(nullptr, title);
}

void screensDpi(void* h, int dpi)
{
    RECT r;
    GetWindowRect(static_cast<HWND>(h), &r);   // (Windows suggests a place and a size; the size is counted anew by whoever gets it)
    SendMessageW(static_cast<HWND>(h), 0x02e0 /* WM_DPICHANGED */, MAKEWPARAM(dpi, dpi), reinterpret_cast<LPARAM>(&r));
}

void screensClient(void* h, int* x, int* y, int* w, int* hh)
{
    RECT c;
    POINT p = { 0, 0 };
    GetClientRect(static_cast<HWND>(h), &c);
    ClientToScreen(static_cast<HWND>(h), &p);
    *x = p.x;
    *y = p.y;
    *w = c.right;
    *hh = c.bottom;
}

void screensMouse(void* h, int x, int y)
{
    SendMessageW(static_cast<HWND>(h), WM_MOUSEMOVE, 0, MAKELPARAM(x, y));
}

unsigned long screensPixel(void* h, int x, int y)
{
    POINT p = { x, y };
    ClientToScreen(static_cast<HWND>(h), &p);
    HDC dc = GetDC(nullptr);
    const COLORREF c = GetPixel(dc, p.x, p.y);
    ReleaseDC(nullptr, dc);
    return (static_cast<unsigned long>(GetRValue(c)) << 16) | (static_cast<unsigned long>(GetGValue(c)) << 8) | GetBValue(c);
}

}
