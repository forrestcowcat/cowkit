/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
 * input through a backend (Qt 6 in cowkit_x11/qt; Win32 in cowkit_x11/win32). Written from
 * scratch; the libX11 source files that do not talk to an X server are compiled as they are, and
 * these files take the place of the ones that do, one file each, under the same names.
 * Its first use: porting Consed to Windows with its own Motif code unchanged (the Consed 29 Motif
 * line, tier 3b). Consed was written by David Gordon in Phil Green's group at the University of
 * Washington (Department of Genome Sciences). With thanks to the University of Washington, and
 * to Phil Green, David Gordon and Brent Ewing, whose permission to port Consed made all of this
 * possible. Consed first came to its author in Gerard McNeil's bioinformatics course at York
 * College, City University of New York -- a course its author then dropped.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 * and associated documentation files, to deal in the software without restriction, subject to
 * the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
 */
// backend_win32.cpp -- [patched] CowKit 0.37.11 (tier 3a-M1), requested by Forrest Cowcat.
// cowkit_x11's Win32 window half (backend.h): a top-level X window is a Win32 window (HWND) of its
// own window class, its surface shown with GDI (StretchDIBits), input, focus, cursors, the clipboard
// and the program's wait straight from Win32 -- no QWindow, no Qt event loop.  Drawing is the
// drawing half's (core/backend_draw.h): for now QPainter (qt/draw_qt.cpp, tier 3a's stepping stone,
// claude/consed_big_merge_layout.md); GDI takes its place piece by piece, and then no Qt is left.
// It does what qt/backend_qt.cpp does, function for function, the Win32 way; where the two differ it
// says so.  Only Windows headers here (no Qt, no X: cowkit_x11/check_headers.cmake).
//
// ([patched] 0.39.20, requested by Forrest Cowcat: each window by the scale of the screen it is on, Windows 10 1703 and newer; see ScaleOf.)
// Coordinates: X sees logical pixels, as on the Qt backend.  This file scales by the system DPI itself:
// one factor for the whole screen (dpi / 96), X pixel -> screen pixel: at 200% each 2 x 2; at 125%, 150% ...
// ([patched] 0.39.14, requested by Forrest Cowcat) by core/enlarge.h, every stroke equally wide (was nearest neighbour).
// ([patched] 0.39.14, requested by Forrest Cowcat) For that the process has to say that it knows about DPI (makeDpiAware).  Until
// 0.39.13 it did so only where Qt drew: with GDI alone Windows told it 96 and enlarged the window itself, blurred.
// NOT PORTED YET: monitors with different DPI (windows keep the system factor; Windows enlarges or shrinks
// them on the others).
// Calls Windows added after XP (GetDpiForSystem, AddClipboardFormatListener ...) are looked up at
// run time, so the same code can later run on XP (it then has 96 dpi and no clipboard notices).
#include "../core/backend.h"
#include "../core/backend_draw.h"
#include "../core/enlarge.h"   // [patched] 0.39.14, requested by Forrest Cowcat

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#ifdef __CYGWIN__
#include <sys/cygwin.h>   // [patched] 0.39.23
#endif
// as in qt/backend_qt.cpp (qt3b_m1_03): winuser.h's DrawState macros must not reach backend.h's names
#undef PaintState

#include "../graphics/gfxwin_win32.h"   // [patched] 0.37.35.08, requested by Forrest Cowcat: the graphics options
#ifdef COWKIT_X11_WIN32RHI
#include "../../win32rhi/win32rhi.h"   // [patched] 0.37.18 (tier 3a-R2), requested by Forrest Cowcat
#include "../present/choose_win32rhi.h"   // [patched] 0.39.29
#ifdef COWKIT_X11_WIN32_WINDOWS_QRHI
#include "../qt/qrhi_on_hwnd_qt.h"   // [patched] 0.39.34, requested by Forrest Cowcat: Qt's QRhi presents the Win32 windows
#endif
#include "../core/scenetap.h"          // [patched] 0.37.35.10, requested by Forrest Cowcat: drawn by the GPU
#include "../graphics/gfxfeed.h"
#endif

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#ifndef WM_CLIPBOARDUPDATE
#define WM_CLIPBOARDUPDATE 0x031D
#endif
#ifndef WS_EX_NOACTIVATE
#define WS_EX_NOACTIVATE 0x08000000L
#endif

namespace gfx = cowkit::graphics;   // [patched] 0.37.35.08

namespace cowx11 {
namespace be {

namespace {

// ---- X's values this file needs (X.h); the X headers are not included here
enum { xShiftMask = 1 << 0, xLockMask = 1 << 1, xControlMask = 1 << 2, xMod1Mask = 1 << 3,
       xMod4Mask = 1 << 6, xButton1Mask = 1 << 8, xButton2Mask = 1 << 9, xButton3Mask = 1 << 10 };

const wchar_t kTopClass[] = L"CowkitX11Top";
const wchar_t kPopupClass[] = L"CowkitX11Popup";   // override-redirect windows (menus, tool tips)
const wchar_t kClipClass[] = L"CowkitX11Clipboard";
#ifdef COWKIT_X11_WIN32RHI
const UINT_PTR kRepaintTimer = 0x434b;   // [patched] 0.37.18: a skipped repaint (Win32RHI), shown later
#endif

struct Win {
    HWND hwnd = nullptr;
    unsigned long xid = 0;
    bool bypass = false;
    bool usePosition = false;
    int reqX = 0, reqY = 0;      // [patched] 0.37.21: the X position last asked for (see setTopGeometry)
    int toldX = 0, toldY = 0;    // [patched] 0.39.22, requested by Forrest Cowcat: the one the X side was told last (its inside's corner)
    bool told = false;
    bool ready = false;          // created: before that, Windows' messages are not the X side's business
    bool shownOnce = false;
    bool tracking = false;       // TrackMouseEvent asked (the pointer is in it)
    bool dead = false;           // freeTop came while one of its messages was being handled
    int inMessage = 0;           // messages of this window being handled (nested)
    int wheelAccum = 0;
    int cursorGlyph = -1;
    int minW = 0, minH = 0, maxW = 0, maxH = 0;   // logical client size limits (0: none)
    double scale = 1.0;          // [patched] 0.39.20, requested by Forrest Cowcat: screen pixels per X pixel in this window
    Surface surf = nullptr;
    // [patched] 0.37.35.08: the graphics options over the picture
    std::unique_ptr<gfx::WindowGraphics> graphics;
    struct Float { gfx::View* view; std::unique_ptr<gfx::FloatWindow> window; };
    std::vector<Float> floats;
    bool laid = false;           // the last present had them on it
    bool frame = false;          // one of them changed: present although X drew nothing
    Enlarger enlarger;           // [patched] 0.39.14, requested by Forrest Cowcat: the picture at 125%, 150% ...
#ifdef COWKIT_X11_WIN32RHI
    // [patched] 0.37.18 (tier 3a-R2), requested by Forrest Cowcat: presented through Win32RHI (when it runs)
    win32rhi::Presenter* pres = nullptr;
    std::vector<win32rhi::Rect> dirty;   // surface rectangles changed since its last present
    bool allDirty = true;
    DWORD lastPresent = 0;               // GetTickCount of its last present
    LONG lastW = -1, lastH = -1;         // client size then
    bool noHdr = false;                  // [patched] 0.37.35.08: HDR was tried and did not work here
    bool repaintTimer = false;
    gfx::Feeder feeder;                  // [patched] 0.37.35.10
    bool drawnLast = false;
#endif
};

HINSTANCE inst = nullptr;
bool inited = false;
HANDLE wakeEvent = nullptr;
HWND clipHwnd = nullptr;
DWORD startTick = 0;           // GetTickCount (XP has no GetTickCount64; X's time is 32 bits anyway)
double scale = 1.0;            // screen pixels per X pixel, of the window being worked on (ScaleOf); else the main screen's
double mainScale = 1.0;
bool perScreen = false;        // [patched] 0.39.20, requested by Forrest Cowcat: every window has the scale of its screen
bool framesScale = false;      // Windows scales the frames too (not where only a test says perScreen)
Win* lastPointed = nullptr;    // the window the last pointer event came to (a menu is placed from it)
Win* pointerGrabber = nullptr;
std::vector<Win*> tops;        // every live top-level window (for the exit clean-up)
std::string info = "GDI";      // presentInfo()
bool infoDecided = false;
#ifdef COWKIT_X11_WIN32RHI
// [patched] 0.37.18 (tier 3a-R2), requested by Forrest Cowcat: Win32RHI presents the windows (GDI still draws
// them); rhiOn false: GDI shows them itself (StretchDIBits), as before
bool rhiOn = false;
win32rhi::Api rhiApi = win32rhi::Api::None;
bool rhiIsQt = false;         // [patched] 0.39.34: the presenters are Qt's QRhi (qt/qrhi_on_hwnd_qt.h), not Win32RHI's
bool rhiSoftware = false;
int rhiRestarts = 0;           // device-lost restarts so far (a GPU that keeps going away: GDI from then on)
// tests: COWKIT_X11_RHI_TEST_LOSE=<n> -- after n presents the next one counts as a lost device (the restart path);
// COWKIT_X11_RHI_TEST_FAIL=<n> -- as a failed present (the GDI path).  Read once.
long rhiTestLose = -1, rhiTestFail = -1, rhiPresents = 0;
bool rhiTrace = false;         // COWKIT_X11_RHI_TRACE=1: one stderr line per present (tests, debugging)
std::string gdiHow();          // presentInfo's GDI line (below)
void rhiGone(const std::string& why, bool lost);
#endif

// ---- calls Windows added after XP
template <class F> F winApi(const char* dll, const char* name)
{
    HMODULE m = GetModuleHandleA(dll);
    if (!m)
        m = LoadLibraryA(dll);
    return m ? reinterpret_cast<F>(reinterpret_cast<void*>(GetProcAddress(m, name))) : nullptr;
}

UINT systemDpi()
{
    typedef UINT(WINAPI * GetDpiForSystemFn)();
    if (GetDpiForSystemFn f = winApi<GetDpiForSystemFn>("user32.dll", "GetDpiForSystem"))
        return f();
    HDC dc = GetDC(nullptr);
    int dpi = dc ? GetDeviceCaps(dc, LOGPIXELSX) : 96;
    if (dc)
        ReleaseDC(nullptr, dc);
    return dpi > 0 ? (UINT)dpi : 96;
}

typedef UINT(WINAPI * DpiForWindowFn)(HWND);
typedef BOOL(WINAPI * AdjustForDpiFn)(LPRECT, DWORD, BOOL, DWORD, UINT);
typedef HRESULT(WINAPI * DpiForMonitorFn)(HMONITOR, int, UINT*, UINT*);
DpiForWindowFn dpiForWindow()
{
    static const DpiForWindowFn f = winApi<DpiForWindowFn>("user32.dll", "GetDpiForWindow");
    return f;
}
AdjustForDpiFn adjustForDpi()
{
    static const AdjustForDpiFn f = winApi<AdjustForDpiFn>("user32.dll", "AdjustWindowRectExForDpi");
    return f;
}

// [patched] 0.39.14, requested by Forrest Cowcat: "I know about DPI", system-wide (one factor, as this file scales).  Windows 10
// 1607 on, else Vista's; before Vista there is nothing to say.  Refused where the program or its manifest said it
// already, or has a window: then that stays, and systemDpi() is what goes with it.  COWKIT_X11_DPI=off: not said
void makeDpiAware()
{
    const char* e = std::getenv("COWKIT_X11_DPI");
    if (wantedScale > 0.0 || (e && !std::strcmp(e, "off")))   // [patched] 0.39.16
        return;
    typedef BOOL(WINAPI * SetContextFn)(HANDLE);
    if (SetContextFn f = winApi<SetContextFn>("user32.dll", "SetProcessDpiAwarenessContext")) {
        // [patched] 0.39.20, requested by Forrest Cowcat: Windows 10 1703: each screen's.  COWKIT_X11_DPI=system: one for all, as before;
        // =screens (tests): also where Windows does not take it
        const char* s = std::getenv("COWKIT_X11_SCALE");
        const bool test = e && !std::strcmp(e, "screens");
        if (!(s && *s) && !(e && !std::strcmp(e, "system")) && dpiForWindow() && adjustForDpi()) {
            const HANDLE v2 = reinterpret_cast<HANDLE>(static_cast<LONG_PTR>(-4));   // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2
            typedef HANDLE(WINAPI * NowFn)();
            typedef BOOL(WINAPI * SameFn)(HANDLE, HANDLE);
            const NowFn now = winApi<NowFn>("user32.dll", "GetThreadDpiAwarenessContext");
            const SameFn same = winApi<SameFn>("user32.dll", "AreDpiAwarenessContextsEqual");
            framesScale = f(v2) || (now && same && same(now(), v2));   // or said already: Qt (where it draws), a manifest
            perScreen = framesScale || test;
            if (test)
                framesScale = false;   // [patched] 0.39.24, requested by Forrest Cowcat: only told of another scale, the window keeps its real frame
            if (perScreen)
                return;
        }
        if (f(reinterpret_cast<HANDLE>(static_cast<LONG_PTR>(-2))))   // DPI_AWARENESS_CONTEXT_SYSTEM_AWARE
            return;
    }
    typedef BOOL(WINAPI * SetAwareFn)();
    if (SetAwareFn f = winApi<SetAwareFn>("user32.dll", "SetProcessDPIAware"))
        f();
}

// the screen's factor; COWKIT_X11_SCALE=1.5: that one, whatever Windows says (tests)
double screenScale()
{
    const char* e = std::getenv("COWKIT_X11_SCALE");
    const double wanted = e ? std::atof(e) : 0.0;
    return wanted >= 0.5 && wanted <= 8.0 ? wanted : wantedScale > 0.0 ? wantedScale : systemDpi() / 96.0;
}

int toScreen(int v) { return (int)std::lround(v * scale); }
int toX(int v) { return (int)std::floor(v / scale); }               // a position: the X pixel it is in
int sizeToX(int v) { return std::max(1, (int)std::lround(v / scale)); }

// ---- [patched] 0.39.20, requested by Forrest Cowcat: screens with different scales.  toScreen, toX, sizeToX above use `scale`; while a ScaleOf
// lives, that is its window's.  X has one screen: a point of it is, as Qt counts, the monitor's own corner plus the distance from
// there in X pixels.  So nothing overlaps, and a window's inside is one piece.
struct ScaleOf {
    explicit ScaleOf(double s) : before(scale) { scale = s; }
    explicit ScaleOf(const Win* w) : before(scale) { scale = w ? w->scale : mainScale; }
    ~ScaleOf() { scale = before; }
    ScaleOf(const ScaleOf&) = delete;
    ScaleOf& operator=(const ScaleOf&) = delete;
    double before;
};
struct Screen { RECT at; double scale; };
BOOL CALLBACK screenProc(HMONITOR m, HDC, LPRECT, LPARAM lp)
{
    static const DpiForMonitorFn f = winApi<DpiForMonitorFn>("shcore.dll", "GetDpiForMonitor");
    MONITORINFO mi;
    std::memset(&mi, 0, sizeof mi);
    mi.cbSize = sizeof mi;
    UINT dx = 0, dy = 0;
    if (GetMonitorInfoW(m, &mi))
        reinterpret_cast<std::vector<Screen>*>(lp)->push_back(
            { mi.rcMonitor, f && f(m, 0, &dx, &dy) == S_OK && dx >= 48 ? dx / 96.0 : mainScale });
    return TRUE;
}
std::vector<Screen> screens()
{
    std::vector<Screen> all;
    EnumDisplayMonitors(nullptr, nullptr, screenProc, reinterpret_cast<LPARAM>(&all));
    if (all.empty())
        all.push_back({ { 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN) }, mainScale });
    return all;
}
long outside(long v, long from, long to) { return v < from ? from - v : v >= to ? v - to + 1 : 0; }
// the X place of a point on the screen
POINT rootOf(POINT p)
{
    if (!perScreen)
        return POINT{ toX(p.x), toX(p.y) };
    MONITORINFO mi;
    std::memset(&mi, 0, sizeof mi);
    mi.cbSize = sizeof mi;
    const HMONITOR m = MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST);
    std::vector<Screen> one;
    screenProc(m, nullptr, nullptr, reinterpret_cast<LPARAM>(&one));
    if (one.empty())
        return p;
    const ScaleOf s(one[0].scale);
    return POINT{ one[0].at.left + toX(p.x - one[0].at.left), one[0].at.top + toX(p.y - one[0].at.top) };
}
// the point on the screen of an X place, and the scale there
POINT screenOf(int x, int y, double& there)
{
    there = mainScale;
    if (!perScreen)
        return POINT{ toScreen(x), toScreen(y) };
    const Screen* best = nullptr;
    long bestFar = 0;
    const std::vector<Screen> all = screens();
    for (const Screen& s : all) {
        const long w = (long)((s.at.right - s.at.left) / s.scale), h = (long)((s.at.bottom - s.at.top) / s.scale);
        const long away = outside(x, s.at.left, s.at.left + w) + outside(y, s.at.top, s.at.top + h);
        if (!best || away < bestFar) {
            best = &s;
            bestFar = away;
        }
    }
    there = best->scale;
    const ScaleOf s(there);
    return POINT{ best->at.left + toScreen(x - best->at.left), best->at.top + toScreen(y - best->at.top) };
}
POINT originOf(const Win* w)   // its inside's corner, on the screen
{
    POINT p = { 0, 0 };
    ClientToScreen(w->hwnd, &p);
    return p;
}

std::wstring wideOf(const char* utf8, int n = -1)
{
    if (!utf8)
        return std::wstring();
    int len = MultiByteToWideChar(CP_UTF8, 0, utf8, n, nullptr, 0);
    if (len <= 0)
        return std::wstring();
    std::wstring w((size_t)len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8, n, &w[0], len);
    if (n < 0 && !w.empty() && w.back() == L'\0')
        w.pop_back();
    return w;
}

std::string narrowOf(const std::wstring& w, UINT cp)
{
    if (w.empty())
        return std::string();
    int len = WideCharToMultiByte(cp, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    if (len <= 0)
        return std::string();
    std::string s((size_t)len, '\0');
    WideCharToMultiByte(cp, 0, w.data(), (int)w.size(), &s[0], len, nullptr, nullptr);
    return s;
}

DWORD styleOf(const Win* w) { return w->bypass ? WS_POPUP : WS_OVERLAPPEDWINDOW; }
DWORD exStyleOf(const Win* w) { return w->bypass ? (WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE) : 0; }

// the outer window rectangle (screen pixels) for a client area given in X pixels
RECT outerOf(const Win* w, int x, int y, int cw, int ch)
{
    // [patched] 0.39.20, requested by Forrest Cowcat: its size in its own scale; its place wherever the X screen has it
    double there = scale;
    POINT p = screenOf(x, y, there);
    if (perScreen && w->bypass && lastPointed && lastPointed != w) {
        // a menu, a list that drops down: at its place in the window it belongs to, which may lie on two screens
        RECT c;
        GetClientRect(lastPointed->hwnd, &c);
        const ScaleOf s(lastPointed);
        const POINT o = originOf(lastPointed), root = rootOf(o);
        if (outside(x, root.x - 4, root.x + sizeToX(c.right) + 4) == 0 && outside(y, root.y - 4, root.y + sizeToX(c.bottom) + 4) == 0)
            p = POINT{ o.x + toScreen(x - root.x), o.y + toScreen(y - root.y) };
    }
    RECT r = { p.x, p.y, p.x + toScreen(cw), p.y + toScreen(ch) };
    if (framesScale)
        adjustForDpi()(&r, styleOf(w), FALSE, exStyleOf(w), (UINT)std::lround(scale * 96.0));
    else
        AdjustWindowRectEx(&r, styleOf(w), FALSE, exStyleOf(w));
    // [patched] 0.37.21, requested by Forrest Cowcat (16:43, "这个a没有 标题栏"): an X position asked for a framed top-level
    // window is where its frame goes, not its client area -- as X window managers do (ICCCM, win_gravity NorthWest,
    // the default): Xt's shells say PPosition 0,0, and putting the client area there left the title bar above the
    // screen.  Popups (menus, tool tips) have no frame: their client area is at x, y as before.
    if (!w->bypass) {
        const LONG dx = p.x - r.left, dy = p.y - r.top;
        OffsetRect(&r, dx, dy);
    }
    return r;
}

// a menu's scale: that of the window it belongs to, else of the screen it comes on
double popupScale(const Win* w, int x, int y)
{
    if (perScreen && lastPointed == w && w->ready)
        return w->scale;   // the pointer is in it: it is only moved
    double there = mainScale;
    (void)screenOf(x, y, there);
    if (perScreen && lastPointed && lastPointed != w) {
        RECT c;
        GetClientRect(lastPointed->hwnd, &c);
        const ScaleOf s(lastPointed);
        const POINT root = rootOf(originOf(lastPointed));
        if (outside(x, root.x - 4, root.x + sizeToX(c.right) + 4) == 0 && outside(y, root.y - 4, root.y + sizeToX(c.bottom) + 4) == 0)
            return lastPointed->scale;
    }
    return there;
}

Win* winOf(HWND h) { return reinterpret_cast<Win*>(GetWindowLongPtrW(h, GWLP_USERDATA)); }

Event base(const Win* w, Ev t)
{
    Event ev;
    ev.type = t;
    ev.top = w->xid;
    ev.time = timeNow();
    return ev;
}

unsigned int modState()
{
    unsigned int s = 0;
    if (GetKeyState(VK_SHIFT) & 0x8000) s |= xShiftMask;
    if (GetKeyState(VK_CONTROL) & 0x8000) s |= xControlMask;
    if (GetKeyState(VK_MENU) & 0x8000) s |= xMod1Mask;
    if ((GetKeyState(VK_LWIN) | GetKeyState(VK_RWIN)) & 0x8000) s |= xMod4Mask;
    // (differs from the Qt backend, which leaves it out): Caps Lock on is X's Lock, so XLookupString
    // gives capitals the X way
    if (GetKeyState(VK_CAPITAL) & 1) s |= xLockMask;
    return s;
}

unsigned int buttonState()
{
    unsigned int s = 0;
    // the mouse's buttons as the user sees them (swapped buttons: GetKeyState already swaps)
    if (GetKeyState(VK_LBUTTON) & 0x8000) s |= xButton1Mask;
    if (GetKeyState(VK_MBUTTON) & 0x8000) s |= xButton2Mask;
    if (GetKeyState(VK_RBUTTON) & 0x8000) s |= xButton3Mask;
    return s;
}

// a pointer event at a client position (screen pixels of the window's client area)
Event pointer(const Win* w, Ev t, int cx, int cy)
{
    Event ev = base(w, t);
    const ScaleOf s(w);
    lastPointed = const_cast<Win*>(w);
    POINT p = { cx, cy };
    ClientToScreen(w->hwnd, &p);
    ev.x = toX(cx);
    ev.y = toX(cy);
    p = perScreen ? rootOf(originOf(w)) : rootOf(p);   // (as X counts: the window's place and the place in it)
    ev.rootX = perScreen ? p.x + ev.x : p.x;
    ev.rootY = perScreen ? p.y + ev.y : p.y;
    ev.state = modState() | buttonState();
    return ev;
}

void configured(Win* w)
{
    if (!w->ready || IsIconic(w->hwnd))
        return;
    RECT c;
    GetClientRect(w->hwnd, &c);
    POINT p = { 0, 0 };
    ClientToScreen(w->hwnd, &p);
    const ScaleOf s(w);
    p = rootOf(p);
    Event ev = base(w, Ev::Configure);
    ev.x = w->toldX = p.x;
    ev.y = w->toldY = p.y;
    w->told = true;
    ev.w = sizeToX(c.right - c.left);
    ev.h = sizeToX(c.bottom - c.top);
    deliver(ev);
}

// ---- keys: a Win32 key to an X keysym (X11/keysymdef.h values), as qt/backend_qt.cpp's keysymOf
unsigned long keysymOfVk(WPARAM vk, LPARAM lp, bool& capitalLatin1, bool& altGrText)
{
    capitalLatin1 = false;
    altGrText = false;
    const bool extended = (lp & (1 << 24)) != 0;
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) return 0xffb0 + (unsigned long)(vk - VK_NUMPAD0);   // XK_KP_0
    if (vk >= VK_F1 && vk <= VK_F12) return 0xffbe + (unsigned long)(vk - VK_F1);                // XK_F1
    switch (vk) {
    case VK_RETURN: return extended ? 0xff8d : 0xff0d;   // XK_KP_Enter : XK_Return
    case VK_ADD: return 0xffab;
    case VK_SUBTRACT: return 0xffad;
    case VK_MULTIPLY: return 0xffaa;
    case VK_DIVIDE: return 0xffaf;
    case VK_DECIMAL: return 0xffae;
    case VK_BACK: return 0xff08;
    case VK_TAB: return 0xff09;
    case VK_ESCAPE: return 0xff1b;
    case VK_DELETE: return 0xffff;
    case VK_INSERT: return 0xff63;
    case VK_HOME: return 0xff50;
    case VK_END: return 0xff57;
    case VK_PRIOR: return 0xff55;
    case VK_NEXT: return 0xff56;
    case VK_LEFT: return 0xff51;
    case VK_UP: return 0xff52;
    case VK_RIGHT: return 0xff53;
    case VK_DOWN: return 0xff54;
    case VK_SHIFT: case VK_LSHIFT: case VK_RSHIFT: return 0xffe1;
    case VK_CONTROL: case VK_LCONTROL: case VK_RCONTROL: return 0xffe3;
    case VK_MENU: case VK_LMENU: case VK_RMENU: return extended ? 0xffea : 0xffe9;   // AltGr : Alt_L
    case VK_LWIN: case VK_RWIN: return 0xffeb;   // Super_L
    case VK_CAPITAL: return 0xffe5;
    case VK_NUMLOCK: return 0xff7f;
    case VK_SCROLL: return 0xff14;
    case VK_APPS: return 0xff67;
    case VK_SNAPSHOT: return 0xff61;
    case VK_PAUSE: return 0xff13;
    case VK_HELP: return 0xff6a;
    default: break;
    }
    // a key that types: the character it types with Shift (and AltGr) as they are, Control and Alt
    // left out (Ctrl+C is the key c with Control, as on X).  Flag 4: the keyboard's state (dead
    // keys) is not changed.
    BYTE ks[256];
    if (!GetKeyboardState(ks))
        return 0;
    const bool ctrl = (ks[VK_CONTROL] & 0x80) != 0, alt = (ks[VK_MENU] & 0x80) != 0;
    if (!(ctrl && alt)) {
        ks[VK_CONTROL] = ks[VK_LCONTROL] = ks[VK_RCONTROL] = 0;
        ks[VK_MENU] = ks[VK_LMENU] = ks[VK_RMENU] = 0;
    }
    ks[VK_CAPITAL] = 0;   // Caps Lock is X's Lock (modState), not part of the keysym
    wchar_t buf[8];
    int n = ToUnicode((UINT)vk, (UINT)((lp >> 16) & 0xff), ks, buf, 8, 4);
    if (n != 1)
        return 0;   // NOT PORTED YET: dead keys, input methods, other scripts
    altGrText = ctrl && alt;
    unsigned int c = buf[0];
    if (c >= 'A' && c <= 'Z')
        return c - 'A' + 'a';
    if (c >= 0x20 && c <= 0x7e)
        return c;
    if (c >= 0xa0 && c <= 0xff) {
        if (c >= 0xc0 && c <= 0xde && c != 0xd7) {
            capitalLatin1 = true;
            c += 0x20;   // the small letter's keysym: Shift makes it a capital
        }
        return c;
    }
    return 0;
}

void key(Win* w, WPARAM vk, LPARAM lp, bool press)
{
    bool capital = false, altGr = false;
    unsigned long ks = keysymOfVk(vk, lp, capital, altGr);
    if (!ks)
        return;
    POINT gp;
    GetCursorPos(&gp);
    POINT lpnt = gp;
    ScreenToClient(w->hwnd, &lpnt);
    Event ev = base(w, press ? Ev::KeyDown : Ev::KeyUp);
    const ScaleOf s(w);
    ev.x = toX(lpnt.x);
    ev.y = toX(lpnt.y);
    gp = perScreen ? rootOf(originOf(w)) : rootOf(gp);
    ev.rootX = perScreen ? gp.x + ev.x : gp.x;
    ev.rootY = perScreen ? gp.y + ev.y : gp.y;
    ev.state = modState() | buttonState();
    // X's state is from before the event: a modifier key's own bit is not in its press, is in its release
    unsigned int own = ks == 0xffe1 ? xShiftMask : ks == 0xffe3 ? xControlMask : ks == 0xffe9 ? xMod1Mask : ks == 0xffeb ? xMod4Mask : 0;
    if (press) ev.state &= ~own; else ev.state |= own;
    if (altGr)
        ev.state &= ~(unsigned)(xControlMask | xMod1Mask);   // AltGr is Windows' Ctrl+Alt: the character, not a shortcut
    if (capital)
        ev.state |= xShiftMask;   // a capital Latin-1 letter
    ev.keysym = ks;
    if (press && (lp & (1 << 30))) {
        // a repeat: X gives a release and a press, as Qt does on Windows
        Event up = ev;
        up.type = Ev::KeyUp;
        deliver(up);
    }
    deliver(ev);
}

void button(Win* w, int b, bool press, LPARAM lp)
{
    Event ev = pointer(w, press ? Ev::Press : Ev::Release, (short)LOWORD(lp), (short)HIWORD(lp));
    // X's state is from before the event: a press without its own button, a release with it
    unsigned int own = b == 1 ? xButton1Mask : b == 2 ? xButton2Mask : xButton3Mask;
    if (press) ev.state &= ~own; else ev.state |= own;
    ev.button = b;
    if (press && !pointerGrabber)
        SetCapture(w->hwnd);   // X's implicit grab: the release comes here too (Qt does the same)
    deliver(ev);
    if (!press && !pointerGrabber && !(buttonState() & ~own) && GetCapture() == w->hwnd)
        ReleaseCapture();
}

void wheel(Win* w, int delta, LPARAM lp)
{
    // a wheel step is a press and release of button 4 (up) or 5 (down), as on X.  Windows sends it
    // to the window with the focus; X to the window under the pointer.
    POINT sp = { (short)LOWORD(lp), (short)HIWORD(lp) };
    if (!pointerGrabber) {
        HWND under = WindowFromPoint(sp);
        if (Win* u = under ? winOf(under) : nullptr)
            if (u->ready && !u->dead)
                w = u;
    }
    POINT cp = sp;
    ScreenToClient(w->hwnd, &cp);
    w->wheelAccum += delta;
    while (w->wheelAccum >= WHEEL_DELTA || w->wheelAccum <= -WHEEL_DELTA) {
        int b = w->wheelAccum > 0 ? 4 : 5;
        w->wheelAccum += w->wheelAccum > 0 ? -WHEEL_DELTA : WHEEL_DELTA;
        Event ev = pointer(w, Ev::Press, cp.x, cp.y);
        ev.button = b;
        deliver(ev);
        ev.type = Ev::Release;
        deliver(ev);
    }
}

// an X cursor-font glyph (X11/cursorfont.h) as the Windows cursor of the same meaning (as the Qt
// backend's cursorShapeOf).  The IDC_ numbers as wide resource names: the IDC_ macros follow
// UNICODE, which this file does not depend on
LPCWSTR cursorIdOf(int glyph)
{
    switch (glyph) {
    case 150: case 26: case 28: return MAKEINTRESOURCEW(32514) /* IDC_WAIT */;                              // watch, clock, coffee_mug
    case 152: return MAKEINTRESOURCEW(32513) /* IDC_IBEAM */;                                               // xterm
    case 30: case 34: case 36: case 90: case 130: return MAKEINTRESOURCEW(32515) /* IDC_CROSS */;           // cross, crosshair ...
    case 58: case 60: return MAKEINTRESOURCEW(32649) /* IDC_HAND */;                                        // hand1, hand2
    case 52: case 120: return MAKEINTRESOURCEW(32646) /* IDC_SIZEALL */;                                    // fleur, sizing
    case 108: case 70: case 96: case 110: case 112: return MAKEINTRESOURCEW(32644) /* IDC_SIZEWE */;
    case 116: case 138: case 16: case 106: case 114: case 42: return MAKEINTRESOURCEW(32645) /* IDC_SIZENS */;
    case 134: case 14: return MAKEINTRESOURCEW(32642) /* IDC_SIZENWSE */;
    case 136: case 12: return MAKEINTRESOURCEW(32643) /* IDC_SIZENESW */;
    case 92: return MAKEINTRESOURCEW(32651) /* IDC_HELP */;                                                 // question_arrow
    case 24: case 88: return MAKEINTRESOURCEW(32648) /* IDC_NO */;                                          // circle, pirate
    default: return MAKEINTRESOURCEW(32512) /* IDC_ARROW */;
    }
}

// ---- [patched] 0.37.35.08, requested by Forrest Cowcat: the graphics options (graphics/gfxhud.h)

// a view's floating window follows it: gone from the screen while the view is
void placeFloats(Win* w, const std::vector<gfx::Placed>& at)
{
    for (Win::Float& f : w->floats) {
        bool here = false;
        for (const gfx::Placed& p : at)
            here = here || p.view == f.view;
        if (here)
            f.window->refresh();
        else
            f.window->hide();
    }
}

// the surface with what the options lay over it (true), or as it is
bool layGraphics(Win* w, const std::vector<gfx::Placed>& at, const char* api, bool capable, const gfx::Rect* dirty, int n,
                 SurfaceBits& b)
{
    if (!at.empty() && !w->graphics)
        w->graphics.reset(new gfx::WindowGraphics(w->hwnd));
    if (!w->graphics || !b.pixels || !w->graphics->prepare(at, api, capable, b.pixels, b.width, b.height, b.stride, dirty, n))
        return false;
    b.pixels = w->graphics->pixels();
    b.stride = b.width;
    return true;
}

void afterGraphics(Win* w, const std::vector<gfx::Placed>& at, bool laid, bool drawn)
{
    w->laid = laid;
    w->frame = false;
    if (w->graphics)
        w->graphics->presented(at, drawn);
    placeFloats(w, at);
}

void invalidateViews(Win* w)
{
    const ScaleOf s(w);
    std::vector<gfx::Placed> at;
    graphicsViews(w->xid, at);
    for (const gfx::Placed& p : at) {
        RECT r = { (LONG)std::floor(p.at.x * scale), (LONG)std::floor(p.at.y * scale),
                   (LONG)std::ceil((p.at.x + p.at.w) * scale) + 1, (LONG)std::ceil((p.at.y + p.at.h) * scale) + 1 };
        InvalidateRect(w->hwnd, &r, FALSE);
    }
    w->frame = true;
}

void paint(Win* w)
{
    const ScaleOf s(w);
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(w->hwnd, &ps);
    std::vector<gfx::Placed> at;   // [patched] 0.37.35.08
    if (!w->bypass)
        graphicsViews(w->xid, at);
#ifdef COWKIT_X11_WIN32RHI
    // [patched] 0.37.18 (tier 3a-R2): Win32RHI shows the surface; on any failure every window goes back to GDI
    if (rhiOn && w->surf) {
        std::string why;
        if (!w->pres) {
#ifdef COWKIT_X11_WIN32_WINDOWS_QRHI
            w->pres = rhiIsQt ? qrhiWin32CreatePresenter(w->hwnd, why) : win32rhi::createPresenter(w->hwnd, why);
#else
            w->pres = win32rhi::createPresenter(w->hwnd, why);
#endif
            w->allDirty = true;
        }
        // nothing new since the last present (no X change, same size): a repaint Windows asked for. With the
        // flip model the screen keeps the last frame, so it is shown again at most every 100 ms -- under
        // Wine on X, presents into overlapping windows asked for each other's repaint without end (3a-R2:
        // ~150 presents a second, the program starved); a later timer shows it if it was skipped
        RECT cr;
        GetClientRect(w->hwnd, &cr);
        if (w->pres && !w->frame && !w->allDirty && w->dirty.empty() && cr.right == w->lastW && cr.bottom == w->lastH &&
            GetTickCount() - w->lastPresent < 100) {
            if (!w->repaintTimer) {
                w->repaintTimer = true;
                SetTimer(w->hwnd, kRepaintTimer, 100, nullptr);
            }
            EndPaint(w->hwnd, &ps);
            return;
        }
        win32rhi::Result r = win32rhi::Result::Failed;
        if (w->pres) {
            SurfaceBits b = surfaceBits(w->surf);
            // [patched] 0.37.35.08: the graphics options over it, HDR when they say so
            static_assert(sizeof(gfx::Rect) == sizeof(win32rhi::Rect), "x, y, w, h");
            const win32rhi::Rect* dirty = w->dirty.data();
            int nDirty = w->allDirty ? -1 : (int)w->dirty.size();
            bool laid = false;
            const win32rhi::Drawn* drawing = nullptr;   // [patched] 0.37.35.10: the views' shapes, for the card to draw
            gfx::GpuFrame frame;
            // [patched] 0.39.14, requested by Forrest Cowcat: at 125%, 150% ... the CPU's picture, enlarged (the card's shapes are in X
            // pixels, and would be enlarged unevenly)
            const bool smooth = wantsEnlarger(scale);
            gfx::setGpuCapable(w->pres->canDraw() && !smooth);
            if (gfx::options().gpu && w->pres->canDraw() && !smooth && !at.empty()) {
                std::vector<const gfx::Scene*> scenes;
                for (const gfx::Placed& p : at)
                    scenes.push_back(scene::of(w->surf, p.view, Rect{ p.at.x, p.at.y, p.at.w, p.at.h }));
                if (!w->graphics)
                    w->graphics.reset(new gfx::WindowGraphics(w->hwnd));
                const bool can = !w->noHdr && (rhiApi == win32rhi::Api::D3D11 || rhiApi == win32rhi::Api::D3D12);
                if (w->graphics->prepareDrawn(at, scenes, win32rhi::displayName(rhiApi), can, false, b.pixels, b.width, b.height, b.stride,
                                              reinterpret_cast<const gfx::Rect*>(dirty), w->drawnLast ? nDirty : -1, frame) &&
                    (drawing = w->feeder.feed(frame)) != nullptr) {
                    win32rhi::Hdr h;
                    h.on = w->graphics->hdr().on;
                    h.sdrWhite = w->graphics->hdr().sdrWhite;
                    h.peak = w->graphics->hdr().peak;
                    if (!w->pres->setHdr(h) && h.on) {
                        w->noHdr = true;
                        drawing = nullptr;
                    } else {
                        b.pixels = w->graphics->pixels();
                        b.stride = b.width;
                        dirty = reinterpret_cast<const win32rhi::Rect*>(w->graphics->changed().data());
                        nDirty = w->graphics->all() ? -1 : (int)w->graphics->changed().size();
                        laid = true;
                    }
                }
            }
            w->drawnLast = drawing != nullptr;
            if (!drawing && (!at.empty() || w->graphics)) {
                const bool can = !w->noHdr && (rhiApi == win32rhi::Api::D3D11 || rhiApi == win32rhi::Api::D3D12);
                laid = layGraphics(w, at, win32rhi::displayName(rhiApi), can, reinterpret_cast<const gfx::Rect*>(dirty), nDirty, b);
                win32rhi::Hdr h;
                h.on = laid && w->graphics->hdr().on;
                h.sdrWhite = w->graphics ? w->graphics->hdr().sdrWhite : 1.0f;
                h.peak = w->graphics ? w->graphics->hdr().peak : 1.0f;
                if (!w->pres->setHdr(h) && h.on) {
                    w->noHdr = true;   // not here after all: once more without
                    w->graphics->failed();
                    b = surfaceBits(w->surf);
                    laid = layGraphics(w, at, win32rhi::displayName(rhiApi), false, nullptr, -1, b);
                }
                if (laid) {
                    dirty = reinterpret_cast<const win32rhi::Rect*>(w->graphics->changed().data());
                    nDirty = w->graphics->all() ? -1 : (int)w->graphics->changed().size();
                } else if (w->laid) {
                    nDirty = -1;       // the device still has the picture with them
                }
            }
            const int shownW = toScreen(b.width), shownH = toScreen(b.height);
            if (smooth) {   // [patched] 0.39.14, requested by Forrest Cowcat: made at the screen's size, shown 1:1
                static_assert(sizeof(be::Rect) == sizeof(win32rhi::Rect), "x, y, w, h");
                const uint32_t* big = w->enlarger.make(b.pixels, b.width, b.height, b.stride, shownW, shownH,
                                                       reinterpret_cast<const be::Rect*>(dirty), nDirty);
                if (big) {
                    b.pixels = big;
                    b.width = b.stride = shownW;
                    b.height = shownH;
                    dirty = reinterpret_cast<const win32rhi::Rect*>(w->enlarger.changed().data());
                    nDirty = w->enlarger.all() ? -1 : (int)w->enlarger.changed().size();
                }
            }
            win32rhi::Image img;
            img.pixels = b.pixels;
            img.width = b.width;
            img.height = b.height;
            img.stride = b.stride;
            const COLORREF bg = GetSysColor(COLOR_WINDOW);
            const uint32_t fill = ((uint32_t)GetRValue(bg) << 16) | ((uint32_t)GetGValue(bg) << 8) | GetBValue(bg);
            r = drawing ? w->pres->presentDrawn(img, shownW, shownH, dirty, nDirty, fill, *drawing)
                        : w->pres->present(img, shownW, shownH, dirty, nDirty, fill);
            if (drawing && r == win32rhi::Result::Ok)
                w->feeder.shown();
            ++rhiPresents;
            if (rhiTrace)
                fprintf(stderr, "cowkit_x11 rhi: present %ld xid 0x%lx %s %dx%d dirty %d -> %d\n", rhiPresents, w->xid,
                        w->bypass ? "popup" : "top", b.width, b.height, nDirty, (int)r);
            if (r == win32rhi::Result::Ok && rhiTestLose >= 0 && rhiPresents > rhiTestLose) {
                rhiTestLose = -1;
                r = win32rhi::Result::DeviceLost;   // tests only
            } else if (r == win32rhi::Result::Ok && rhiTestFail >= 0 && rhiPresents > rhiTestFail) {
                rhiTestFail = -1;
                r = win32rhi::Result::Failed;       // tests only
            }
            if (r == win32rhi::Result::Ok) {
                const bool drawn = w->allDirty || !w->dirty.empty();   // [patched] 0.37.35.09
                w->dirty.clear();
                w->allDirty = false;
                w->lastPresent = GetTickCount();
                w->lastW = cr.right;
                w->lastH = cr.bottom;
                EndPaint(w->hwnd, &ps);
                afterGraphics(w, at, laid, drawn);   // [patched] 0.37.35.08
                return;
            }
            why = r == win32rhi::Result::DeviceLost ? "the device was lost" : "a present failed";
        }
        EndPaint(w->hwnd, &ps);
        rhiGone(why, r == win32rhi::Result::DeviceLost);   // GDI (or a new device) paints it again
        return;
    }
#endif
    if (!w->bypass)
        gfx::setGpuCapable(false);   // [patched] 0.37.35.10
    if (dc && w->surf) {
        SurfaceBits b = surfaceBits(w->surf);
        const bool laid = layGraphics(w, at, "GDI", false, nullptr, -1, b);   // [patched] 0.37.35.08
        RECT c;
        GetClientRect(w->hwnd, &c);
        int dw = toScreen(b.width), dh = toScreen(b.height);
        if (wantsEnlarger(scale) && b.pixels) {   // [patched] 0.39.14, requested by Forrest Cowcat: the part Windows asks for
            const be::Rect part = { toX(ps.rcPaint.left) - 1, toX(ps.rcPaint.top) - 1,
                                    toX(ps.rcPaint.right) - toX(ps.rcPaint.left) + 3, toX(ps.rcPaint.bottom) - toX(ps.rcPaint.top) + 3 };
            if (const uint32_t* big = w->enlarger.make(b.pixels, b.width, b.height, b.stride, dw, dh, &part, laid ? -1 : 1)) {
                b.pixels = big;
                b.width = b.stride = dw;
                b.height = dh;
            }
        }
        if (b.pixels && b.width > 0 && b.height > 0) {
            BITMAPINFO bi;
            std::memset(&bi, 0, sizeof bi);
            bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            bi.bmiHeader.biWidth = b.stride;
            bi.bmiHeader.biHeight = -b.height;   // rows top to bottom
            bi.bmiHeader.biPlanes = 1;
            bi.bmiHeader.biBitCount = 32;
            bi.bmiHeader.biCompression = BI_RGB;
            SetStretchBltMode(dc, COLORONCOLOR);   // nearest neighbour: X pixels stay sharp
            // the whole surface; Windows draws only into the part that needs painting (BeginPaint's clip)
            StretchDIBits(dc, 0, 0, dw, dh, 0, 0, b.width, b.height, b.pixels, &bi, DIB_RGB_COLORS, SRCCOPY);
        }
        // the client area beyond the surface (a resize the X side has not caught up with yet)
        HBRUSH bg = GetSysColorBrush(COLOR_WINDOW);
        if (c.right > dw) { RECT r = { dw, 0, c.right, c.bottom }; FillRect(dc, &r, bg); }
        if (c.bottom > dh) { RECT r = { 0, dh, std::min<LONG>(dw, c.right), c.bottom }; FillRect(dc, &r, bg); }
        afterGraphics(w, at, laid, !w->frame);
    }
    EndPaint(w->hwnd, &ps);
}

void destroyWin(Win* w)
{
    if (pointerGrabber == w) {
        pointerGrabber = nullptr;
        if (GetCapture() == w->hwnd)
            ReleaseCapture();
    }
    if (lastPointed == w)
        lastPointed = nullptr;
    tops.erase(std::remove(tops.begin(), tops.end(), w), tops.end());
    w->floats.clear();   // [patched] 0.37.35.08
    w->graphics.reset();
#ifdef COWKIT_X11_WIN32RHI
    delete w->pres;   // its swap chain before its window
    w->pres = nullptr;
#endif
    if (w->hwnd) {
        for (Win* o : tops)   // [patched] 0.39.18, requested by Forrest Cowcat: Windows destroys owned windows with their owner; X does not
            if (o->hwnd && GetWindow(o->hwnd, GW_OWNER) == w->hwnd)
                SetWindowLongPtrW(o->hwnd, GWLP_HWNDPARENT, 0);
        SetWindowLongPtrW(w->hwnd, GWLP_USERDATA, 0);   // its last messages are no longer ours
        DestroyWindow(w->hwnd);
    }
    if (w->surf)
        freeSurface(w->surf);
    delete w;
}

LRESULT handle(Win* w, HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == gfx::tickMessage()) {   // [patched] 0.37.35.08: the screen's next refresh, or a view changed
        gfx::tickTaken(h);
        if (IsWindowVisible(h) && !IsIconic(h))
            invalidateViews(w);
        else {
            w->graphics.reset();       // no ticks until it is shown again
            for (Win::Float& f : w->floats)
                f.window->hide();
        }
        return 0;
    }
    switch (msg) {
    case WM_PAINT:
        paint(w);
        return 0;
#ifdef COWKIT_X11_WIN32RHI
    case WM_TIMER:
        if (wp == kRepaintTimer) {   // [patched] 0.37.18: the repaint paint() put off
            KillTimer(h, kRepaintTimer);
            w->repaintTimer = false;
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        break;
#endif
    case WM_ERASEBKGND:
        return 1;   // paint() covers everything
    case WM_MOVE:
    case WM_SIZE:
        configured(w);
        return 0;
    case WM_CLOSE:
        deliver(base(w, Ev::Close));   // the X side decides (WM_DELETE_WINDOW)
        return 0;
    case WM_SETFOCUS:
        deliver(base(w, Ev::FocusGot));
        return 0;
    case WM_KILLFOCUS:
        deliver(base(w, Ev::FocusLost));
        return 0;
    case WM_MOUSEACTIVATE:
        if (w->bypass)
            return MA_NOACTIVATE;   // menus and tool tips never take the focus
        break;
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT) {
            SetCursor(LoadCursorW(nullptr, cursorIdOf(w->cursorGlyph)));
            return TRUE;
        }
        break;
    case 0x02e0: {   // WM_DPICHANGED ([patched] 0.39.20, requested by Forrest Cowcat): on a screen with another scale now.  X sees the same size
        if (!perScreen || !w->ready || w->bypass)
            return 0;    // (a menu keeps the scale it came with)
        const double to = std::max(48, (int)HIWORD(wp)) / 96.0;
        if (to == w->scale)
            return 0;
        RECT c;
        GetClientRect(h, &c);
        int cw, ch;
        {
            const ScaleOf before(w);
            cw = sizeToX(c.right);
            ch = sizeToX(c.bottom);
        }
        w->scale = to;
#ifdef COWKIT_X11_WIN32RHI
        w->allDirty = true;
        w->dirty.clear();
#endif
        const ScaleOf now(w);
        const RECT r = outerOf(w, 0, 0, cw, ch);
        const RECT* at = reinterpret_cast<const RECT*>(lp);
        if (IsZoomed(h))
            SetWindowPos(h, nullptr, at->left, at->top, at->right - at->left, at->bottom - at->top, SWP_NOZORDER | SWP_NOACTIVATE);
        else
            SetWindowPos(h, nullptr, at->left, at->top, r.right - r.left, r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE);
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    case WM_GETMINMAXINFO: {
        const ScaleOf s(w);
        MINMAXINFO* mm = reinterpret_cast<MINMAXINFO*>(lp);
        if (w->minW > 0 || w->minH > 0) {
            RECT r = outerOf(w, 0, 0, std::max(w->minW, 1), std::max(w->minH, 1));
            if (w->minW > 0) mm->ptMinTrackSize.x = r.right - r.left;
            if (w->minH > 0) mm->ptMinTrackSize.y = r.bottom - r.top;
        }
        if (w->maxW > 0 || w->maxH > 0) {
            RECT r = outerOf(w, 0, 0, std::max(w->maxW, 1), std::max(w->maxH, 1));
            if (w->maxW > 0) mm->ptMaxTrackSize.x = r.right - r.left;
            if (w->maxH > 0) mm->ptMaxTrackSize.y = r.bottom - r.top;
        }
        return 0;
    }
    case WM_MOUSEMOVE: {
        if (!w->tracking) {
            TRACKMOUSEEVENT t = { sizeof t, TME_LEAVE, h, 0 };
            TrackMouseEvent(&t);
            w->tracking = true;
            deliver(pointer(w, Ev::PointerIn, (short)LOWORD(lp), (short)HIWORD(lp)));
        }
        deliver(pointer(w, Ev::Motion, (short)LOWORD(lp), (short)HIWORD(lp)));
        return 0;
    }
    case WM_MOUSELEAVE: {
        w->tracking = false;
        POINT gp;
        GetCursorPos(&gp);
        ScreenToClient(h, &gp);
        deliver(pointer(w, Ev::PointerOut, gp.x, gp.y));
        return 0;
    }
    // no CS_DBLCLKS: X has no double-click events; Xt / Motif find double clicks from the press times
    case WM_LBUTTONDOWN: button(w, 1, true, lp); return 0;
    case WM_LBUTTONUP: button(w, 1, false, lp); return 0;
    case WM_MBUTTONDOWN: button(w, 2, true, lp); return 0;
    case WM_MBUTTONUP: button(w, 2, false, lp); return 0;
    case WM_RBUTTONDOWN: button(w, 3, true, lp); return 0;
    case WM_RBUTTONUP: button(w, 3, false, lp); return 0;
    case WM_MOUSEWHEEL:
        wheel(w, GET_WHEEL_DELTA_WPARAM(wp), lp);
        return 0;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (msg == WM_SYSKEYDOWN && wp == VK_F4 && (GetKeyState(VK_MENU) & 0x8000))
            break;   // Alt+F4: Windows makes it WM_CLOSE
        key(w, wp, lp, true);
        return 0;    // (Alt / F10 would otherwise open the window menu)
    case WM_KEYUP:
    case WM_SYSKEYUP:
        key(w, wp, lp, false);
        return 0;
    case WM_SYSCHAR:
        return 0;    // no beep for Alt+letter
    default:
        break;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

LRESULT CALLBACK topProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_NCCREATE) {
        CREATESTRUCTW* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        Win* w = static_cast<Win*>(cs->lpCreateParams);
        w->hwnd = h;
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(w));
    }
    Win* w = winOf(h);
    if (!w)
        return DefWindowProcW(h, msg, wp, lp);
    w->inMessage++;
    LRESULT r = handle(w, h, msg, wp, lp);
    w->inMessage--;
    if (w->dead && w->inMessage == 0)
        destroyWin(w);   // freeTop came from inside this message (e.g. WM_CLOSE): now it can go
    return r;
}

// ---- the system clipboard (3b-M4's contract, the Win32 way): text only, CF_UNICODETEXT.  Windows
// has no selection clipboard (X's PRIMARY).  Like Qt on Windows: "\n" becomes "\r\n" there and back.
bool openClipboard()
{
    for (int i = 0; i < 10; ++i) {   // another program may have it open for a moment
        if (OpenClipboard(clipHwnd))
            return true;
        Sleep(2);
    }
    return false;
}

LRESULT CALLBACK clipProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_CLIPBOARDUPDATE) {
        if (GetClipboardOwner() != clipHwnd) {   // our own setClipboardText is not "another program"
            Event ev;
            ev.type = Ev::ClipboardChanged;
            ev.top = 0;
            ev.x = 0;
            ev.time = timeNow();
            deliver(ev);
        }
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

// ---- the saved choice (CowkitX11SetSettings): where QSettings(organization, application) keeps it
// on Windows -- HKEY_CURRENT_USER\Software\<organization>\<application>, value "rhiBackend" (REG_SZ)
// -- so the Qt backend and this one read and write the same setting; COWKIT_X11_SETTINGS_INI=<file>:
// that ini file's [General] section instead (QSettings' IniFormat writes plain keys there).
std::wstring settingsKey;

// an environment variable ("" when not set); GetEnvironmentVariable, not getenv, which MSVC marks
// deprecated (C4996) -- the warnings rule keeps that warning on
std::string envVar(const char* name)
{
#ifdef __CYGWIN__   // [patched] 0.39.23, requested by Forrest Cowcat (Cygwin): its programs' variables are the C library's; Windows does not have them
    const char* v = std::getenv(name);
    return v ? std::string(v) : std::string();
#else
    char buf[1024];
    DWORD n = GetEnvironmentVariableA(name, buf, sizeof buf);
    return n > 0 && n < sizeof buf ? std::string(buf, n) : std::string();
#endif
}

std::string trimLower(std::string s)
{
    while (!s.empty() && (unsigned char)s.back() <= ' ') s.pop_back();
    size_t i = 0;
    while (i < s.size() && (unsigned char)s[i] <= ' ') ++i;
    s.erase(0, i);
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    return s;
}

}  // namespace

unsigned long timeNow()
{
    return (unsigned long)(GetTickCount() - startTick) + 1;   // never CurrentTime (0)
}

// ---- application, screen

namespace {
void cleanUpAtExit()
{
    // as the Qt backend's (qt3b_m45_05): the windows go before the drawing half's application
    // object, which drawInit() registered earlier (atexit: last registered, first run)
    pointerGrabber = nullptr;
    while (!tops.empty())
        destroyWin(tops.back());
}
}

void init()
{
    if (inited)
        return;
#ifdef __CYGWIN__
    cygwin_internal(CW_SYNC_WINENV);   // [patched] 0.39.23: ... until now: Win32RHI asks Windows
#endif
    drawInit();   // Qt's application object (where Qt draws) first: it makes the process per-monitor DPI aware
    makeDpiAware();   // [patched] 0.39.14, requested by Forrest Cowcat: and without Qt, this
    inst = GetModuleHandleW(nullptr);
    startTick = GetTickCount();
    scale = mainScale = screenScale();
    wakeEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);

    WNDCLASSEXW wc;
    std::memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = topProc;
    wc.hInstance = inst;
    wc.hCursor = nullptr;   // WM_SETCURSOR
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));   // 0.37.35.19: the program's icon 1, if it has one
    if (!wc.hIcon)
        wc.hIcon = LoadIconW(nullptr, MAKEINTRESOURCEW(32512));   // IDI_APPLICATION
    wc.lpszClassName = kTopClass;
    RegisterClassExW(&wc);
    wc.style = CS_DROPSHADOW | CS_SAVEBITS;   // menus and tool tips
    wc.hIcon = nullptr;
    wc.lpszClassName = kPopupClass;
    RegisterClassExW(&wc);
    WNDCLASSEXW cc;
    std::memset(&cc, 0, sizeof cc);
    cc.cbSize = sizeof cc;
    cc.lpfnWndProc = clipProc;
    cc.hInstance = inst;
    cc.lpszClassName = kClipClass;
    RegisterClassExW(&cc);
    clipHwnd = CreateWindowExW(0, kClipClass, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, inst, nullptr);
    typedef BOOL(WINAPI * AddListenerFn)(HWND);
    if (AddListenerFn f = winApi<AddListenerFn>("user32.dll", "AddClipboardFormatListener"))
        f(clipHwnd);   // NOT PORTED YET before Vista: no notice when another program changes it
    inited = true;
    std::atexit(cleanUpAtExit);
}

// [patched] qt3b_m3_01's contract: for XOpenDisplay's XKeysymDB search, in the C library's 8-bit encoding
std::string programDir()
{
    wchar_t buf[MAX_PATH * 4];
    DWORD n = GetModuleFileNameW(nullptr, buf, (DWORD)(sizeof buf / sizeof buf[0]));
    std::wstring p(buf, n);
    size_t slash = p.find_last_of(L"\\/");
    if (slash != std::wstring::npos)
        p.erase(slash);
#ifdef __CYGWIN__   // [patched] 0.39.23, requested by Forrest Cowcat (Cygwin): the C library's kind of name
    if (void* posix = cygwin_create_path(CCP_WIN_W_TO_POSIX | CCP_ABSOLUTE, p.c_str())) {
        const std::string s = static_cast<const char*>(posix);
        free(posix);
        return s;
    }
#endif
    return narrowOf(p, CP_ACP);
}

void shutdown()
{
    cleanUpAtExit();
#ifdef COWKIT_X11_WIN32RHI
    for (Win* w : tops) {   // [patched] 0.37.18: the presenters before the device
        delete w->pres;
        w->pres = nullptr;
    }
    win32rhi::stop();
    rhiOn = false;
#endif
    if (clipHwnd) {
        DestroyWindow(clipHwnd);
        clipHwnd = nullptr;
    }
    drawShutdown();
}

void screenSize(int& w, int& h, int& mmw, int& mmh)
{
    int pw = GetSystemMetrics(SM_CXVIRTUALSCREEN), ph = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    w = sizeToX(pw);
    h = sizeToX(ph);
    if (perScreen) {   // [patched] 0.39.20, requested by Forrest Cowcat: from the corner of all screens to the last X pixel of any
        const int left = GetSystemMetrics(SM_XVIRTUALSCREEN), top = GetSystemMetrics(SM_YVIRTUALSCREEN);
        w = h = 1;
        for (const Screen& s : screens()) {
            w = std::max(w, (int)(s.at.left - left + std::lround((s.at.right - s.at.left) / s.scale)));
            h = std::max(h, (int)(s.at.top - top + std::lround((s.at.bottom - s.at.top) / s.scale)));
        }
    }
    HDC dc = GetDC(nullptr);
    if (!dc)
        return;
    int hmm = GetDeviceCaps(dc, HORZSIZE), vmm = GetDeviceCaps(dc, VERTSIZE);   // the primary screen
    int hres = GetDeviceCaps(dc, HORZRES), vres = GetDeviceCaps(dc, VERTRES);
    ReleaseDC(nullptr, dc);
    if (hmm > 0 && vmm > 0 && hres > 0 && vres > 0) {
        mmw = (int)((long long)hmm * pw / hres);
        mmh = (int)((long long)vmm * ph / vres);
    }
}

void pump(bool waitForOne)
{
    if (waitForOne)
        MsgWaitForMultipleObjectsEx(1, &wakeEvent, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
    MSG m;
    // every message there now (Qt's own hidden windows' too: the drawing half's application object
    // has some), but not those that come in while handling them, so a busy queue cannot hold the X side up
    for (int i = 0; i < 4096 && PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE); ++i) {
        if (m.message == WM_QUIT) {
            PostQuitMessage((int)m.wParam);   // not ours to take: leave it for whoever asked
            break;
        }
        DispatchMessageW(&m);   // no TranslateMessage: keys are read from WM_KEYDOWN (keysymOfVk)
    }
    drawIdle();
}

void wait(int timeoutMs)
{
    if (timeoutMs == 0) {
        pump(false);
        return;
    }
    MsgWaitForMultipleObjectsEx(1, &wakeEvent, timeoutMs < 0 ? INFINITE : (DWORD)timeoutMs, QS_ALLINPUT,
                                MWMO_INPUTAVAILABLE);
    pump(false);
}

// [patched] 0.39.16, requested by Forrest Cowcat
int topState(Top t, int want)
{
    const HWND h = static_cast<Win*>(t)->hwnd;
    if (!h)
        return 0;
    if (want >= 0)
        ShowWindow(h, want == 1 ? SW_MINIMIZE : want == 2 ? SW_MAXIMIZE : SW_RESTORE);
    return IsIconic(h) ? 1 : (GetWindowLongPtrW(h, GWL_STYLE) & WS_MAXIMIZE) ? 2 : 0;
}

void wake()
{
    if (wakeEvent)
        SetEvent(wakeEvent);
}

void bell(int percent)
{
    (void)percent;
    MessageBeep(MB_OK);
}

// ---- top-level windows

Top newTop(unsigned long xid, int x, int y, int w, int h, bool bypassWm, bool usePosition)
{
    if (!infoDecided) {
        infoDecided = true;
        (void)presentInfo();
        fprintf(stderr, "cowkit_x11: windows presented by %s\n", info.c_str());
    }
    Win* t = new Win;
    t->xid = xid;
    t->bypass = bypassWm;
    t->usePosition = usePosition || bypassWm;
    t->reqX = x;
    t->reqY = y;
    t->surf = newSurface(w, h, 24);
#ifdef COWKIT_X11_WIN32RHI
    scene::plain(t->surf);   // [patched] 0.37.35.10: its views have scenes, not the window
#endif
    double there = mainScale;
    if (bypassWm)
        there = popupScale(t, x, y);
    else if (usePosition)
        (void)screenOf(x, y, there);
    t->scale = there;
    const ScaleOf s(t);
    RECT r = outerOf(t, x, y, w, h);
    int ox = t->usePosition ? (int)r.left : CW_USEDEFAULT, oy = t->usePosition ? (int)r.top : CW_USEDEFAULT;
    CreateWindowExW(exStyleOf(t), bypassWm ? kPopupClass : kTopClass, L"", styleOf(t), ox, oy,
                    r.right - r.left, r.bottom - r.top, nullptr, nullptr, inst, t);
    if (!t->hwnd) {
        fprintf(stderr, "cowkit_x11: CreateWindowEx failed (%lu)\n", (unsigned long)GetLastError());
        freeSurface(t->surf);
        delete t;
        return nullptr;
    }
    tops.push_back(t);
    if (perScreen && !bypassWm) {   // [patched] 0.39.20, requested by Forrest Cowcat: Windows chose the screen (CW_USEDEFAULT), or the place lies on two
        const double here = std::max(48u, dpiForWindow()(t->hwnd)) / 96.0;
        if (here != t->scale) {
            t->scale = here;
            const ScaleOf now(t);
            r = outerOf(t, x, y, w, h);
            SetWindowPos(t->hwnd, nullptr, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        }
    }
    if (!bypassWm)
        cowkit::graphics::titleBar(t->hwnd);   // [patched] 0.37.35.20
    t->ready = true;
    return t;
}

void freeTop(Top tp)
{
    Win* w = static_cast<Win*>(tp);
    if (!w)
        return;
    if (pointerGrabber == w) {
        pointerGrabber = nullptr;
        if (GetCapture() == w->hwnd)
            ReleaseCapture();
    }
    ShowWindow(w->hwnd, SW_HIDE);
    w->ready = false;
    if (w->inMessage > 0)
        w->dead = true;   // destroyed from its own message (WM_DELETE_WINDOW not taken): after it (topProc)
    else
        destroyWin(w);
}

Surface topSurface(Top t) { return static_cast<Win*>(t)->surf; }

void showTop(Top tp, bool show)
{
    Win* w = static_cast<Win*>(tp);
    if (!show) {
        ShowWindow(w->hwnd, SW_HIDE);
        for (Win::Float& f : w->floats)   // [patched] 0.37.35.08
            f.window->hide();
        return;
    }
    ShowWindow(w->hwnd, w->bypass ? SW_SHOWNOACTIVATE : SW_SHOW);
    if (!w->shownOnce) {
        w->shownOnce = true;
        if (!w->usePosition)
            configured(w);   // Windows placed it (CW_USEDEFAULT) when it was made: tell the X side where
    }
}

// [patched] 0.37.35.20, requested by Forrest Cowcat
void titleColors(bool dark, uint32_t caption, uint32_t text)
{
    cowkit::graphics::setTitleColors(dark, caption, text);
    for (Win* t : tops)
        if (!t->bypass)
            cowkit::graphics::titleBar(t->hwnd);
}

// [patched] 0.39.18, requested by Forrest Cowcat: Windows' word for WM_TRANSIENT_FOR is the owner
void setTopOwner(Top t, Top owner)
{
    SetWindowLongPtrW(static_cast<Win*>(t)->hwnd, GWLP_HWNDPARENT, (LONG_PTR)(owner ? static_cast<Win*>(owner)->hwnd : nullptr));
}

bool placesUnknown() { return false; }
void setTopIcon(Top, int, int, const uint32_t*) {}   // the windows have the program's own icon, from its resources

void setTopTitle(Top t, const char* utf8)
{
    SetWindowTextW(static_cast<Win*>(t)->hwnd, wideOf(utf8).c_str());
}

void setTopGeometry(Top tp, int x, int y, int w, int h)
{
    Win* t = static_cast<Win*>(tp);
    if (perScreen && t->bypass) {   // [patched] 0.39.20, requested by Forrest Cowcat: the same menu, this time from a window on another screen
        const double there = popupScale(t, x, y);
        if (there != t->scale) {
            t->scale = there;
#ifdef COWKIT_X11_WIN32RHI
            t->allDirty = true;
            t->dirty.clear();
#endif
            InvalidateRect(t->hwnd, nullptr, FALSE);
        }
    }
    const ScaleOf s(t);
    RECT r = outerOf(t, x, y, w, h);
    // [patched] 0.37.21, requested by Forrest Cowcat (Windows 2026-12-18 16:43: 3a's Consed main window had no title bar --
    // reproduced with his MSVC consed.exe under Wine: the client area at the screen's 0,0, the frame above the top edge).
    // A window Windows placed (no USPosition / PPosition) keeps its place when the X side only resizes it: Xt's shells
    // resize with the X position they had (0, 0), which put the client area at the screen's corner.  It is moved only
    // when the X side asks for another position (as a window manager honours a client's move).
    // [patched] 0.39.22, requested by Forrest Cowcat: the same for the place the X side was told: a program that only makes its window
    // larger leaves the rest as it is.  (A place asked for is the frame's corner, the one told is the inside's: each new size
    // moved the window right and down by the frame's border and title.)
    const bool asIs = t->told && x == t->toldX && y == t->toldY;
    const bool move = !asIs && (t->usePosition || x != t->reqX || y != t->reqY);
    if (!asIs) {
        t->reqX = x;
        t->reqY = y;
    }
    SetWindowPos(t->hwnd, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top,
                 SWP_NOZORDER | SWP_NOACTIVATE | (move ? 0u : static_cast<UINT>(SWP_NOMOVE)));
}

void topPosition(Top t, int& x, int& y)
{
    POINT p = { 0, 0 };
    ClientToScreen(static_cast<Win*>(t)->hwnd, &p);
    p = rootOf(p);
    x = p.x;
    y = p.y;
}

void updateTop(Top tp, const Rect& r)
{
    Win* t = static_cast<Win*>(tp);
    const ScaleOf own(t);
    // screen pixels touched by the X pixels r: from the first one's start to past the last one's end
    // ([patched] 0.39.22, requested by Forrest Cowcat: with FXAA, those whose edges change, too)
    const int more = gfx::fxaaOn() ? gfx::kFxaaReach : 0;
    RECT s = { (LONG)std::floor((r.x - more) * scale), (LONG)std::floor((r.y - more) * scale),
               (LONG)std::ceil((r.x + r.w + more) * scale) + 1, (LONG)std::ceil((r.y + r.h + more) * scale) + 1 };
#ifdef COWKIT_X11_WIN32RHI
    if (rhiOn && !t->allDirty) {   // [patched] 0.37.18: only these parts are uploaded at the next present
        if (t->dirty.size() >= 64) {
            t->allDirty = true;    // many small changes: one upload of everything costs less
            t->dirty.clear();
        } else {
            t->dirty.push_back({ r.x, r.y, r.w, r.h });
        }
    }
#endif
    InvalidateRect(t->hwnd, &s, FALSE);   // WM_PAINT shows it at the next pump
}

#ifdef COWKIT_X11_WIN32RHI
namespace {   // (declared with the other state above)
std::string gdiHow()
{
    char sc[64] = "";
    if (scale != 1.0)
        std::snprintf(sc, sizeof sc, ", %.0f%% scale", scale * 100.0);
    return std::string("GDI (Win32 windows, StretchDIBits") + sc + "; drawing: " + drawInfo() + ")";
}

// [patched] 0.37.18 (tier 3a-R2), requested by Forrest Cowcat: Win32RHI stopped working (lost: the device went
// away; else a present failed).  A lost device is started again (at most 3 times in a run); otherwise, or
// if that fails, every window is shown by GDI from now on -- the picture is in the surfaces, nothing is lost.
void rhiGone(const std::string& why, bool lost)
{
    for (Win* w : tops) {
        delete w->pres;
        w->pres = nullptr;
        w->dirty.clear();
        w->allDirty = true;
        w->laid = false;   // [patched] 0.37.35.08
        if (w->graphics)
            w->graphics->failed();
    }
    if (rhiIsQt) {   // [patched] 0.39.34: QRhi makes a lost device again by itself (qt/rhipresent_qt.cpp); what comes here has stopped
        rhiIsQt = false;
        rhiOn = false;
        info = gdiHow() + " (QRhi stopped: " + why + (lost ? "; the device was lost" : "") + ")";
        fprintf(stderr, "cowkit_x11: windows presented by %s\n", info.c_str());
        for (Win* w : tops)
            InvalidateRect(w->hwnd, nullptr, FALSE);
        return;
    }
    win32rhi::stop();
    std::string again;
    if (lost && rhiRestarts < 3) {
        ++rhiRestarts;
        if (win32rhi::start(rhiApi, rhiSoftware, again)) {
            info = std::string(win32rhi::info()) + " (started again after: " + why + "; Win32 windows; drawing: " + drawInfo() + ")";
            fprintf(stderr, "cowkit_x11: windows presented by %s\n", info.c_str());
            for (Win* w : tops)
                InvalidateRect(w->hwnd, nullptr, FALSE);
            return;
        }
    }
    rhiOn = false;
    info = gdiHow() + " (" + win32rhi::displayName(rhiApi) + " stopped: " + why + (again.empty() ? "" : "; again: " + again) + ")";
    fprintf(stderr, "cowkit_x11: windows presented by %s\n", info.c_str());
    for (Win* w : tops)
        InvalidateRect(w->hwnd, nullptr, FALSE);
}
}  // namespace
#endif

void beforeWidgets() {}   // [patched] 0.37.42.00: Qt only
const char* presentInfo()
{
    // the presenting path is chosen in the program as on the Qt backend (0.37.10's rules): the environment
    // variable COWKIT_X11_RHI (forced), else the saved choice, else automatic -- [patched] 0.37.18 (tier 3a-R2),
    // requested by Forrest Cowcat: with Win32RHI built, automatic is Direct3D 11, and GDI shows the windows when
    // it cannot start (the line says why)
    static bool decided = false;
    if (!decided) {
        decided = true;
        char sc[64] = "";
        if (scale != 1.0)
            std::snprintf(sc, sizeof sc, ", %.0f%% scale", scale * 100.0);
        std::string how = std::string("GDI (Win32 windows, StretchDIBits") + sc + "; drawing: " + drawInfo() + ")";
        std::string e = trimLower(envVar("COWKIT_X11_RHI"));
#ifdef COWKIT_X11_WIN32RHI
        // [patched] 0.39.29, requested by Forrest Cowcat: which API, and starting it, is present/choose_win32rhi.cpp's now
        // (Qt windows use the same rules: qt/win32present_qt.cpp); the lines said here are as before
        rhiSoftware = envVar("COWKIT_X11_RHI_SOFTWARE") == "1";
        const std::string tl = envVar("COWKIT_X11_RHI_TEST_LOSE"), tf = envVar("COWKIT_X11_RHI_TEST_FAIL");
        rhiTrace = envVar("COWKIT_X11_RHI_TRACE") == "1";
        std::string qrhiNot;
#ifdef COWKIT_X11_WIN32_WINDOWS_QRHI
        // [patched] 0.39.34, requested by Forrest Cowcat ("任何一步 混接都可以"): COWKIT_X11_PRESENT=qt -- Qt's QRhi presents these
        // Win32 windows (qt/qrhi_on_hwnd_qt.h); which API is the QRhi's own choice (COWKIT_X11_RHI=<api>|off, as with Qt
        // windows).  When it cannot: Win32RHI or GDI by the rules below, and the line says why.
        if (trimLower(envVar("COWKIT_X11_PRESENT")) == "qt") {
            std::string qwhy;
            if (qrhiWin32Start(qwhy)) {   // (the tests' COWKIT_X11_RHI_TEST_LOSE / _FAIL are read by the QRhi's own file here)
                rhiOn = true;
                rhiIsQt = true;
                rhiApi = qrhiWin32Api();
                info = std::string(qrhiWin32Info()) + " (COWKIT_X11_PRESENT=qt; Win32 windows" + sc + "; drawing: " + drawInfo() + ")";
                return info.c_str();
            }
            qrhiNot = "; COWKIT_X11_PRESENT=qt: QRhi not possible: " + qwhy;
        }
#endif
        const Win32RhiChoice c = chooseWin32Rhi(e, savedPresenter(), rhiSoftware, trimLower(envVar("COWKIT_X11_RHI_TEST_REFUSE")));
        if (c.envOff) {
            info = how + " (COWKIT_X11_RHI=off)";
        } else if (c.envUnknown) {
            info = how + " (COWKIT_X11_RHI=" + e + ": not in this build)";
        } else if (c.savedOff) {
            info = "GDI (off: chosen in the menu; Win32 windows, StretchDIBits" + std::string(sc) + "; drawing: " + drawInfo() + ")";
        } else {
            if (!tl.empty())
                rhiTestLose = std::atol(tl.c_str());
            if (!tf.empty())
                rhiTestFail = std::atol(tf.c_str());
            if (c.on) {
                rhiOn = true;
                rhiApi = c.api;
                info = std::string(win32rhi::info()) + " (" + c.note + c.notPossible + (c.forced ? "COWKIT_X11_RHI=" + e + "; " : "") +
                       "Win32 windows" + sc + "; drawing: " + drawInfo() + ")";
            } else {
                std::string notPossible = c.notPossible;
                notPossible.resize(notPossible.size() - 2);
                info = how + " (" + c.note + notPossible + ")";
            }
        }
        if (!qrhiNot.empty())
            info += qrhiNot;
#else
        if (!e.empty() && e != "auto")
            info = how + " (COWKIT_X11_RHI=" + e + ": this build has no GPU path)";
        else if (savedPresenter() == "off")
            info = "GDI (off: chosen in the menu; Win32 windows, StretchDIBits" + std::string(sc) + "; drawing: " + drawInfo() + ")";
        else
            info = how;
#endif
    }
    return info.c_str();
}

void setSettings(const char* organization, const char* application)
{
    settingsKey = L"Software\\" + wideOf(organization ? organization : "") + L"\\" + wideOf(application ? application : "");
    if (!organization || !*organization)
        settingsKey.clear();
}

// [patched] 0.37.22, requested by Forrest Cowcat (Windows 2026-12-18: x3btest "CowkitX11SetSavedPresenter(\"off\"): read back"
// FAILED): COWKIT_X11_SETTINGS_INI as a full path.  Get/WritePrivateProfileString take a bare file name as one
// in the Windows folder (C:\Windows), where a normal user cannot write; QSettings (the Qt backend) and Wine's
// own Windows folder both took it from the current folder, so only real Windows showed it.
std::string settingsIni()
{
    const std::string ini = envVar("COWKIT_X11_SETTINGS_INI");
    if (ini.empty())
        return ini;
#ifdef __CYGWIN__   // [patched] 0.39.23, requested by Forrest Cowcat (Cygwin): Windows' kind of name, from the program's folder, which Windows is not told
    if (void* w = cygwin_create_path(CCP_POSIX_TO_WIN_A | CCP_ABSOLUTE, ini.c_str())) {
        const std::string s = static_cast<const char*>(w);
        free(w);
        return s;
    }
#endif
    char full[MAX_PATH * 2];
    const DWORD n = GetFullPathNameA(ini.c_str(), static_cast<DWORD>(sizeof full), full, nullptr);
    return n > 0 && n < sizeof full ? std::string(full, n) : ini;
}

static std::string preferred;   // [patched] 0.37.35.08

void preferPresenter(const char* key)
{
    preferred = trimLower(key ? key : "");
    if (preferred == "auto")
        preferred.clear();
}

std::string savedPresenter()
{
    if (!preferred.empty())
        return preferred;
    const std::string ini = settingsIni();
    if (!ini.empty()) {
        char buf[256] = "";
        GetPrivateProfileStringA("General", "rhiBackend", "", buf, sizeof buf, ini.c_str());
        return trimLower(buf);
    }
    if (settingsKey.empty())
        return std::string();
    HKEY hk;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, settingsKey.c_str(), 0, KEY_QUERY_VALUE, &hk) != ERROR_SUCCESS)
        return std::string();
    wchar_t buf[256] = L"";
    DWORD size = sizeof buf - sizeof(wchar_t), type = 0;   // room for an ending the value may lack
    LONG rc = RegQueryValueExW(hk, L"rhiBackend", nullptr, &type, reinterpret_cast<BYTE*>(buf), &size);
    RegCloseKey(hk);
    if (rc != ERROR_SUCCESS || type != REG_SZ)
        return std::string();
    buf[size / sizeof(wchar_t)] = L'\0';
    return trimLower(narrowOf(buf, CP_UTF8));
}

void setSavedPresenter(const char* key)
{
    const char* k = key ? key : "";
    const std::string ini = settingsIni();
    if (!ini.empty()) {
        WritePrivateProfileStringA("General", "rhiBackend", k, ini.c_str());
        fprintf(stderr, "cowkit_x11: graphics API for the next start: %s\n", *k ? k : "automatic");
        return;
    }
    if (settingsKey.empty())
        return;
    HKEY hk;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, settingsKey.c_str(), 0, nullptr, 0, KEY_SET_VALUE, nullptr, &hk, nullptr) != ERROR_SUCCESS)
        return;
    std::wstring v = wideOf(k);
    RegSetValueExW(hk, L"rhiBackend", 0, REG_SZ, reinterpret_cast<const BYTE*>(v.c_str()), (DWORD)((v.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(hk);
    fprintf(stderr, "cowkit_x11: graphics API for the next start: %s\n", *k ? k : "automatic");
}

const char* presenterKeys()
{
#ifdef COWKIT_X11_WIN32RHI
    return "d3d11 d3d12 opengl d3d9 vulkan gles"; // 0.37.31.02, requested by Forrest Cowcat
#else
    return "";        // built without Win32RHI (COWKIT_X11_WIN32RHI=OFF): GDI only
#endif
}

// for tests/xpresenttest: what is really on the screen there (X pixels: each the screen pixel at its centre)
bool grabScreen(int x, int y, int w, int h, uint32_t* out)
{
    if (w <= 0 || h <= 0)
        return false;
    double there = scale;
    const POINT corner = perScreen ? screenOf(x, y, there) : POINT{ 0, 0 };
    const ScaleOf s(there);
    const int px = perScreen ? (int)corner.x : (int)std::floor(x * scale), py = perScreen ? (int)corner.y : (int)std::floor(y * scale);
    const int pw = perScreen ? std::max(1, (int)std::ceil(w * scale)) : std::max(1, (int)std::ceil((x + w) * scale) - px),
              ph = perScreen ? std::max(1, (int)std::ceil(h * scale)) : std::max(1, (int)std::ceil((y + h) * scale) - py);
    HDC screen = GetDC(nullptr);
    if (!screen)
        return false;
    HDC mem = CreateCompatibleDC(screen);
    BITMAPINFO bi;
    std::memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = pw;
    bi.bmiHeader.biHeight = -ph;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP bm = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    bool ok = false;
    if (mem && bm && bits) {
        HGDIOBJ old = SelectObject(mem, bm);
        ok = BitBlt(mem, 0, 0, pw, ph, screen, px, py, SRCCOPY | CAPTUREBLT) != FALSE;
        GdiFlush();
        if (ok) {
            const uint32_t* p = static_cast<const uint32_t*>(bits);
            for (int j = 0; j < h; ++j) {
                const int yy = std::min(ph - 1, std::max(0, perScreen ? (int)std::floor((j + 0.5) * scale) : (int)std::floor((y + j + 0.5) * scale) - py));
                for (int i = 0; i < w; ++i) {
                    const int xx = std::min(pw - 1, std::max(0, perScreen ? (int)std::floor((i + 0.5) * scale) : (int)std::floor((x + i + 0.5) * scale) - px));
                    out[(size_t)j * (size_t)w + (size_t)i] = p[(size_t)yy * (size_t)pw + (size_t)xx] & 0xffffffu;
                }
            }
        }
        SelectObject(mem, old);
    }
    if (bm) DeleteObject(bm);
    if (mem) DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    return ok;
}

// [patched] 0.37.35.08, requested by Forrest Cowcat: the graphics options
void graphicsFrame(Top tp)
{
    PostMessageW(static_cast<Win*>(tp)->hwnd, gfx::tickMessage(), 0, 0);
}

void graphicsFloat(Top tp, gfx::View* v, bool on, int x, int y)
{
    Win* w = static_cast<Win*>(tp);
    w->floats.erase(std::remove_if(w->floats.begin(), w->floats.end(), [v](const Win::Float& f) { return f.view == v; }),
                    w->floats.end());
    if (!on)
        return;
    double there = scale;
    const POINT p = screenOf(x, y, there);
    w->floats.push_back({ v, std::unique_ptr<gfx::FloatWindow>(new gfx::FloatWindow(*v, w->hwnd, p.x, p.y)) });
    w->floats.back().window->onMenu = [v](int sx, int sy) {
        const POINT root = rootOf(POINT{ sx, sy });
        graphicsMenu(v, root.x, root.y);
    };
}

void raiseTop(Top t)
{
    SetWindowPos(static_cast<Win*>(t)->hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

void setTopMinMax(Top tp, int minW, int minH, int maxW, int maxH)
{
    Win* t = static_cast<Win*>(tp);
    t->minW = minW > 0 ? minW : 0;
    t->minH = minH > 0 ? minH : 0;
    t->maxW = maxW > 0 ? maxW : 0;
    t->maxH = maxH > 0 ? maxH : 0;
}

void setTopCursor(Top tp, int glyph)
{
    Win* t = static_cast<Win*>(tp);
    t->cursorGlyph = glyph;
    POINT p;
    if (GetCursorPos(&p) && WindowFromPoint(p) == t->hwnd)
        SetCursor(LoadCursorW(nullptr, cursorIdOf(glyph)));   // now, not at the next move
}

// XGrabPointer as Win32's mouse capture (as the Qt backend's setMouseGrabEnabled on Windows): the
// mouse's messages come to this window also outside it; the X side finds the window under the
// pointer from the screen position, so which window Windows sends them to does not matter
void grabPointer(Top tp)
{
    Win* t = static_cast<Win*>(tp);
    pointerGrabber = t;
    if (t)
        SetCapture(t->hwnd);
    else if (GetCapture())
        ReleaseCapture();
}

// XSetInputFocus into another top-level window
void activateTop(Top tp)
{
    Win* t = static_cast<Win*>(tp);
    if (!IsWindowVisible(t->hwnd))
        return;
    SetForegroundWindow(t->hwnd);
    SetFocus(t->hwnd);
}

// ---- the system clipboard

bool clipboardHasSelection()
{
    return false;
}

bool clipboardText(int which, std::string& utf8)
{
    if (which != 0 || !IsClipboardFormatAvailable(CF_UNICODETEXT) || !openClipboard())
        return false;
    bool ok = false;
    if (HANDLE hd = GetClipboardData(CF_UNICODETEXT)) {
        if (const wchar_t* p = static_cast<const wchar_t*>(GlobalLock(hd))) {
            std::wstring w(p);
            GlobalUnlock(hd);
            std::wstring o;
            o.reserve(w.size());
            for (size_t i = 0; i < w.size(); ++i)
                if (!(w[i] == L'\r' && i + 1 < w.size() && w[i + 1] == L'\n'))
                    o += w[i];
            utf8 = narrowOf(o, CP_UTF8);
            ok = true;
        }
    }
    CloseClipboard();
    return ok;
}

void setClipboardText(int which, const std::string& utf8)
{
    if (which != 0)
        return;   // no selection clipboard on Windows
    std::wstring w = wideOf(utf8.data(), (int)utf8.size()), o;
    o.reserve(w.size() + 16);
    for (size_t i = 0; i < w.size(); ++i) {
        if (w[i] == L'\n' && (i == 0 || w[i - 1] != L'\r'))
            o += L'\r';
        o += w[i];
    }
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, (o.size() + 1) * sizeof(wchar_t));
    if (!mem)
        return;
    if (wchar_t* p = static_cast<wchar_t*>(GlobalLock(mem))) {
        std::memcpy(p, o.c_str(), (o.size() + 1) * sizeof(wchar_t));
        GlobalUnlock(mem);
    }
    if (!openClipboard()) {
        GlobalFree(mem);
        return;
    }
    EmptyClipboard();   // the clipboard window owns it now (clipProc leaves our own changes out)
    if (!SetClipboardData(CF_UNICODETEXT, mem))
        GlobalFree(mem);
    CloseClipboard();
}

bool clipboardHasText(int which)
{
    return which == 0 && IsClipboardFormatAvailable(CF_UNICODETEXT) != FALSE;
}

void setClipboardTextAsOther(int which, const std::string& utf8)
{
    setClipboardText(which, utf8);
    Event ev;            // what Windows would say if another program had done it
    ev.type = Ev::ClipboardChanged;
    ev.top = 0;
    ev.x = which;
    ev.time = timeNow();
    deliver(ev);
}

// [patched] 0.37.17, requested by Forrest Cowcat: for XServerVendor (core/backend.h)
const char* windowSystemName() { return "Win32"; }

}  // namespace be
}  // namespace cowx11
