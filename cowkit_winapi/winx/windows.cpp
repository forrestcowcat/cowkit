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
// windows.cpp: what YOURS' windows need of the system, asked of Windows itself (CowKit 0.39.15, requested by Forrest Cowcat):
// resources, icons, cursors, emoji.  And the socket of the X server as something to wait for.
#include "../include/yours.h"
#include "../kernel32/resources.h"
#include "../user32/controls.h"
#include "../xcb/platform.h"
#include <cstring>
#include <cwctype>
namespace yours {
FARPROC windowsOwn(const char *name) {
    static const auto user = GetModuleHandleW(L"user32.dll");
    return user ? GetProcAddress(user, name) : nullptr;
}
HFONT systemFont() {
    static HFONT font = [] {
        NONCLIENTMETRICSW n{};
        n.cbSize = sizeof n;
        return SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof n, &n, 0) ? CreateFontIndirectW(&n.lfMenuFont) : HFONT(nullptr);
    }();
    return font;
}
const Resource *resource(HMODULE m, LPCWSTR name, LPCWSTR type) {
    auto r = FindResourceW(m, name, type);
    auto g = r ? LoadResource(m, r) : nullptr;
    auto p = g ? LockResource(g) : nullptr;
    if (!p)
        return nullptr;
    static std::map<const void *, Resource> all; // they stay where they are as long as the module
    auto &one = all[p];
    one.data = static_cast<const unsigned char *>(p);
    one.size = SizeofResource(m, r);
    one.name = IS_INTRESOURCE(name) ? L"#" + std::to_wstring(uintptr_t(name)) : name;
    one.type = IS_INTRESOURCE(type) ? L"#" + std::to_wstring(uintptr_t(type)) : type;
    return &one;
}
int wordOrder(const wchar_t *a, size_t n, const wchar_t *b, size_t m, bool same) {
    return CompareStringW(0x400 /* the user's */, same ? 1 /* NORM_IGNORECASE */ : 0, a, int(n), b, int(m)) - 2;
}
// Texts of the functions with an A: in the system's own code page
std::wstring wideName(const std::string &s) {
    std::wstring to(s.size(), L'\0');
    if (!s.empty())
        to.resize(size_t(MultiByteToWideChar(0, 0, s.data(), int(s.size()), &to[0], int(to.size()))));
    return to;
}
// WSAAsyncSelect is Windows' own and wants a window of Windows' own: NOT PORTED YET.  Programs use WSAEventSelect
std::vector<int> socketFds() { return {}; }
int socketWait() { return -1; }
void postSockets() {}
static bool pixels(HBITMAP b, int &w, int &h, std::vector<uint32_t> &px) {
    BITMAP s{};
    if (!b || !GetObjectW(b, sizeof s, &s) || s.bmWidth <= 0 || s.bmHeight <= 0)
        return false;
    w = s.bmWidth;
    h = s.bmHeight;
    px.assign(size_t(w) * size_t(h), 0);
    BITMAPINFO i{};
    i.bmiHeader.biSize = sizeof i.bmiHeader;
    i.bmiHeader.biWidth = w;
    i.bmiHeader.biHeight = -h;
    i.bmiHeader.biPlanes = 1;
    i.bmiHeader.biBitCount = 32;
    auto dc = CreateCompatibleDC(nullptr);
    const bool ok = GetDIBits(dc, b, 0, UINT(h), px.data(), &i, 0) == h;
    DeleteDC(dc);
    return ok;
}
struct Picture {
    int w = 0, h = 0, x = 0, y = 0;
    std::vector<uint32_t> px; // 0xAARRGGBB
};
static const Picture *pictureOf(HICON icon) {
    static std::map<HICON, Picture> all;
    if (auto i = all.find(icon); i != all.end())
        return &i->second;
    YoursIconInfo info{};
    if (!GetIconInfo(icon, &info))
        return nullptr;
    Picture p;
    std::vector<uint32_t> mask;
    int mw = 0, mh = 0;
    bool ok = pixels(info.mask, mw, mh, mask);
    if (ok && info.colour) {
        ok = pixels(info.colour, p.w, p.h, p.px) && p.w == mw && p.h == mh;
        if (ok && std::none_of(p.px.begin(), p.px.end(), [](uint32_t v) { return v >> 24; }))
            for (size_t k = 0; k < p.px.size(); ++k)
                p.px[k] = mask[k] & 0xffffff ? 0 : p.px[k] | 0xff000000u;
    } else if (ok) { // of one colour: two masks, one under the other; what would invert is black
        p.w = mw;
        p.h = mh / 2;
        const size_t half = size_t(p.w) * size_t(p.h);
        p.px.resize(half);
        for (size_t k = 0; k < half; ++k) {
            const bool both = mask[k] & 0xffffff, either = mask[k + half] & 0xffffff;
            p.px[k] = both ? either ? 0xff000000u : 0 : either ? 0xffffffffu : 0xff000000u;
        }
    }
    DeleteObject(info.mask);
    if (info.colour)
        DeleteObject(info.colour);
    if (!ok)
        return nullptr;
    p.x = int(info.x);
    p.y = int(info.y);
    return &(all[icon] = std::move(p));
}
bool iconPixels(HICON icon, int &w, int &h, const uint32_t *&argb) {
    auto p = pictureOf(icon);
    if (!p)
        return false;
    w = p->w;
    h = p->h;
    argb = p->px.data();
    return true;
}
void drawIcon(HDC dc, int x, int y, HICON icon) { DrawIconEx(dc, x, y, icon, 0, 0, 0, nullptr, 3 /* DI_NORMAL */); }
// Windows' cursor as the X server's of the same meaning; one of the program's own as its picture in black and white
int cursorId(HCURSOR c) {
    if (!c)
        return 0;
    static std::map<HCURSOR, int> known;
    if (known.empty())
        for (int id : {32512, 32513, 32514, 32515, 32516, 32642, 32643, 32644, 32645, 32646, 32648, 32649, 32650, 32651})
            known[LoadCursorW(nullptr, MAKEINTRESOURCEW(id))] = id;
    if (auto i = known.find(c); i != known.end())
        return i->second;
    auto p = pictureOf(c);
    if (!p)
        return known[c] = 32512;
    const size_t row = size_t(p->w + 7) / 8;
    std::vector<unsigned char> seen(row * size_t(p->h)), white(row * size_t(p->h));
    for (int y = 0; y < p->h; ++y)
        for (int x = 0; x < p->w; ++x) {
            const auto v = p->px[size_t(y) * size_t(p->w) + size_t(x)];
            const auto bit = static_cast<unsigned char>(0x80 >> (x % 8));
            if (v >> 24 > 127) {
                seen[size_t(y) * row + size_t(x / 8)] |= bit;
                if ((v >> 16 & 255) + (v >> 8 & 255) + (v & 255) > 384)
                    white[size_t(y) * row + size_t(x / 8)] |= bit;
            }
        }
    static int serial = 0x20000;
    platform::makeCursor(++serial, p->x, p->y, p->w, p->h, seen, white);
    return known[c] = serial;
}
} // namespace yours
namespace yours::platform {
void closeFonts() {}
std::string utf8(const std::wstring &s) {
    if (s.empty())
        return {};
    std::string to(s.size() * 3, '\0');
    to.resize(size_t(WideCharToMultiByte(65001, 0, s.data(), int(s.size()), &to[0], int(to.size()), nullptr, nullptr)));
    return to;
}
} // namespace yours::platform
// The clipboard is Windows' own (VcXsrv and Xming keep the X server's the same).  Its owner has to be one of Windows' own windows
namespace yours::platform {
bool clipboardEvent(const xcb_generic_event_t *) { return false; }
void closeClipboard() {}
} // namespace yours::platform
extern "C" BOOL OpenClipboard(HWND) {
    using Make = HWND (*)(DWORD, LPCWSTR, LPCWSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
    static const auto make = yours::windowsOwn<Make>("CreateWindowExW");
    static const auto own = yours::windowsOwn<BOOL (*)(HWND)>("OpenClipboard");
    static const HWND holder = make ? make(0, L"STATIC", L"YOURS", 0, 0, 0, 0, 0, HWND(intptr_t(-3)), nullptr, nullptr, nullptr) : nullptr;
    return own && own(holder);
}
