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
// screen.cpp: a window's picture to the X server over its socket (CowKit 0.39.15, requested by Forrest Cowcat): only the rows and
// columns that have changed, in requests of at most 64 KB (Xming breaks the connection at large ones), and none while the server
// has not finished the one before.  xcb/screen.cpp, which this follows, has a graphics card and shared memory besides.
#include "../xcb/platform.h"
#include "../core/state.h"
#include <xcb/xcbext.h>
#include <cstdlib>
#include <cstring>
namespace yours::platform {
struct Shown {
    xcb_connection_t *c;
    xcb_screen_t *screen;
    xcb_window_t w;
    xcb_gcontext_t gc{};
    unsigned asked{};              // the request whose answer says the server is done
    std::vector<uint32_t> sent{};  // what the server's window shows, by rows
    int width{}, height{};
};
#ifdef YOURS_ON_MINE // CowKit 0.39.18: how MINE shows it: "QRhi: Vulkan on ...", "Direct3D 11 on ...", "GDI (...", "QPainter (..."
extern "C" const char *CowkitX11PresentInfo(void);
const char *screenWay() { return CowkitX11PresentInfo(); }
#ifndef _WIN32
// [patched] 0.39.21, requested by Forrest Cowcat: is the focus in an EDIT?  Then a phone's keyboard comes up (cowkit_x11.h, SetWantsText)
extern "C" int yoursWantsText(unsigned long) {
    return wantsText(GetFocus());
}
#endif
const char *shortWay() {
    static std::string s;
    s = screenWay();
    if (auto at = s.find("QRhi: "); at != s.npos) // "QRhi: Vulkan on ...", "Qt Widgets, QRhi: Vulkan on ..."
        s.erase(0, at + 6);
    s.erase(std::min({s.find(" on "), s.find(" ("), s.size()}));
    return s.c_str();
}
#else
const char *shortWay() { return "X11"; }
const char *screenWay() { return "PutImage"; }
#endif
Shown *openScreen(xcb_connection_t *c, xcb_screen_t *screen, xcb_window_t w, bool) { return new Shown{c, screen, w}; }
void closeScreen(Shown *s) {
    if (!s)
        return;
    if (s->asked)
        xcb_discard_reply(s->c, s->asked);
    if (s->gc)
        xcb_free_gc(s->c, s->gc);
    delete s;
}
void stopScreen() {}
#ifdef _WIN32
static const uint32_t *from(const Bitmap &b) { return b.px; }
#else
static const uint32_t *from(const Bitmap &b) { return b.pixels.data(); }
#endif
bool show(Shown *s, const Bitmap &b, bool whole) {
    if (!s || b.w <= 0 || b.h <= 0)
        return true;
    if (s->asked) {
        void *answer = nullptr;
        xcb_generic_error_t *error = nullptr;
        if (!xcb_poll_for_reply(s->c, s->asked, &answer, &error))
            return false;
        std::free(answer);
        std::free(error);
        s->asked = 0;
    }
    if (s->screen->root_depth != 24 && s->screen->root_depth != 32) {
        missing("X server without 24-bit colour");
        return true;
    }
#ifdef _WIN32
    GdiFlush(); // what gdi32 still holds back
#endif
    const size_t all = size_t(b.w) * size_t(b.h);
    RECT r{0, 0, b.w, b.h};
    if (!whole && s->width == b.w && s->height == b.h) {
        auto was = [&](long y) { return s->sent.data() + size_t(y) * size_t(b.w); };
        auto now = [&](long y) { return from(b) + size_t(y) * size_t(b.w); };
        auto same = [&](long y) { return !std::memcmp(was(y), now(y), size_t(b.w) * 4); };
        while (r.top < r.bottom && same(r.top))
            ++r.top;
        while (r.bottom > r.top && same(r.bottom - 1))
            --r.bottom;
        if (r.top == r.bottom)
            return true;
        LONG left = b.w, right = 0;
        for (auto y = r.top; y < r.bottom; ++y) {
            const uint32_t *p = was(y), *q = now(y);
            LONG x = 0;
            while (x < left && p[x] == q[x])
                ++x;
            left = std::min(left, x);
            x = b.w;
            while (x > right && p[x - 1] == q[x - 1])
                --x;
            right = std::max(right, x);
        }
        r.left = left;
        r.right = right;
        for (auto y = r.top; y < r.bottom; ++y)
            std::memcpy(s->sent.data() + size_t(y) * size_t(b.w) + r.left, now(y) + r.left, size_t(r.right - r.left) * 4);
    } else {
        s->sent.assign(from(b), from(b) + all);
        s->width = b.w;
        s->height = b.h;
    }
    if (!s->gc) {
        s->gc = xcb_generate_id(s->c);
        xcb_create_gc(s->c, s->gc, s->w, 0, nullptr);
    }
    const bool swap = xcb_get_setup(s->c)->image_byte_order != XCB_IMAGE_ORDER_LSB_FIRST;
    const size_t row = size_t(r.right - r.left), most = std::max<size_t>(16000, row);
    const int rows = int(most / row);
    std::vector<uint32_t> piece;
    for (int y = r.top; y < r.bottom; y += rows) {
        const int n = std::min(rows, int(r.bottom) - y);
        piece.clear();
        for (int k = y; k < y + n; ++k) {
            auto from = s->sent.data() + size_t(k) * size_t(b.w) + r.left;
            piece.insert(piece.end(), from, from + row);
        }
        if (swap)
            for (auto &v : piece)
                v = v >> 24 | (v >> 8 & 0xff00) | (v << 8 & 0xff0000) | v << 24;
        xcb_put_image(s->c, XCB_IMAGE_FORMAT_Z_PIXMAP, s->w, s->gc, uint16_t(row), uint16_t(n), int16_t(r.left), int16_t(y), 0,
                      s->screen->root_depth, uint32_t(piece.size() * 4), reinterpret_cast<const uint8_t *>(piece.data()));
    }
    s->asked = xcb_get_input_focus(s->c).sequence;
    xcb_flush(s->c);
    return true;
}
} // namespace yours::platform
