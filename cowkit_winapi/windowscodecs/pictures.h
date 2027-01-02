/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * YOURS (cowkit_winapi), requested by Forrest Cowcat. Source-level Win32 subset.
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
#pragma once
// PNG and JPEG of a 24-bit picture (blue, green, red; top row first), without a library (CowKit 0.38.09)
#include <cstddef>
#include <cstdint>
#include <vector>
namespace yours {
std::vector<unsigned char> pngOf(const unsigned char *bgr, unsigned w, unsigned h, size_t stride);
// (CowKit 0.39.31) the same from 32-bit pixels, 0x00RRGGBB (the top byte is not looked at), `stride` pixels from row to row.
// cowkit_x11 writes its windows' pictures with this: it builds this file under a name of its own (cowkit_x11/core/png.cpp),
// so a program with both YOURS and cowkit_x11 has no name twice.
std::vector<unsigned char> pngOfPixels(const uint32_t *xrgb, unsigned w, unsigned h, size_t stride);
std::vector<unsigned char> jpegOf(const unsigned char *bgr, unsigned w, unsigned h, size_t stride, int quality = 90);
// The other way (CowKit 0.39.18), for icons: 8 bits a channel, any colour type, not interlaced; out: 0xAARRGGBB, top row first
bool pngRead(const unsigned char *p, size_t n, int &w, int &h, std::vector<uint32_t> &out);
}
