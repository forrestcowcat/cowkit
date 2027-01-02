/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_motif, the half without Qt (0.37.35.03): things Motif, Xt and Xlib give a program and
 * Win32 does not, written for Forrest Cowcat's native Windows version of XEphem. No Motif code is
 * used, in namespace cowkit::motif. No Qt, no X server; portable C++17.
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
// hwnd_qt.h -- CowKit 0.39.26, requested by Forrest Cowcat (2027-01-01 "Cygwin 编mineQ 我也想强行对齐5.15"): are this program's Qt windows
// Windows' own (HWNDs)?  On Windows: always.  A Cygwin program's Qt is either Cygwin's own (xcb: X windows) or one with Qt's
// windows platform plugin (not_cowkit's qt5152_cygwin): asked at run time.  Where neither: COWKIT_X11_QT_HWND is not defined.
#ifndef COWKIT_X11_QT_HWND_QT_H
#define COWKIT_X11_QT_HWND_QT_H

#include <QGuiApplication>

#if defined(_WIN32)
#define COWKIT_X11_QT_HWND
namespace cowx11 { namespace be { inline bool qtWindowsAreHwnds() { return true; } } }
#elif defined(__CYGWIN__)
#define COWKIT_X11_QT_HWND
namespace cowx11 { namespace be {
inline bool qtWindowsAreHwnds() { return QGuiApplication::platformName() == QLatin1String("windows"); }
} }
#endif

#endif
