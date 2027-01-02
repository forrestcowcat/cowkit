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
// png.cpp -- CowKit 0.39.27, requested by Forrest Cowcat: see png.h.  PNG: the signature, IHDR, one IDAT, IEND.  The IDAT is a
// [patched] CowKit 0.39.31, requested by Forrest Cowcat (2027-01-01: "有现成方案的 不做"; "两者各取所邪"): this file had a PNG writer
// of its own (0.39.27), and CowKit already had one: cowkit_winapi/windowscodecs/pictures.cpp (0.38.09), which also reads PNGs
// and writes JPEGs.  Now there is one: what this file's writer did better (the row filters, the chains of matches) went into
// that file, and this file builds it -- under another namespace, so that a program with both YOURS and cowkit_x11 (the Win32
// GUI on MINE) does not get the same names twice.  Left here: the two file helpers.
#include "png.h"

#include <cstdio>

#define yours cowx11_pictures   // cowkit_winapi's namespace, by cowkit_x11's own name for it
#include "../../cowkit_winapi/windowscodecs/pictures.cpp"
#undef yours

namespace cowx11 {

FILE* openFile(const std::string& path, const char* mode)
{
#ifdef _MSC_VER
    FILE* f = nullptr;
    return fopen_s(&f, path.c_str(), mode) == 0 ? f : nullptr;
#else
    return fopen(path.c_str(), mode);
#endif
}

std::vector<uint8_t> pngOf(int w, int h, const uint32_t* pixels)
{
    if (w <= 0 || h <= 0 || !pixels)
        return std::vector<uint8_t>();
    return cowx11_pictures::pngOfPixels(pixels, unsigned(w), unsigned(h), size_t(w));
}

bool writePng(const std::string& path, int w, int h, const uint32_t* pixels)
{
    const std::vector<uint8_t> bytes = pngOf(w, h, pixels);
    if (bytes.empty())
        return false;
    FILE* f = openFile(path, "wb");
    if (!f)
        return false;
    const bool ok = fwrite(bytes.data(), 1, bytes.size(), f) == bytes.size();
    return fclose(f) == 0 && ok;
}

}  // namespace cowx11
