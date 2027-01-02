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
// ensure_app_qt.h -- [patched] CowKit 0.39.33, requested by Forrest Cowcat ("发现有邪度一高一低的 留 斜度高的 或者两者各取所邪"):
// Qt's application object for a program that may have none, in one place.  There were three makers: cowkit_x11's own
// (qt/app_qt.cpp), cowkit_motif's Qt presenter (Xlib/XPresenter_qt.cpp) and the QRhi presenter for programs that are not Qt
// programs (cowkit_originals/rhi/QrhiPresenter_qt.cpp).  Each keeps what is its own (which class, when it is deleted); what
// they shared is here: is there one already, the name, the platform, "do not quit with the last window".
// A header only (inline, no macro decides anything in it), so the three build lists stay as they are.
#ifndef COWKIT_X11_QT_ENSURE_APP_QT_H
#define COWKIT_X11_QT_ENSURE_APP_QT_H

#include <QGuiApplication>
#include <cstring>

namespace cowx11 {
namespace be {

enum : unsigned {
    AppKeepDpiAwareness = 1u,   // Windows: Qt leaves the process's DPI awareness as the program set it (a program that is not Qt's)
    AppPreferXcb = 2u           // Linux with a DISPLAY: X, not Wayland (X programs need their windows' places and pointer grabs)
};

// for a QApplication (Qt Widgets): the caller's own "return new QApplication(argc, argv);"
typedef QGuiApplication* (*AppMaker)(int& argc, char** argv);

// The program's QGuiApplication: the one there is, or a new one (then *made is true, and it is the caller's to delete or to keep).
// nullptr: the program has a QCoreApplication that is no QGuiApplication (Qt allows no second one).
// The user's own QT_QPA_PLATFORM always stays.
inline QGuiApplication* ensureGuiApplication(const char* name, unsigned flags, AppMaker maker = nullptr, bool* made = nullptr)
{
    if (made)
        *made = false;
    if (QCoreApplication::instance())
        return qobject_cast<QGuiApplication*>(QCoreApplication::instance());

    static int argc = 1;
    static char arg0[64];
    static char* argv[] = { arg0, nullptr };
    std::strncpy(arg0, name && *name ? name : "cowkit", sizeof arg0 - 1);
    arg0[sizeof arg0 - 1] = 0;

    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) {
#if defined(Q_OS_WIN)
        if (flags & AppKeepDpiAwareness)
            qputenv("QT_QPA_PLATFORM", "windows:dpiawareness=0");
#elif defined(Q_OS_LINUX) && !defined(Q_OS_ANDROID)
        // 0.37.23.02 (XEphem on WSLg, 2026-12-19): where both Wayland and X are there, Qt 6 takes Wayland, which gives a
        // program neither its windows' places nor pointer grabs outside popups: Motif's menus came up anywhere on the screen
        if ((flags & AppPreferXcb) && !qEnvironmentVariableIsEmpty("DISPLAY"))
            qputenv("QT_QPA_PLATFORM", "xcb");
#endif
    }
    (void)flags;

    QGuiApplication* app = maker ? maker(argc, argv) : new QGuiApplication(argc, argv);
    if (app) {
        QGuiApplication::setQuitOnLastWindowClosed(false);   // the program's own loop decides when it ends
        if (made)
            *made = true;
    }
    return app;
}

}  // namespace be
}  // namespace cowx11

#endif
