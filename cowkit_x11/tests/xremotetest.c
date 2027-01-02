/*
 * xremotetest.c -- CowKit 0.39.27, requested by Forrest Cowcat (2027-01-01): what cowkit_x11 writes for a program that is used
 * from outside (include/cowkit_x11.h): CowkitX11SavePng, CowkitX11SaveWindows, and the folder of COWKIT_X11_REMOTE, here used by
 * the program itself: it writes command.txt, goes on with its own event loop, and looks at result.txt, at the files and at the
 * X events the commands made.  Prints each check and "XREMOTETEST RESULT: PASS" or FAIL.
 * Part of CowKit (MIT), Copyright (c) 2027 Forrest Cowcat.
 */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>

#include <cowkit_x11.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#ifndef _MSC_VER   /* 0.39.28: MSVC's <stdlib.h> has it here (C4273 with a second declaration, seen by Forrest Cowcat's .141 report) */
int __cdecl _putenv_s(const char *name, const char *value);   /* (MinGW-w64: as x3btest.c, the X libraries' defines hide it) */
#endif
#else
#include <sys/stat.h>
#endif

#define FOLDER "xremotetest_folder"

static int failed = 0;

static void check(int ok, const char *what)
{
    printf("  %-72s %s\n", what, ok ? "ok" : "FAILED");
    fflush(stdout);
    if (!ok)
        failed++;
}

static unsigned char *fileBytes(const char *name, long *size)
{
    char path[300];
    FILE *f;
    unsigned char *p = NULL;
    *size = 0;
    snprintf(path, sizeof path, FOLDER "/%s", name);
    f = fopen(path, "rb");
    if (!f)
        return NULL;
    if (fseek(f, 0, SEEK_END) == 0 && (*size = ftell(f)) >= 0 && fseek(f, 0, SEEK_SET) == 0) {
        p = (unsigned char *) malloc((size_t) *size + 1);
        if (p && fread(p, 1, (size_t) *size, f) != (size_t) *size) {
            free(p);
            p = NULL;
        }
        if (p)
            p[*size] = 0;
    }
    fclose(f);
    return p;
}

static unsigned long crcOf(const unsigned char *p, size_t n)
{
    unsigned long crc = 0xfffffffful;
    size_t i;
    int k;
    for (i = 0; i < n; i++) {
        crc ^= p[i];
        for (k = 0; k < 8; k++)
            crc = (crc & 1) ? 0xedb88320ul ^ (crc >> 1) : crc >> 1;
    }
    return (~crc) & 0xfffffffful;
}

static unsigned long be32(const unsigned char *p)
{
    return ((unsigned long) p[0] << 24) | ((unsigned long) p[1] << 16) | ((unsigned long) p[2] << 8) | p[3];
}

/* a PNG file of w x h: the signature, every chunk's check sum, IHDR first and IEND last */
static int pngIs(const char *name, unsigned long w, unsigned long h)
{
    static const unsigned char signature[8] = { 0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a };
    long size, at = 8;
    int ok = 1, chunks = 0, sawData = 0, sawEnd = 0;
    unsigned char *p = fileBytes(name, &size);
    if (!p)
        return 0;
    if (size < 8 + 25 + 12 || memcmp(p, signature, 8) != 0)
        ok = 0;
    while (ok && at + 12 <= size && !sawEnd) {
        const unsigned long n = be32(p + at);
        if (n > (unsigned long) (size - at - 12)) {
            ok = 0;
            break;
        }
        if (crcOf(p + at + 4, (size_t) n + 4) != be32(p + at + 8 + n))
            ok = 0;
        if (chunks == 0 && (memcmp(p + at + 4, "IHDR", 4) != 0 || n != 13 || be32(p + at + 8) != w || be32(p + at + 12) != h ||
                            p[at + 16] != 8 || p[at + 17] != 2))
            ok = 0;
        if (memcmp(p + at + 4, "IDAT", 4) == 0 && n > 6)
            sawData = 1;
        if (memcmp(p + at + 4, "IEND", 4) == 0)
            sawEnd = 1;
        at += 12 + (long) n;
        chunks++;
    }
    free(p);
    return ok && sawData && sawEnd && at == size;
}

int main(void)
{
    Display *d;
    Window w;
    GC gc;
    XSetWindowAttributes a;
    XEvent e;
    char typed[64], line[300], path[300], id[40];
    unsigned char *text;
    FILE *f;
    long size;
    int i, exposed = 0, press = 0, release = 0, pressX = -1, pressY = -1, sawReturn = 0, sawControlA = 0, done = 0, ntyped = 0;
    const int wx = 120, wy = 100;

    setvbuf(stdout, NULL, _IONBF, 0);
#ifdef _WIN32
    _mkdir(FOLDER);
    _putenv_s("COWKIT_X11_REMOTE", FOLDER);
#else
    mkdir(FOLDER, 0777);
    setenv("COWKIT_X11_REMOTE", FOLDER, 1);
#endif
    remove(FOLDER "/command.txt");
    remove(FOLDER "/result.txt");
    remove(FOLDER "/ready.txt");
    remove(FOLDER "/screen.png");
    remove(FOLDER "/window.png");
    remove(FOLDER "/windows.json");
    remove(FOLDER "/log.txt");

    d = XOpenDisplay(NULL);
    if (!d) {
        printf("no display\nXREMOTETEST RESULT: FAIL\n");
        return 1;
    }
    check(strcmp(CowkitX11RemoteFolder(), FOLDER) == 0, "CowkitX11RemoteFolder is the variable's folder");
    a.override_redirect = True;   /* (its place is the one asked for, with any window manager) */
    a.background_pixel = WhitePixel(d, 0);
    w = XCreateWindow(d, DefaultRootWindow(d), wx, wy, 300, 200, 0, CopyFromParent, InputOutput, CopyFromParent,
                      CWOverrideRedirect | CWBackPixel, &a);
    XStoreName(d, w, "xremotetest");
    XSelectInput(d, w, ExposureMask | ButtonPressMask | ButtonReleaseMask | KeyPressMask);
    XMapWindow(d, w);
    gc = XCreateGC(d, w, 0, NULL);
    for (i = 0; i < 300 && !exposed; i++) {
        CowkitX11WaitForEvents(20);
        while (XPending(d)) {
            XNextEvent(d, &e);
            if (e.type == Expose)
                exposed = 1;
        }
    }
    XSetForeground(d, gc, 0xff0000);
    XFillRectangle(d, w, gc, 10, 10, 40, 30);
    XSync(d, False);

    /* the calls themselves */
    check(CowkitX11SavePng(w, FOLDER "/direct.png") == 1 && pngIs("direct.png", 300, 200), "CowkitX11SavePng: the window, 300 x 200");
    check(CowkitX11SavePng(0x7ffffff, FOLDER "/none.png") == 0, "CowkitX11SavePng: 0 for a window that is not there");
    check(CowkitX11SaveWidgets(FOLDER "/none.json") == 0, "CowkitX11SaveWidgets: 0 without a writer");

    /* the folder */
    snprintf(id, sizeof id, "0x%lx", (unsigned long) w);
    f = fopen(FOLDER "/command.tmp", "wb");
    if (f) {
        fprintf(f, "# xremotetest\ninfo\nscreen screen.png\npng window.png %s\nwindows windows.json\nwidgets widgets.json\n"
                   "nonsense 1 2\nclick %d %d\ntext Ab1!\nkey Return\nkey a ctrl\nwait 100\n", id, wx + 50, wy + 60);
        fclose(f);
    }
    check(f != NULL && rename(FOLDER "/command.tmp", FOLDER "/command.txt") == 0, "command.txt written");
    for (i = 0; i < 1500 && !done; i++) {
        CowkitX11WaitForEvents(20);
        while (XPending(d)) {
            char buf[16];
            KeySym ks = NoSymbol;
            int n;
            XNextEvent(d, &e);
            switch (e.type) {
            case ButtonPress:
                press++;
                pressX = e.xbutton.x;
                pressY = e.xbutton.y;
                break;
            case ButtonRelease:
                release++;
                break;
            case KeyPress:
                n = XLookupString(&e.xkey, buf, (int) sizeof buf, &ks, NULL);
                if (ks == XK_Return)
                    sawReturn = 1;
                else if ((e.xkey.state & ControlMask) && (ks == XK_a || ks == XK_A))
                    sawControlA = 1;
                else if (n == 1 && ntyped < (int) sizeof typed - 1)
                    typed[ntyped++] = buf[0];
                break;
            default:
                break;
            }
        }
        f = fopen(FOLDER "/result.txt", "rb");
        if (f) {
            fclose(f);
            done = 1;
        }
    }
    typed[ntyped] = 0;
    check(done, "result.txt came");
    text = fileBytes("ready.txt", &size);
    check(text != NULL && strncmp((const char *) text, "cowkit_x11 remote 1\n", 20) == 0, "ready.txt");
    free(text);
    f = fopen(FOLDER "/command.txt", "rb");
    check(f == NULL, "command.txt was taken away");
    if (f)
        fclose(f);

    text = fileBytes("result.txt", &size);
    if (text) {
        static const char *const want[] = { "ok info: screen ", "ok screen screen.png", "ok png window.png ", "ok windows windows.json",
                                            "error widgets widgets.json", "error nonsense 1 2", "ok click ", "ok text Ab1!",
                                            "ok key Return", "ok key a ctrl", "ok wait 100" };
        const char *at = (const char *) text;
        int good = 1, lines = 0;
        for (i = 0; i < (int) (sizeof want / sizeof want[0]); i++) {
            const char *end = strchr(at, '\n');
            if (!end || strncmp(at, want[i], strlen(want[i])) != 0) {
                good = 0;
                printf("    line %d: wanted \"%s ...\"\n", i + 1, want[i]);
                break;
            }
            at = end + 1;
            lines++;
        }
        check(good && *at == 0, "result.txt: a line for each command, in order, the two wrong ones as errors");
        if (!good || *at)
            printf("%s", (const char *) text);
        (void) lines;
        free(text);
    } else {
        check(0, "result.txt can be read");
    }
    check(pngIs("screen.png", (unsigned long) DisplayWidth(d, 0), (unsigned long) DisplayHeight(d, 0)), "screen.png: a PNG as large as the screen");
    check(pngIs("window.png", 300, 200), "window.png: a PNG of 300 x 200");
    text = fileBytes("windows.json", &size);
    snprintf(line, sizeof line, "\"id\": \"%s\", \"title\": \"xremotetest\"", id);
    snprintf(path, sizeof path, "\"x\": %d, \"y\": %d, \"w\": 300, \"h\": 200, \"mapped\": true, \"shown\": true", wx, wy);
    check(text != NULL && strstr((const char *) text, line) != NULL && strstr((const char *) text, path) != NULL,
          "windows.json: the window with its id, title, place and size");
    free(text);
    check(press == 1 && release == 1 && pressX == 50 && pressY == 60, "click: one press and one release at 50, 60 in the window");
    check(strcmp(typed, "Ab1!") == 0, "text: the keys give Ab1! (Shift where the character needs it)");
    check(sawReturn, "key Return");
    check(sawControlA, "key a ctrl");
    /* 0.39.28: log.txt, the round with its answers as comment lines */
    text = fileBytes("log.txt", &size);
    check(text != NULL && strncmp((const char *) text, "# 20", 4) == 0 && strstr((const char *) text, " cowkit_x11 remote 1 began, shown by ") &&
          strstr((const char *) text, "\nscreen screen.png\n# ok\n") && strstr((const char *) text, "\nnonsense 1 2\n# error: ") &&
          strstr((const char *) text, "\nkey a ctrl\n# ok\nwait 100\n# ok\n"),
          "log.txt: the time, each command and its answer as a # line");
    free(text);
    if (strcmp(typed, "Ab1!") != 0)
        printf("    typed: \"%s\"\n", typed);

    XCloseDisplay(d);
    printf("XREMOTETEST RESULT: %s (%d failed)\n", failed ? "FAIL" : "PASS", failed);
    return failed ? 1 : 0;
}
