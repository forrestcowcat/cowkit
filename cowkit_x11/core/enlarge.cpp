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
// enlarge.cpp -- [patched] CowKit 0.39.14, requested by Forrest Cowcat.  See enlarge.h.
#include "enlarge.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace cowx11 {

bool wantsEnlarger(double scale)
{
    static const bool off = [] {
        const char* e = getenv("COWKIT_X11_SMOOTH");
        return e && (!std::strcmp(e, "0") || !std::strcmp(e, "off"));
    }();
    return !off && scale > 1.0 && std::fabs(scale - std::floor(scale + 0.5)) > 1e-6;
}

// screen pixel i covers [i, i + 1) * from / to of the picture: at most two of its pixels, as to >= from
void Enlarger::cells(std::vector<Cell>& c, int from, int to)
{
    c.resize(static_cast<size_t>(to));
    for (int i = 0; i < to; ++i) {
        // in units of 1 / to of a picture's pixel
        const long long a = static_cast<long long>(i) * from, b = a + from;
        Cell& x = c[static_cast<size_t>(i)];
        x.first = static_cast<int>(a / to);
        const long long edge = static_cast<long long>(x.first + 1) * to;
        x.second = x.first;
        x.weight = 0;
        if (b > edge && x.first + 1 < from) {
            x.second = x.first + 1;
            x.weight = static_cast<uint32_t>(((b - edge) * 256 + from / 2) / from);
        }
    }
}

namespace {

// a (256 - k) + b k, each colour by itself; the top byte of the one that counts more
inline uint32_t mixed(uint32_t a, uint32_t b, uint32_t k)
{
    if (a == b || k == 0)
        return a;
    const uint32_t j = 256 - k;
    const uint32_t rb = ((a & 0xff00ffu) * j + (b & 0xff00ffu) * k + 0x800080u) >> 8;
    const uint32_t g = ((a & 0x00ff00u) * j + (b & 0x00ff00u) * k + 0x008000u) >> 8;
    return ((k > 128 ? b : a) & 0xff000000u) | (rb & 0xff00ffu) | (g & 0x00ff00u);
}

}  // namespace

void Enlarger::part(const uint32_t* px, int stride, const be::Rect& r)
{
    const size_t n = static_cast<size_t>(r.w);
    int have[2] = { -1, -1 };   // the picture's rows in row_
    for (std::vector<uint32_t>& row : row_)
        if (row.size() < n)
            row.resize(n);
    // the picture's row y, enlarged sideways; `keep`: the other one still needed
    auto across = [&](int y, int keep) {
        if (have[0] == y) return 0;
        if (have[1] == y) return 1;
        const int k = have[0] == keep && keep >= 0 ? 1 : 0;
        const uint32_t* from = px + static_cast<size_t>(y) * static_cast<size_t>(stride);
        const Cell* c = &across_[static_cast<size_t>(r.x)];
        uint32_t* to = row_[k].data();
        for (size_t i = 0; i < n; ++i)
            to[i] = mixed(from[c[i].first], from[c[i].second], c[i].weight);
        have[k] = y;
        return k;
    };
    for (int y = r.y; y < r.y + r.h; ++y) {
        const Cell& c = down_[static_cast<size_t>(y)];
        uint32_t* to = &out_[static_cast<size_t>(y) * static_cast<size_t>(dw_) + static_cast<size_t>(r.x)];
        const int a = across(c.first, c.weight ? c.second : -1);
        if (!c.weight) {
            std::memcpy(to, row_[a].data(), n * sizeof(uint32_t));
            continue;
        }
        const int b = across(c.second, c.first);
        const uint32_t* p = row_[a].data();
        const uint32_t* q = row_[b].data();
        for (size_t i = 0; i < n; ++i)
            to[i] = mixed(p[i], q[i], c.weight);
    }
}

const uint32_t* Enlarger::make(const uint32_t* px, int w, int h, int stride, int dw, int dh, const be::Rect* dirty, int n)
{
    changed_.clear();
    if (!px || w <= 0 || h <= 0 || dw < w || dh < h)
        return nullptr;
    if (w != w_ || h != h_ || dw != dw_ || dh != dh_) {
        w_ = w; h_ = h; dw_ = dw; dh_ = dh;
        cells(across_, w, dw);
        cells(down_, h, dh);
        out_.resize(static_cast<size_t>(dw) * static_cast<size_t>(dh));
        n = -1;
    }
    all_ = n < 0;
    if (all_) {
        part(px, stride, be::Rect{ 0, 0, dw, dh });
        return out_.data();
    }
    for (int i = 0; i < n; ++i) {
        const int x0 = std::max(0, dirty[i].x), y0 = std::max(0, dirty[i].y);
        const int x1 = std::min(w, dirty[i].x + dirty[i].w), y1 = std::min(h, dirty[i].y + dirty[i].h);
        if (x0 >= x1 || y0 >= y1)
            continue;
        // the screen pixels that show any of it
        const int a = static_cast<int>(static_cast<long long>(x0) * dw / w), c = static_cast<int>(static_cast<long long>(y0) * dh / h);
        const int b = static_cast<int>((static_cast<long long>(x1) * dw + w - 1) / w), d = static_cast<int>((static_cast<long long>(y1) * dh + h - 1) / h);
        const be::Rect r = { a, c, std::min(b, dw) - a, std::min(d, dh) - c };
        part(px, stride, r);
        changed_.push_back(r);
    }
    return out_.data();
}

}  // namespace cowx11
