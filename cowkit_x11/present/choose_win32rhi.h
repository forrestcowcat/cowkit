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
// choose_win32rhi.h -- [patched] CowKit 0.39.29, requested by Forrest Cowcat (2027-01-01: "任何一步 混接都可以").
// cowkit_x11's backend is three parts: the window part (qt/backend_qt.cpp, win32/backend_win32.cpp), the drawing part
// (core/backend_draw.h) and the presenting part: how a window's finished picture reaches the screen.  Presenting was
// inside each window part: Qt windows through QPainter or QRhi, Win32 windows through GDI or Win32RHI.  This folder is
// for what of presenting belongs to no window part.  The first piece: which of Win32RHI's APIs to start -- the rules
// win32/backend_win32.cpp has had since 0.37.19, now also used by Qt windows (qt/win32present_qt.cpp).
// Plain C++ and win32rhi.h only: no Qt, no X, no windows.h.
#ifndef COWKIT_X11_PRESENT_CHOOSE_WIN32RHI_H
#define COWKIT_X11_PRESENT_CHOOSE_WIN32RHI_H

#include "../../win32rhi/win32rhi.h"

#include <string>

namespace cowx11 {
namespace be {

struct Win32RhiChoice {
    bool on = false;                 // Win32RHI is started, on api
    win32rhi::Api api = win32rhi::Api::None;
    bool forced = false;             // the environment named the API: that one alone was tried
    bool envOff = false;             // the environment says off
    bool envUnknown = false;         // the environment names an API this build has not
    bool savedOff = false;           // the saved choice (the menu's) is off
    std::string note;                // "" or "saved \"x\" is not in this build: automatic; "
    std::string notPossible;         // "<API> not possible: <why>; " for each one that did not start
};

// env: COWKIT_X11_RHI's value, trimmed, lower case ("" and "auto": not forced).  saved: the saved choice's key.
// software: also a software renderer.  refuse: COWKIT_X11_RHI_TEST_REFUSE (tests: keys, comma-separated, that count
// as not startable).  Forced: that API alone; saved or automatic: that one first (automatic: Direct3D 11), then
// Direct3D 11, Direct3D 12, OpenGL, Direct3D 9, Vulkan, OpenGL ES.  Starts the first that can (win32rhi::start).
Win32RhiChoice chooseWin32Rhi(const std::string& env, const std::string& saved, bool software, const std::string& refuse);

}  // namespace be
}  // namespace cowx11

#endif
