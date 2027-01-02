/*
 * xscreenstest.c -- [patched] CowKit 0.39.20, requested by Forrest Cowcat: two screens with different scales, the Win32 backend.  One
 * screen is enough: the test tells one window what Windows tells it when it is dragged to a screen of 150%, 200% and back
 * (WM_DPICHANGED).  X must see nothing of it: the same sizes, the pointer on the same X pixel, a menu at its place; and the other
 * window must stay as it is.  Windows' half: xscreenstest_win32.cpp.  Part of CowKit (MIT), Copyright (c) 2026 Forrest Cowcat.
 */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>

void screensBegin(void);
void screensWait(void);
void* screensWindow(const char* title);
void screensDpi(void* h, int dpi);
void screensClient(void* h, int* x, int* y, int* w, int* hh);
void screensMouse(void* h, int x, int y);
unsigned long screensPixel(void* h, int x, int y);

static Display* d;
static int bad = 0, ran = 0;
static int lastW, lastH, lastX = -1, lastY = -1, lastRX, lastRY;
static Window a, b;
static GC gc;

/* X pixels as screen pixels, as the backend counts */
static int S(int v, int dpi) { return (v * dpi + 48) / 96; }

static void check(int ok, const char* what, int got, int want)
{
    ran++;
    if (!ok) {
        bad++;
        printf("  WRONG %s: %d, not %d\n", what, got, want);
    }
}

static void picture(Window w)
{
    XSetForeground(d, gc, 0xffffff);
    XFillRectangle(d, w, gc, 0, 0, 400, 300);
    XSetForeground(d, gc, 0x2060c0);
    XFillRectangle(d, w, gc, 300, 200, 40, 40);
}

static void events(void)
{
    int i;
    for (i = 0; i < 12; i++) {
        XSync(d, False);
        while (XPending(d)) {
            XEvent e;
            XNextEvent(d, &e);
            if (e.type == ConfigureNotify && e.xconfigure.window == a) {
                lastW = e.xconfigure.width;
                lastH = e.xconfigure.height;
            } else if (e.type == MotionNotify && e.xmotion.window == a) {
                lastX = e.xmotion.x;
                lastY = e.xmotion.y;
                lastRX = e.xmotion.x_root;
                lastRY = e.xmotion.y_root;
            } else if (e.type == Expose) {
                picture(e.xexpose.window);
            }
        }
    }
}

static Window top(const char* title, int x, int y)
{
    XSizeHints h;
    Window w = XCreateSimpleWindow(d, DefaultRootWindow(d), x, y, 400, 300, 0, 0, 0xffffff);
    h.flags = USPosition | USSize;
    h.x = x;
    h.y = y;
    h.width = 400;
    h.height = 300;
    XSetWMNormalHints(d, w, &h);
    XStoreName(d, w, title);
    XSelectInput(d, w, ExposureMask | StructureNotifyMask | PointerMotionMask);
    XMapWindow(d, w);
    return w;
}

int main(void)
{
    static const int dpis[] = { 96, 144, 192, 120, 96 };
    int i, k, bx, by, bw, bh;
    void *ha, *hb;
    XSetWindowAttributes at;
    screensBegin();
    d = XOpenDisplay(NULL);
    if (!d) {
        printf("XSCREENSTEST RESULT: FAIL (no display)\n");
        return 1;
    }
    a = top("xscreenstest a", 60, 40);
    b = top("xscreenstest b", 20, 700);
    gc = XCreateGC(d, a, 0, NULL);
    events();
    ha = screensWindow("xscreenstest a");
    hb = screensWindow("xscreenstest b");
    if (!ha || !hb) {
        printf("XSCREENSTEST RESULT: FAIL (no windows)\n");
        return 1;
    }
    screensClient(hb, &bx, &by, &bw, &bh);
    for (i = 0; i < (int)(sizeof dpis / sizeof dpis[0]); i++) {
        const int dpi = dpis[i], before = bad;
        int x, y, w, h, mx, my, mw, mh, rx, ry;
        unsigned int gw, gh, bo, de;
        Window r, child, m;
        void* hm;
        screensDpi(ha, dpi);   /* the first too: the screen itself may not be at 100% */
        events();
        screensClient(ha, &x, &y, &w, &h);
        check(w == S(400, dpi), "width on the screen", w, S(400, dpi));
        check(h == S(300, dpi), "height on the screen", h, S(300, dpi));
        XGetGeometry(d, a, &r, &rx, &ry, &gw, &gh, &bo, &de);
        check(gw == 400, "X's width", (int)gw, 400);
        check(gh == 300, "X's height", (int)gh, 300);
        if (lastW) {
            check(lastW == 400, "ConfigureNotify's width", lastW, 400);
            check(lastH == 300, "ConfigureNotify's height", lastH, 300);
        }
        lastX = lastY = -1;
        screensMouse(ha, S(210, dpi) + dpi / 192, S(130, dpi) + dpi / 192);
        events();
        check(lastX == 210, "the pointer's x", lastX, 210);
        check(lastY == 130, "the pointer's y", lastY, 130);
        XTranslateCoordinates(d, a, DefaultRootWindow(d), 0, 0, &rx, &ry, &child);
        check(lastRX == rx + 210, "the pointer's x_root", lastRX, rx + 210);
        check(lastRY == ry + 130, "the pointer's y_root", lastRY, ry + 130);
        for (k = 0; k < 40 && screensPixel(ha, S(320, dpi), S(220, dpi)) != 0x2060c0; k++) {   /* the card shows it when it is ready */
            screensWait();
            events();
        }
        if (k)
            printf("  (the picture came after %d ms)\n", k * 25);
        /* the picture: the blue square where it belongs, white beside it */
        check(screensPixel(ha, S(320, dpi), S(220, dpi)) == 0x2060c0, "the square's colour",
              (int)screensPixel(ha, S(320, dpi), S(220, dpi)), 0x2060c0);
        check(screensPixel(ha, S(290, dpi), S(220, dpi)) == 0xffffff, "white left of it",
              (int)screensPixel(ha, S(290, dpi), S(220, dpi)), 0xffffff);
        check(screensPixel(ha, S(350, dpi), S(250, dpi)) == 0xffffff, "white below it",
              (int)screensPixel(ha, S(350, dpi), S(250, dpi)), 0xffffff);
        /* a menu of this window */
        at.override_redirect = True;
        at.background_pixel = 0xffd040;
        m = XCreateWindow(d, DefaultRootWindow(d), rx + 50, ry + 60, 120, 80, 0, CopyFromParent, InputOutput, CopyFromParent,
                          CWOverrideRedirect | CWBackPixel, &at);
        XStoreName(d, m, "xscreenstest menu");
        XMapRaised(d, m);
        events();
        hm = screensWindow("xscreenstest menu");
        check(hm != NULL, "the menu is there", hm != NULL, 1);
        if (hm) {
            screensClient(hm, &mx, &my, &mw, &mh);
            check(mx == x + S(50, dpi), "the menu's x", mx, x + S(50, dpi));
            check(my == y + S(60, dpi), "the menu's y", my, y + S(60, dpi));
            check(mw == S(120, dpi), "the menu's width", mw, S(120, dpi));
            check(mh == S(80, dpi), "the menu's height", mh, S(80, dpi));
        }
        XDestroyWindow(d, m);
        /* resized by the program: in this window's scale */
        XResizeWindow(d, a, 440, 320);
        events();
        screensClient(ha, &x, &y, &w, &h);
        check(w == S(440, dpi), "width after XResizeWindow", w, S(440, dpi));
        XResizeWindow(d, a, 400, 300);
        events();
        screensClient(hb, &x, &y, &w, &h);
        check(x == bx && y == by && w == bw && h == bh, "the other window's width", w, bw);
        printf("xscreenstest: %d%%: %s\n", dpi * 100 / 96, bad == before ? "OK" : "WRONG");
        fflush(stdout);
    }
    printf("XSCREENSTEST RESULT: %s (%d checks, %d wrong)\n", bad ? "FAIL" : "PASS", ran, bad);
    XCloseDisplay(d);
    return bad ? 1 : 0;
}
