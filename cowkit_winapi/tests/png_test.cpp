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
// CowKit 0.39.18: the PNG reader for icons: what pngOf writes comes back the same; a small file with dynamic Huffman codes, a
// palette and transparency; damaged files are refused or read, never past their end
#include "../windowscodecs/pictures.h"
#include <cstdio>
static int failures;
#define CHECK(x) do { if (!(x)) { std::printf("FAIL line %d: %s\n", __LINE__, #x); ++failures; } } while (false)
int main() {
    std::vector<unsigned char> bgr;
    unsigned seed = 1;
    const auto next = [&] { return seed = seed * 1103515245u + 12345u, seed >> 16; };
    const unsigned w = 61, h = 47;
    for (unsigned y = 0; y < h; ++y)
        for (unsigned x = 0; x < w; ++x)
            for (unsigned c = 0; c < 3; ++c)
                bgr.push_back(static_cast<unsigned char>(y < 20 ? x * 4 + c * y : y < 30 ? 200 : next()));
    const auto png = yours::pngOf(bgr.data(), w, h, w * 3);
    int W = 0, H = 0;
    std::vector<uint32_t> px;
    CHECK(yours::pngRead(png.data(), png.size(), W, H, px));
    CHECK(W == int(w) && H == int(h) && px.size() == size_t(w) * h);
    bool same = px.size() == size_t(w) * h;
    for (size_t k = 0; same && k < px.size(); ++k)
        same = px[k] == (0xff000000u | uint32_t(bgr[k * 3 + 2]) << 16 | uint32_t(bgr[k * 3 + 1]) << 8 | bgr[k * 3]);
    CHECK(same);
    {   // CowKit 0.39.31: the same picture from 32-bit pixels gives the same file; the three row filters are all taken (rows that
        // are steps from the left, rows like the row above, rows of noise), and a picture of 1 x 1
        std::vector<uint32_t> xrgb;
        for (size_t k = 0; k < size_t(w) * h; ++k)
            xrgb.push_back(0x55000000u | uint32_t(bgr[k * 3 + 2]) << 16 | uint32_t(bgr[k * 3 + 1]) << 8 | bgr[k * 3]);
        CHECK(yours::pngOfPixels(xrgb.data(), w, h, w) == png);
        std::vector<uint32_t> steps;
        for (unsigned y = 0; y < 40; ++y)
            for (unsigned x = 0; x < 90; ++x)
                steps.push_back(y < 10 ? (x * 2 + y * 37) * 0x010101u & 0xffffffu : y < 25 ? (x * 7919u) & 0xffffffu : (next() << 8 | next()) & 0xffffffu);
        const auto png2 = yours::pngOfPixels(steps.data(), 90, 40, 90);
        std::vector<uint32_t> back;
        CHECK(yours::pngRead(png2.data(), png2.size(), W, H, back) && W == 90 && H == 40);
        bool same2 = back.size() == steps.size();
        for (size_t k = 0; same2 && k < back.size(); ++k)
            same2 = (back[k] & 0xffffffu) == steps[k];
        CHECK(same2);
        const uint32_t one = 0x123456u;
        const auto png3 = yours::pngOfPixels(&one, 1, 1, 1);
        CHECK(yours::pngRead(png3.data(), png3.size(), W, H, back) && W == 1 && H == 1 && (back[0] & 0xffffffu) == one);
    }
    static const unsigned char small[]{
        137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82,0,0,0,24,0,0,0,24,8,3,0,0,0,215,169,205,202,0,0,3,0,80,76,84,69,0,255,0,
        16,242,37,32,229,74,48,216,111,64,203,148,80,190,185,96,177,222,112,164,3,128,151,40,144,138,77,160,125,114,176,112,151,
        192,99,188,208,86,225,224,73,6,240,60,43,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,106,205,179,74,0,0,0,16,116,82,78,83,0,128,255,255,255,255,255,255,255,255,
        255,255,255,255,255,255,146,132,146,114,0,0,1,48,73,68,65,84,120,218,37,81,9,174,229,48,12,74,12,120,201,244,254,231,29,
        252,190,26,169,85,49,155,115,206,189,55,46,227,2,254,136,98,6,160,168,115,14,226,26,77,3,132,164,32,192,192,225,53,114,
        194,195,17,52,130,96,68,66,231,6,175,116,27,55,163,148,178,80,84,3,231,158,29,231,234,223,176,120,124,230,101,194,22,54,
        45,11,95,39,232,8,89,45,197,50,35,50,101,59,255,161,162,17,111,221,215,252,151,180,214,29,64,82,36,85,105,224,94,132,71,
        204,41,99,194,106,45,99,199,96,18,80,30,111,80,24,143,157,160,44,182,73,93,89,154,89,176,196,115,241,235,182,90,86,108,
        175,196,20,142,156,41,174,208,138,113,168,170,212,164,173,153,150,170,191,237,132,45,179,154,124,245,152,102,152,239,30,
        96,203,50,90,73,199,253,234,184,82,102,75,78,232,179,45,100,41,185,7,27,227,106,89,123,212,109,169,174,172,163,221,117,
        57,21,189,218,182,255,236,111,3,12,231,219,155,32,199,49,109,144,181,114,190,37,55,235,221,196,20,70,237,135,111,119,21,
        174,204,196,230,153,170,127,22,211,235,231,184,216,101,245,52,51,103,156,111,86,75,243,157,93,133,131,216,164,12,57,118,
        118,118,215,248,2,125,65,248,141,177,159,223,79,159,225,249,15,8,122,9,251,106,238,23,226,0,0,0,0,73,69,78,68,174,66,96,
        130
    };
    CHECK(yours::pngRead(small, sizeof small, W, H, px) && W == 24 && H == 24);
    static const uint32_t want[]{0x0000ff00u, 0x8010f225u, 0xff50beb9u, 0xff908a4du};
    CHECK(px.size() == 576 && px[0] == want[0] && px[30] == want[1] && px[300] == want[2] && px[575] == want[3]);
    for (int k = 0; k < 20000; ++k) {
        std::vector<unsigned char> bad(small, small + sizeof small);
        for (int z = 0; z < 3; ++z)
            bad[next() % bad.size()] = static_cast<unsigned char>(next());
        if (k % 3 == 0)
            bad.resize(next() % bad.size());
        yours::pngRead(bad.data(), bad.size(), W, H, px);
    }
    CHECK(!yours::pngRead(small, 40, W, H, px));
    std::printf("%s\n", failures ? "FAILED" : "png_test: OK");
    return failures ? 1 : 0;
}
