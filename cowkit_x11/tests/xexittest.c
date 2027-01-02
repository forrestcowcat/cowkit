/*
 * xexittest.c -- [patched] CowKit 0.39.20, requested by Forrest Cowcat (Consed 29.4.0.128 on a static Qt 5.15.2, 2026-12-30: "SegFault"
 * after Quit Consed): X programs end with exit(), without XCloseDisplay.  Windows, text, a menu-like window, then exit( 0 ): the program must
 * end with exit code 0.  With "clip": the text it puts in the CLIPBOARD must still be there afterwards on Windows (seen by hand).
 * Part of CowKit (MIT), Copyright (c) 2026 Forrest Cowcat.
 */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/cursorfont.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char** argv)
{
    const char* what = argc > 1 ? argv[1] : "cfsiptud";   /* c cursors, f scalable font, s selection, i icon, p picture, t dialogs of the window, u one of
                                                        them unmapped, d one destroyed */
    Display* d = XOpenDisplay(NULL);
    Window w, m;
    XSetWindowAttributes a;
    GC gc;
    XFontStruct* f;
    int i, n = 0;
    if (!d) {
        printf("xexittest: no display\n");
        return 1;
    }
    w = XCreateSimpleWindow(d, DefaultRootWindow(d), 60, 60, 300, 120, 0, 0, WhitePixel(d, 0));
    a.override_redirect = True;
    a.background_pixel = WhitePixel(d, 0);
    m = XCreateWindow(d, DefaultRootWindow(d), 90, 120, 120, 60, 1, CopyFromParent, InputOutput, CopyFromParent, CWOverrideRedirect | CWBackPixel, &a);
    XStoreName(d, w, "xexittest");
    XSelectInput(d, w, ExposureMask | StructureNotifyMask);
    XMapWindow(d, w);
    XMapWindow(d, m);
    f = XLoadQueryFont(d, "7x13");
    if (!f)
        f = XLoadQueryFont(d, "fixed");
    gc = XCreateGC(d, w, 0, NULL);
    if (f)
        XSetFont(d, gc, f->fid);
    for (i = 0; i < 200 && n < 20; i++) {
        XSync(d, False);
        while (XPending(d)) {
            XEvent e;
            XNextEvent(d, &e);
            n++;
        }
        XDrawString(d, w, gc, 20, 40, "exit() without XCloseDisplay", 28);
        XDrawString(d, m, gc, 10, 20, "a menu", 6);
        XFillArc(d, w, gc, 200, 60, 40, 40, 0, 360 * 64);
    }
    if (strchr(what, 'c')) {
        XDefineCursor(d, w, XCreateFontCursor(d, XC_watch));
        XSync(d, False);
        XDefineCursor(d, w, XCreateFontCursor(d, XC_xterm));
    }
    if (strchr(what, 'f') && (f = XLoadQueryFont(d, "-*-helvetica-medium-r-normal--18-*-*-*-*-*-*-*")) != NULL) {
        XSetFont(d, gc, f->fid);
        XDrawString(d, w, gc, 20, 80, "another font", 12);
    }
    if (strchr(what, 's')) {
        Atom clip = XInternAtom(d, "CLIPBOARD", False);
        XSetSelectionOwner(d, clip, w, CurrentTime);
        XSetSelectionOwner(d, XA_PRIMARY, w, CurrentTime);
    }
    if (strchr(what, 'i')) {
        unsigned long icon[2 + 16 * 16];
        icon[0] = icon[1] = 16;
        for (i = 0; i < 16 * 16; i++)
            icon[2 + i] = 0xff3060a0UL;
        XChangeProperty(d, w, XInternAtom(d, "_NET_WM_ICON", False), XA_CARDINAL, 32, PropModeReplace, (unsigned char*)icon, 2 + 16 * 16);
    }
    if (strchr(what, 'p')) {
        XImage* im = XGetImage(d, w, 0, 0, 20, 20, AllPlanes, ZPixmap);
        if (im)
            XDestroyImage(im);
    }
    if (strchr(what, 't')) {
        Window t[3];
        for (i = 0; i < 3; i++) {
            t[i] = XCreateSimpleWindow(d, DefaultRootWindow(d), 100 + 40 * i, 200 + 40 * i, 200, 100, 0, 0, WhitePixel(d, 0));
            XSetTransientForHint(d, t[i], i == 1 ? t[0] : w);
            XSelectInput(d, t[i], ExposureMask | StructureNotifyMask);
            XMapWindow(d, t[i]);
            XSync(d, False);
            XDrawString(d, t[i], gc, 20, 40, "a dialog", 8);
        }
        XSync(d, False);
        if (strchr(what, 'u'))
            XUnmapWindow(d, t[2]);
        if (strchr(what, 'd'))
            XDestroyWindow(d, t[0]);
        XUnmapWindow(d, m);
    }
    for (i = 0; i < 20; i++) {
        XSync(d, False);
        while (XPending(d)) {
            XEvent e;
            XNextEvent(d, &e);
            if (e.type == SelectionRequest) {   /* whoever asks (the system's clipboard) gets text */
                XSelectionEvent r;
                r.type = SelectionNotify;
                r.requestor = e.xselectionrequest.requestor;
                r.selection = e.xselectionrequest.selection;
                r.target = e.xselectionrequest.target;
                r.time = e.xselectionrequest.time;
                r.property = e.xselectionrequest.property;
                XChangeProperty(d, r.requestor, r.property, XA_STRING, 8, PropModeReplace, (const unsigned char*)"xexittest", 9);
                XSendEvent(d, r.requestor, False, 0, (XEvent*)&r);
            }
        }
    }
    XSync(d, False);
    printf("xexittest: %d events; exit( 0 )\n", n);
    fflush(stdout);
    exit(0);
}
