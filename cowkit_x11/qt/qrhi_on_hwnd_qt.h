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
// qrhi_on_hwnd_qt.h -- [patched] CowKit 0.39.34, requested by Forrest Cowcat ("任何一步 混接都可以"; the last empty place of
// cowkit_x11.cmake's table: WIN32 windows, presented by Qt's QRhi).  Nothing new is drawn or presented here: the presenter is
// qt/rhipresent_qt.cpp's RhiPresenter (the one Qt windows use: HDR, the graphics card's drawings, the enlarger), on the HWND as
// a foreign QWindow (QWindow::fromWinId, as cowkit_originals/rhi/QrhiPresenter_qt.cpp does), behind win32rhi.h's Presenter, so
// win32/backend_win32.cpp presents as it always has.  Qt's application object: qt/app_qt.cpp, qt/ensure_app_qt.h.
// The mirror of qt/win32present_qt.cpp (Qt windows, presented by Win32RHI).
#ifndef COWKIT_X11_QT_QRHI_ON_HWND_QT_H
#define COWKIT_X11_QT_QRHI_ON_HWND_QT_H

#include "../../win32rhi/win32rhi.h"
#include <string>

namespace cowx11 {
namespace be {

// Qt's application object if the program has none, then the QRhi by qt/rhipresent_qt.cpp's own rules (COWKIT_X11_RHI=<api>|off,
// the saved choice, the platform's default).  false: QRhi presents nothing (why says); the caller goes on with Win32RHI or GDI.
bool qrhiWin32Start(std::string& why);
const char* qrhiWin32Info();        // "QRhi: Direct3D 11 on <device>"
win32rhi::Api qrhiWin32Api();       // the API QRhi runs on, in win32rhi's names (None: one win32rhi has no name for)
// hwnd: a top-level window of this thread.  Deleted before the window is destroyed.
win32rhi::Presenter* qrhiWin32CreatePresenter(void* hwnd, std::string& why);

}  // namespace be
}  // namespace cowx11

#endif
