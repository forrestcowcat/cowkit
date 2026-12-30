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
// surface.h: a top-level window's picture when YOURS is built on Windows (CowKit 0.39.15, requested by Forrest Cowcat
// 2026-12-29: "Win32 GUI on an X server, on Windows").  In place of core/drawing.h's Bitmap: the pixels stand in memory that
// several of Windows' own bitmaps can look at, one for each device context that is open on the window -- Windows selects a
// bitmap into one DC only.  Windows' own gdi32 draws.
#pragma once
#include "../core/state.h"
#include "more.h"
namespace yours {
struct Bitmap {
    int w = 0, h = 0;
    uint32_t *px = nullptr;
    HANDLE memory{};
    HBITMAP whole{};           // the view `px` belongs to; never selected
    std::vector<HBITMAP> spare; // views nobody has selected
    Bitmap() = default;
    Bitmap(const Bitmap &) = delete;
    Bitmap &operator=(const Bitmap &) = delete;
    ~Bitmap() { clear(); }
    bool resize(int x, int y); // all of it 0 when the size is another one
    HBITMAP view(uint32_t **pixels = nullptr);
    void clear();
};
using Surface = std::shared_ptr<Bitmap>;
Surface screen(HWND);
namespace platform {
void present(HWND);
void boot();
void shutdown();
} // namespace platform
} // namespace yours
