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
// gdi.cpp: device contexts of windows on Windows' own gdi32 (CowKit 0.39.15, requested by Forrest Cowcat).  A DC of a window is
// a memory DC on the picture of its top-level window: moved to where the window is, and clipped to what of it can be seen.
// The clip is the DC's meta region, which the program's own SelectClipRgn does not touch.
#include "surface.h"
using namespace yours;
namespace {
struct Open {
    HWND h;
    Surface image;
    HBITMAP view;
    HGDIOBJ before;
    POINT base;
};
std::map<HDC, Open> open;
// gdi32's own: the ones below, which count from the window's corner, stand in front of them
template <class F> F gdi(const char *name) {
    static const auto dll = GetModuleHandleW(L"gdi32.dll");
    return reinterpret_cast<F>(reinterpret_cast<void *>(GetProcAddress(dll, name)));
}
const auto ownClip = gdi<int (*)(HDC, HRGN, int)>("ExtSelectClipRgn");
const auto ownSetOrigin = gdi<BOOL (*)(HDC, int, int, POINT *)>("SetViewportOrgEx");
const auto ownOrigin = gdi<BOOL (*)(HDC, POINT *)>("GetViewportOrgEx");
const auto ownGetClip = gdi<int (*)(HDC, HRGN)>("GetClipRgn");
HBITMAP section(int w, int h, HANDLE memory, uint32_t **px) {
    BITMAPINFO i{};
    i.bmiHeader.biSize = sizeof i.bmiHeader;
    i.bmiHeader.biWidth = w;
    i.bmiHeader.biHeight = -h;
    i.bmiHeader.biPlanes = 1;
    i.bmiHeader.biBitCount = 32;
    i.bmiHeader.biCompression = BI_RGB;
    void *p = nullptr;
    auto b = CreateDIBSection(nullptr, &i, DIB_RGB_COLORS, &p, memory, 0);
    if (px)
        *px = static_cast<uint32_t *>(p);
    return b;
}
} // namespace
void Bitmap::clear() {
    for (auto b : spare)
        DeleteObject(b);
    spare.clear();
    if (whole)
        DeleteObject(whole);
    if (memory)
        CloseHandle(memory);
    whole = nullptr;
    memory = nullptr;
    px = nullptr;
    w = h = 0;
}
bool Bitmap::resize(int x, int y) {
    if (x <= 0 || y <= 0 || x > 32768 || y > 32768 || uint64_t(x) * uint64_t(y) > 67108864)
        return false;
    if (x == w && y == h)
        return true;
    clear();
    const uint64_t bytes = uint64_t(x) * uint64_t(y) * 4;
    memory = CreateFileMappingW(HANDLE(intptr_t(-1)), nullptr, 4 /* PAGE_READWRITE */, DWORD(bytes >> 32), DWORD(bytes), nullptr);
    if (!memory || !(whole = section(x, y, memory, &px)) || !px) {
        clear();
        return false;
    }
    w = x;
    h = y;
    return true;
}
HBITMAP Bitmap::view(uint32_t **pixels) {
    if (spare.empty() || pixels)
        return section(w, h, memory, pixels);
    auto b = spare.back();
    spare.pop_back();
    return b;
}
// A new size is a new picture: a DC that is open on the old one keeps that
Surface yours::screen(HWND h) {
    auto w = get(GetAncestor(h, GA_ROOT));
    if (!w)
        return {};
    const int x = w->area.right - w->area.left, y = w->area.bottom - w->area.top;
    if (!w->surface || w->surface->w != x || w->surface->h != y) {
        auto s = std::make_shared<Bitmap>();
        if (!s->resize(x, y))
            return {};
        w->surface = s;
    }
    return w->surface;
}
static HDC acquireDC(HWND h, bool frame, const RECT *part) {
    auto w = get(h);
    auto image = w ? screen(h) : nullptr;
    if (!image)
        return nullptr;
    POINT p{};
    ClientToScreen(h, &p);
    auto root = GetAncestor(h, GA_ROOT);
    ScreenToClient(root, &p);
    p.y += inset(root);
    RECT all{};
    GetWindowRect(root, &all);
    auto seen = CreateRectRgn(0, 0, image->w, image->h), one = CreateRectRgn(0, 0, 0, 0);
    auto with = [&](RECT r, int how) {
        SetRectRgn(one, r.left - all.left, r.top - all.top, r.right - all.left, r.bottom - all.top);
        CombineRgn(seen, seen, one, how);
    };
    for (auto a = w; a; a = get(a->parent)) {
        RECT r{};
        GetWindowRect(a->id, &r);
        if (!frame || a != w) {
            RECT client{};
            GetClientRect(a->id, &client);
            r.top += inset(a->id);
            r.right = r.left + client.right;
            r.bottom = r.top + client.bottom;
        }
        with(r, RGN_AND);
        auto skip = [&](HWND k) {
            if (IsWindowVisible(k)) {
                RECT q{};
                GetWindowRect(k, &q);
                with(q, RGN_DIFF);
            }
        };
        if (!frame && a == w && (a->style & WS_CLIPCHILDREN))
            for (auto k : a->children)
                skip(k);
        if (a->parent && (a->style & WS_CLIPSIBLINGS))
            for (auto k : get(a->parent)->children) {
                if (k == a->id)
                    break;
                skip(k);
            }
    }
    if (part) {
        SetRectRgn(one, part->left + p.x, part->top + p.y, part->right + p.x, part->bottom + p.y);
        CombineRgn(seen, seen, one, RGN_AND);
    }
    auto dc = CreateCompatibleDC(nullptr);
    auto view = dc ? image->view() : nullptr;
    if (view) {
        open[dc] = {h, image, view, SelectObject(dc, view), p};
        ownClip(dc, seen, RGN_COPY);
        SetMetaRgn(dc);
        ownSetOrigin(dc, p.x, p.y, nullptr);
    } else if (dc) {
        DeleteDC(dc);
        dc = nullptr;
    }
    DeleteObject(seen);
    DeleteObject(one);
    return dc;
}
// The screen's: Windows' own, to measure with and to make bitmaps for
HDC GetDC(HWND h) { return h ? acquireDC(h, false, nullptr) : CreateDCW(L"DISPLAY", nullptr, nullptr, nullptr); }
HDC GetWindowDC(HWND h) { return h ? acquireDC(h, true, nullptr) : nullptr; }
HDC yours::frameDC(HWND h) { return acquireDC(h, true, nullptr); }
int ReleaseDC(HWND h, HDC dc) {
    if (!h)
        return DeleteDC(dc);
    auto i = open.find(dc);
    if (i == open.end() || i->second.h != h)
        return 0;
    SelectObject(dc, i->second.before);
    DeleteDC(dc);
    if (auto &s = *i->second.image; s.spare.size() < 4)
        s.spare.push_back(i->second.view);
    else
        DeleteObject(i->second.view);
    open.erase(i);
    if (get(h))
        platform::present(GetAncestor(h, GA_ROOT));
    return 1;
}
HWND WindowFromDC(HDC dc) {
    auto i = open.find(dc);
    return i == open.end() ? nullptr : i->second.h;
}
HDC yours::platform::paint(HWND h, RECT r) { return acquireDC(h, false, &r); }
void yours::platform::finish(HWND h, HDC dc) { ReleaseDC(h, dc); }
bool yours::updateRegion(HRGN r, RECT bounds, RECT hole) {
    if (!SetRectRgn(r, bounds.left, bounds.top, bounds.right, bounds.bottom))
        return false;
    if (!empty(hole)) {
        auto h = CreateRectRgn(hole.left, hole.top, hole.right, hole.bottom);
        CombineRgn(r, r, h, RGN_DIFF);
        DeleteObject(h);
    }
    return true;
}
// A window's DC begins at the window's corner, also where Windows counts in the device's pixels
int ExtSelectClipRgn(HDC dc, HRGN r, int how) {
    auto i = open.find(dc);
    if (i == open.end() || !r)
        return ownClip(dc, r, how);
    auto moved = CreateRectRgn(0, 0, 0, 0);
    CombineRgn(moved, r, nullptr, 5 /* RGN_COPY */);
    OffsetRgn(moved, i->second.base.x, i->second.base.y);
    const int result = ownClip(dc, moved, how);
    DeleteObject(moved);
    return result;
}
int SelectClipRgn(HDC dc, HRGN r) { return ExtSelectClipRgn(dc, r, RGN_COPY); }
extern "C" int GetClipRgn(HDC dc, HRGN r) {
    const int result = ownGetClip(dc, r);
    if (auto i = open.find(dc); result == 1 && i != open.end())
        OffsetRgn(r, -i->second.base.x, -i->second.base.y);
    return result;
}
BOOL SetViewportOrgEx(HDC dc, int x, int y, POINT *old) {
    auto i = open.find(dc);
    const POINT base = i == open.end() ? POINT{} : i->second.base;
    const BOOL ok = ownSetOrigin(dc, x + base.x, y + base.y, old);
    if (ok && old)
        *old = {old->x - base.x, old->y - base.y};
    return ok;
}
BOOL GetViewportOrgEx(HDC dc, POINT *p) {
    auto i = open.find(dc);
    const BOOL ok = ownOrigin(dc, p);
    if (ok && p && i != open.end())
        *p = {p->x - i->second.base.x, p->y - i->second.base.y};
    return ok;
}
