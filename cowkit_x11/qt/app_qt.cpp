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
// app_qt.cpp -- [patched] CowKit 0.39.30, requested by Forrest Cowcat: see app_qt.h.  The lines are qt/draw_qt.cpp's of 0.37.11 - 0.39.29.
#include "app_qt.h"
#include "ensure_app_qt.h"

#include <QCoreApplication>
#include <QEvent>
#include <QGuiApplication>
#ifdef COWKIT_X11_QT_WIDGET   // X windows are QWidgets (backend_widget_qt.cpp)
#include <QApplication>
#endif
#include <QWindow>
#include <QtGlobal>

#include <cstdlib>   // std::atexit (qt3b_m45_05)

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <ole2.h>      // OleFlushClipboard ([patched] 0.39.20)
#endif

namespace cowx11 {
namespace be {

static QGuiApplication* ownApp = nullptr;   // the application object, if cowkit_x11 made it

// [patched] qt3b_m45_05 (requested by Forrest Cowcat): X programs end with exit() (Consed does,
// so do the Motif tests), often without XCloseDisplay, and the QGuiApplication made below was
// then never deleted.  Qt frees the main thread's QThreadStorage data only when the application
// object goes, so on Windows its storage objects went at DLL unload with data still set:
// "QThreadStorage: entry N destroyed before end of thread".  At exit, before the DLLs are
// unloaded, the top-level windows go first, then the application object (only one cowkit_x11
// made itself).  exit() does not return, so it does not matter that this may run from inside
// an event that one of these windows is handling.
// Windows only: there the program's atexit handlers run before any DLL is unloaded, so Qt's own
// global objects are all still there.  Elsewhere (Linux: shared libraries' statics end in the same
// list as atexit, last made first gone) Qt's font cache storage, made after this handler was
// registered, would already be gone, and deleting the application object crashed in
// QFontDatabase (seen on Linux); there the message is not printed anyway.
#ifdef Q_OS_WIN
static void cleanUpAtExit()
{
    if (!ownApp)
        return;
#ifdef QT_STATIC
    // [patched] 0.39.20, requested by Forrest Cowcat (Consed on a static Qt 5.15.2: "SegFault" after Quit Consed): a static Qt's global
    // objects are in the program's own atexit list, as on Linux: those made after this handler was registered (thread storages, fonts) are
    // gone already, and deleting windows and the application object used them.  So nothing of Qt is taken apart: the process ends.
    // Only the clipboard: Qt hands Windows its text when it is asked for; now for all formats, so it is still there afterwards.
    OleFlushClipboard();
    return;
#else
    const QWindowList tops = QGuiApplication::topLevelWindows();
    for (QWindow* w : tops)
        delete w;   // cowkit_x11's TopWindows (each frees its surface)
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    delete ownApp;
    ownApp = nullptr;
#endif
}
#endif


#ifdef COWKIT_X11_QT_WIDGET
static QGuiApplication* makeWidgetsApp(int& argc, char** argv)
{
    return new QApplication(argc, argv);
}
#endif

void qtAppInit()
{
    // [patched] 0.39.33, requested by Forrest Cowcat: made in qt/ensure_app_qt.h, the one maker (the name, X before Wayland,
    // "do not quit with the last window" were here); which class and the exit clean-up stay here
    bool made = false;
#ifdef COWKIT_X11_QT_WIDGET
    QGuiApplication* app = ensureGuiApplication("cowkit_x11", AppPreferXcb, makeWidgetsApp, &made);
#else
    QGuiApplication* app = ensureGuiApplication("cowkit_x11", AppPreferXcb, nullptr, &made);
#endif
    if (made) {
        ownApp = app;
#ifdef Q_OS_WIN
        std::atexit(cleanUpAtExit);   // qt3b_m45_05, see cleanUpAtExit
#endif
    }
}

void qtAppShutdown()
{
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    delete ownApp;
    ownApp = nullptr;
}

void qtAppIdle()
{
    QCoreApplication::sendPostedEvents();
}

}  // namespace be
}  // namespace cowx11
