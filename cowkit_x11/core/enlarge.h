/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
 * input through a backend (Qt 6 in cowkit_x11/qt; a Win32 GDI one is planned). Written from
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
// enlarge.h -- [patched] CowKit 0.39.14, requested by Forrest Cowcat (2026-12-29 "拿 清晰画法 也给motif"): a window's picture
// for a screen of 125%, 150% ... .  X draws in its own pixels and the window half shows them larger.  At 200% a pixel is
// 2 x 2 screen pixels; at 150% nearest neighbour made one letter's stroke two pixels wide and the next one's one.  Here a
// screen pixel gets the colours of the X pixels it covers, each by how much of it: every stroke equally wide.
// Whole scales never come here.  Plain C++, no X, no Qt, no Windows: every window half and every way to the screen
// (GDI, Win32RHI, QPainter, QRhi) shows what make() gives, pixel for pixel.
#ifndef COWKIT_X11_CORE_ENLARGE_H
#define COWKIT_X11_CORE_ENLARGE_H

#include "backend.h"

#include <cstdint>
#include <vector>

namespace cowx11 {

// is this a scale for the Enlarger (above 1, not a whole number)?  COWKIT_X11_SMOOTH=0 in the environment: never
bool wantsEnlarger(double scale);

class Enlarger {
public:
    // the picture (w x h, 0xTTRRGGBB, stride pixels a row) as dw x dh pixels, dw >= w and dh >= h.  dirty: its rectangles
    // changed since the last call; n < 0: all of it.  The result (dw a row) stays valid until the next call.  The top
    // byte is not mixed: the one of the pixel that covers most.
    const uint32_t* make(const uint32_t* px, int w, int h, int stride, int dw, int dh, const be::Rect* dirty, int n);
    // what of the result differs from the last one (all(): everything)
    const std::vector<be::Rect>& changed() const { return changed_; }
    bool all() const { return all_; }
    const uint32_t* pixels() const { return out_.data(); }
    int width() const { return dw_; }
    int height() const { return dh_; }

private:
    struct Cell { int first; int second; uint32_t weight; };   // of 256: how much of `second`
    static void cells(std::vector<Cell>& c, int from, int to);
    void part(const uint32_t* px, int stride, const be::Rect& r);   // r: of the result
    int w_ = 0, h_ = 0, dw_ = 0, dh_ = 0;
    std::vector<Cell> across_, down_;
    std::vector<uint32_t> out_, row_[2];
    std::vector<be::Rect> changed_;
    bool all_ = true;
};

}  // namespace cowx11

#endif
