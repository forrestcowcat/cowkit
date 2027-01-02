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
// win32present_qt.h -- [patched] CowKit 0.39.29, requested by Forrest Cowcat (2027-01-01: "任何一步 混接都可以").
// The first mix of the two lines: Qt windows (this folder's window part) presented by CowKit's Win32RHI, which until now
// only Win32 windows used (win32/backend_win32.cpp).  Where a Qt window is one of Windows' own (hwnd_qt.h: Windows, and
// Cygwin with Qt's windows plugin) Win32RHI gets its HWND; Qt makes the window, handles its input, and never paints it.
// What it is for: Direct3D 9 with any Qt, Direct3D 12 with Qt 5.15 -- APIs that Qt's own QRhi has not.
// Asked for at run time, before the first window:
//   COWKIT_X11_PRESENT = win32rhi    Win32RHI presents (its API: COWKIT_X11_RHI, the saved choice, automatic: the rules of
//                                    present/choose_win32rhi.h)
//   COWKIT_X11_PRESENT = qt          Qt presents (QRhi or QPainter, rhipresent_qt.h)
//   not set, or auto                 Win32RHI where COWKIT_X11_RHI names an API only it has (d3d9; with Qt 5 also d3d12),
//                                    else Qt: as before
// Not possible (not Windows' windows, or no API of Win32RHI starts): Qt presents, and stderr says why.
// While running: any failed present, a lost device too -> QPainter for every window (NOT PORTED YET: making a lost
// device again, as win32/backend_win32.cpp does).  NOT PORTED YET on this path as well: HDR, "drawn by the GPU", the
// smooth enlarging at 125%, 150% (the card enlarges the picture).  Menus and tool tips: QPainter, as with QRhi.
#ifndef COWKIT_X11_QT_WIN32PRESENT_QT_H
#define COWKIT_X11_QT_WIN32PRESENT_QT_H

#include <QImage>
#include <QRegion>

#include <string>

QT_BEGIN_NAMESPACE
class QWindow;
QT_END_NAMESPACE
namespace win32rhi { class Presenter; }

namespace cowx11 {
namespace be {

#ifdef COWKIT_X11_QT_WIN32RHI
bool win32Presenting();        // decided once (the first call): Win32RHI presents the normal top-level windows
bool win32Took();              // it was chosen at the start (still true after it stopped: QRhi is not started then)
const char* win32PresentInfo();   // "Direct3D 9 on <device> (Qt windows; ...)", or "QPainter (Win32RHI stopped: <why>)"
std::string win32ApiName();    // "Direct3D 9" ...
void setWin32StoppedHandler(void (*f)());   // called when it stops while the program runs: every window to QPainter

class Win32Presenter {
public:
    explicit Win32Presenter(QWindow* w) : w_(w) {}
    ~Win32Presenter();
    // shows img (the window's surface) in the whole window; dirty: what changed since the last call, img's pixels.
    // false: it stopped (the handler was called): show this picture with QPainter
    bool present(const QImage& img, const QRegion& dirty);
    void windowGone();   // [patched] 0.39.31: the native window is about to be destroyed: let go of it

private:
    QWindow* w_;
    win32rhi::Presenter* p_ = nullptr;
    int lastW_ = -1, lastH_ = -1, lastImgW_ = -1, lastImgH_ = -1;
};
#else
inline bool win32Presenting() { return false; }
inline bool win32Took() { return false; }
#endif

}  // namespace be
}  // namespace cowx11

#endif
