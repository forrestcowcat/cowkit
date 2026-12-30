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
// enlarge_qt.h -- [patched] CowKit 0.39.14, requested by Forrest Cowcat: core/enlarge.h for QImages (the Qt window halves).
#ifndef COWKIT_X11_QT_ENLARGE_QT_H
#define COWKIT_X11_QT_ENLARGE_QT_H

#include "../core/enlarge.h"

#include <QImage>
#include <QRegion>
#include <QSize>

#include <vector>

namespace cowx11 {
namespace be {

// img, of which `dirty` changed since the last time, made `to` pixels large; dirty becomes what changed of the
// result.  The result shares the Enlarger's memory: good until its next make().  A null image: not possible.
inline QImage enlargedImage(Enlarger& e, const QImage& img, const QSize& to, QRegion& dirty)
{
    if (img.isNull() || img.depth() != 32)
        return QImage();
    std::vector<Rect> parts;
    for (const QRect& r : dirty)
        parts.push_back(Rect{ r.x(), r.y(), r.width(), r.height() });
    const uint32_t* px = e.make(reinterpret_cast<const uint32_t*>(img.constBits()), img.width(), img.height(),
                                static_cast<int>(img.bytesPerLine() / 4), to.width(), to.height(), parts.data(),
                                static_cast<int>(parts.size()));
    if (!px)
        return QImage();
    if (e.all())
        dirty = QRect(QPoint(0, 0), to);
    else {
        dirty = QRegion();
        for (const Rect& r : e.changed())
            dirty += QRect(r.x, r.y, r.w, r.h);
    }
    return QImage(reinterpret_cast<const uchar*>(px), to.width(), to.height(), static_cast<qsizetype>(to.width()) * 4, img.format());
}

// a rectangle of the window and its neighbours: at 150% its edge is inside a screen pixel
inline QRegion withEdges(const QRegion& r)
{
    QRegion out;
    for (const QRect& q : r)
        out += q.adjusted(-1, -1, 1, 1);
    return out;
}

}  // namespace be
}  // namespace cowx11

#endif
