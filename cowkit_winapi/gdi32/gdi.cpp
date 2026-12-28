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
#include "../core/drawing.h"
#include "pen.h"
#include <cstring>
#include <cwchar>
#include <utility>
using namespace yours;
namespace {
enum Kind { Pen, Brush, Font, Image, Region };
struct Object {
    Kind kind;
    int stock = -1;
    COLORREF color{};
    int width = 1;
    Stroke stroke{};      // CowKit 0.39.12: a pen with ends, corners or dashes
    bool special = false; // ... it has some
    bool mono = false;    // CowKit 0.39.12: a bitmap of one bit: its pixels are black or white
    LOGFONTW font{};
    Surface bitmap{};
    Clip region{};
    RECT hole{};
};
using Obj = std::shared_ptr<Object>;
std::map<HGDIOBJ, Obj> objects;
std::map<int, HGDIOBJ> stocks;
uintptr_t serial = 0x100000;
HGDIOBJ make(Kind kind) {
    auto id = HGDIOBJ(++serial);
    auto obj = std::make_shared<Object>();
    obj->kind = kind;
    objects[id] = obj;
    return id;
}
Obj find(HGDIOBJ id) {
    auto i = objects.find(id);
    return i == objects.end() ? nullptr : i->second;
}
struct State {
    Draw d;
    POINT at{};
    COLORREF dcPen = 0, dcBrush = 0xffffff;
    HGDIOBJ selected[4] = {GetStockObject(BLACK_PEN), GetStockObject(WHITE_BRUSH),
                           GetStockObject(SYSTEM_FONT), nullptr};
};
struct Context : State {
    POINT base{};
    HWND h{};
    HGDIOBJ initial{};
    std::vector<State> stack;
};
std::map<HDC, Context> dcs;
Context *dc(HDC h) {
    auto i = dcs.find(h);
    return i == dcs.end() ? nullptr : &i->second;
}
HBITMAP bitmap(int x, int y, bool bottom) {
    auto b = std::make_shared<Bitmap>();
    if (!b->resize(x, y))
        return nullptr;
    b->bottom = bottom;
    auto id = make(Image);
    find(id)->bitmap = b;
    return HBITMAP(id);
}
RECT offset(RECT r, POINT p) { return {r.left + p.x, r.top + p.y, r.right + p.x, r.bottom + p.y}; }
bool run(HDC h, Command &cmd) {
    auto c = dc(h);
    if (!c)
        return false;
    auto &d = c->d;
    auto p = find(c->selected[Pen]), b = find(c->selected[Brush]), f = find(c->selected[Font]);
    if (!p || !b || !f)
        return false;
    d.ink = p->stock == DC_PEN ? c->dcPen : p->color;
    d.width = p->width;
    d.pen = p->stock != NULL_PEN;
    d.fill = b->stock == DC_BRUSH ? c->dcBrush : b->color;
    d.brush = b->stock != NULL_BRUSH;
    d.font = f->font;
    return platform::draw(d, cmd);
}
bool go(HDC h, Command cmd) { return run(h, cmd); }
int clip(HDC h, Clip a) {
    auto c = dc(h);
    if (!c)
        return 0;
    a.box = offset(a.box, c->d.origin);
    c->d.clip.push_back(a);
    return empty(a.box) && !a.exclude ? NULLREGION : a.exclude || a.rx ? COMPLEXREGION : SIMPLEREGION;
}
bool selected(HGDIOBJ o) {
    for (auto &pair : dcs) {
        auto test = [&](const State &s) {
            for (auto i : s.selected)
                if (i == o)
                    return true;
            return false;
        };
        if (test(pair.second))
            return true;
        for (auto &s : pair.second.stack)
            if (test(s))
                return true;
    }
    return false;
}
} // namespace
Surface yours::screen(HWND h) {
    auto w = get(GetAncestor(h, GA_ROOT));
    if (!w)
        return {};
    if (!w->surface)
        w->surface = std::make_shared<Bitmap>();
    auto r = w->area;
    if (!w->surface->resize(r.right-r.left, r.bottom-r.top))
        return {};
    return w->surface;
}
static HDC acquireDC(HWND h, bool frame) {
    auto w = get(h);
    if (!w) {
        missing("desktop DC");
        return nullptr;
    }
    auto image = screen(h);
    if (!image)
        return nullptr;
    auto id = HDC(++serial);
    auto &c = dcs[id];
    c.h = h;
    c.d.image = image;
    POINT p{};
    ClientToScreen(h, &p);
    auto root = GetAncestor(h, GA_ROOT);
    ScreenToClient(root, &p);
    p.y+=inset(root);
    c.base = c.d.origin = p;
    for (auto a = w; a; a = get(a->parent)) {
        RECT r{};
        GetWindowRect(a->id, &r);
        if (!frame || a != w) {
            RECT client{};
            GetClientRect(a->id,&client);
            r.top+=inset(a->id);
            r.right = r.left + client.right;
            r.bottom = r.top + client.bottom;
        }
        RECT t{};
        GetWindowRect(root, &t);
        c.d.bounds.push_back({offset(r, {-t.left, -t.top})});
        auto skip = [&](HWND k) {
            if (IsWindowVisible(k)) {
                RECT q{};
                GetWindowRect(k, &q);
                c.d.bounds.push_back({offset(q, {-t.left, -t.top}), 0, 0, true});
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
    return id;
}
// The screen's: to measure with and to make bitmaps for; nothing can be drawn on it
HDC GetDC(HWND h) { return h ? acquireDC(h,false) : CreateCompatibleDC(nullptr); }
HDC GetWindowDC(HWND h) { return h ? acquireDC(h,true) : nullptr; }
HDC yours::frameDC(HWND h) { return acquireDC(h,true); }
int ReleaseDC(HWND w, HDC h) {
    if (!w)
        return DeleteDC(h);
    if (!dc(h) || !w || dc(h)->h != w)
        return 0;
    dcs.erase(h);
    if (get(w))
        platform::present(GetAncestor(w, GA_ROOT));
    return 1;
}
HDC yours::platform::paint(HWND w, RECT r) {
    auto h = GetDC(w);
    if (auto c = dc(h))
        c->d.bounds.push_back({offset(r, c->d.origin)});
    return h;
}
void yours::platform::finish(HWND w, HDC h) { ReleaseDC(w, h); }
HDC CreateCompatibleDC(HDC ref) {
    if (ref && !dc(ref))
        return nullptr;
    auto h = HDC(++serial);
    auto &c = dcs[h];
    c.initial = c.selected[Image] = bitmap(1, 1, false);
    c.d.image = find(c.initial)->bitmap;
    return h;
}
BOOL DeleteDC(HDC h) {
    auto c = dc(h);
    if (!c || c->h)
        return 0;
    objects.erase(c->initial);
    dcs.erase(h);
    return 1;
}
HBITMAP CreateCompatibleBitmap(HDC h, int w, int y) { return dc(h) ? bitmap(w, y, false) : nullptr; }
HBITMAP CreateBitmap(int w, int h, UINT planes, UINT bits, const void *data) {
    if (planes == 1 && bits == 1) { // 0 is black, 1 white; each row begins at a WORD (0.39.12)
        auto b = bitmap(w, h, false);
        if (b) {
            find(b)->mono = true;
            const auto row = size_t((w + 15) / 16 * 2);
            auto &px = find(b)->bitmap->pixels;
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x) {
                    const bool one = data && (static_cast<const BYTE *>(data)[size_t(y) * row + size_t(x / 8)] >> (7 - x % 8) & 1);
                    px[size_t(y) * size_t(w) + size_t(x)] = one ? 0xffffffffu : 0xff000000u;
                }
        }
        return b;
    }
    if (planes != 1 || bits != 32) {
        missing("CreateBitmap other than 1 or 32 bpp");
        return nullptr;
    }
    auto b = bitmap(w, h, true);
    if (b && data)
        std::memcpy(find(b)->bitmap->pixels.data(), data, size_t(w) * h * 4);
    return b;
}
HBITMAP CreateDIBSection(HDC h, const BITMAPINFO *i, UINT use, void **p, HANDLE file, DWORD off) {
    if (p)
        *p = nullptr;
    if (!i || !p || (h && !dc(h)))
        return nullptr;
    auto a = i->bmiHeader;
    if (a.biSize < sizeof a || a.biCompression != BI_RGB || a.biBitCount != 32 || a.biPlanes != 1 || file ||
        use || off || a.biHeight < -32768) {
        missing("DIB: only anonymous 32-bit BI_RGB");
        return nullptr;
    }
    auto b = bitmap(a.biWidth, std::abs(a.biHeight), a.biHeight > 0);
    if (b)
        *p = find(b)->bitmap->pixels.data();
    return b;
}
HBRUSH CreateSolidBrush(COLORREF col) {
    auto o = make(Brush);
    find(o)->color = col;
    return HBRUSH(o);
}
static HPEN penOf(COLORREF col, int width, DWORD cap, DWORD join, std::vector<int> dash, bool special) {
    auto o = make(Pen);
    auto p = find(o);
    p->color = col;
    p->width = std::max(1, width);
    p->special = special;
    p->stroke = {p->width, cap, join, std::move(dash)};
    return HPEN(o);
}
static std::vector<int> dashes(DWORD style, int unit) { // CowKit 0.39.12
    std::vector<int> d;
    switch (style) {
    case PS_DASH: d = {3, 1}; break;
    case PS_DOT: d = {1, 1}; break;
    case PS_DASHDOT: d = {3, 1, 1, 1}; break;
    case PS_DASHDOTDOT: d = {3, 1, 1, 1, 1, 1}; break;
    default: break;
    }
    for (auto &i : d)
        i *= unit;
    return d;
}
HPEN CreatePen(int style, int width, COLORREF col) {
    if (style == PS_NULL) {
        auto p = make(Pen);
        find(p)->stock = NULL_PEN;
        return HPEN(p);
    }
    if (width < 0 || (style != PS_SOLID && style != PS_INSIDEFRAME && (style < PS_DASH || style > PS_DASHDOTDOT))) {
        missing("pen style");
        return nullptr;
    }
    // Windows' dashes are for pens of one pixel; a wider one is solid
    auto dash = width <= 1 ? dashes(DWORD(style), 3) : std::vector<int>{};
    const bool special = !dash.empty();
    return penOf(col, width, PS_ENDCAP_ROUND, PS_JOIN_ROUND, std::move(dash), special);
}
HPEN ExtCreatePen(DWORD s, DWORD w, const LOGBRUSH *b, DWORD n, const DWORD *own) {
    const DWORD style = s & PS_STYLE_MASK, cap = s & PS_ENDCAP_MASK, join = s & PS_JOIN_MASK;
    if (style == PS_NULL)
        return CreatePen(PS_NULL, 1, 0);
    if (!b || b->lbStyle != BS_SOLID || w > 32767 || (style > PS_DASHDOTDOT && style != PS_INSIDEFRAME && style != PS_USERSTYLE) ||
        (style == PS_USERSTYLE) != (n != 0) || (n && !own) || n > 16) {
        missing("ExtCreatePen: a pattern, or dashes with no lengths");
        return nullptr;
    }
    const bool geometric = (s & PS_GEOMETRIC) != 0;
    const int width = geometric ? std::max(1, int(w)) : 1;
    // a geometric pen's dashes are in units of its width, the program's own lengths as they are; a cosmetic one's in threes
    auto dash = dashes(style, geometric ? width : 3);
    for (DWORD i = 0; i < n; ++i)
        dash.push_back(std::max(1, int(std::min<DWORD>(own[i], 32767)) * (geometric ? 1 : 3)));
    if (dash.size() & 1)
        dash.insert(dash.end(), dash.begin(), dash.begin() + std::ptrdiff_t(dash.size()));
    const bool special = !dash.empty() || width > 1;
    return penOf(b->lbColor, width, cap, join, std::move(dash), special);
}
HGDIOBJ GetStockObject(int n) {
    if (stocks.count(n))
        return stocks.at(n);
    Kind k;
    switch (n) {
    case BLACK_PEN:
    case WHITE_PEN:
    case NULL_PEN:
    case DC_PEN:
        k = Pen;
        break;
    case WHITE_BRUSH:
    case BLACK_BRUSH:
    case NULL_BRUSH:
    case DC_BRUSH:
        k = Brush;
        break;
    case ANSI_FIXED_FONT:
    case SYSTEM_FONT:
    case DEFAULT_GUI_FONT:
        k = Font;
        break;
    default:
        missing("stock object");
        return nullptr;
    }
    auto o = make(k);
    auto a = find(o);
    a->stock = n;
    if (n == ANSI_FIXED_FONT)
        std::wcscpy(a->font.lfFaceName, L"Courier New");
    a->color = (n == WHITE_PEN || n == WHITE_BRUSH) ? 0xffffff : 0;
    return stocks[n] = o;
}
HGDIOBJ SelectObject(HDC h, HGDIOBJ o) {
    auto c = dc(h);
    auto a = find(o);
    if (!c || !a)
        return nullptr;
    auto k = a->kind;
    if (k == Region)
        return HGDIOBJ(intptr_t(SelectClipRgn(h, HRGN(o))));
    if (k == Image) {
        if (c->h)
            return nullptr;
        for (auto &pair : dcs)
            if (pair.first != h && pair.second.selected[Image] == o)
                return nullptr;
        c->d.image = a->bitmap;
    }
    return std::exchange(c->selected[k], o);
}
BOOL DeleteObject(HGDIOBJ o) {
    auto a = find(o);
    if (!a)
        return 0;
    if (a->stock != -1)
        return TRUE;
    if (selected(o))
        return FALSE;
    objects.erase(o);
    return TRUE;
}
int GetObjectW(HGDIOBJ o, int n, void *p) {
    auto a = find(o);
    if (!a)
        return 0;
    if (a->kind == Font) {
        if (!p)
            return sizeof(LOGFONTW);
        auto f = a->font;
        if (a->stock >= 0) { // its size as a number; the name stays empty: what the system has for its own texts
            TEXTMETRICW t{};
            SIZE z{};
            if (platform::metrics(f, L"x", &z, &t))
                f.lfHeight = -(t.tmHeight - t.tmInternalLeading);
            f.lfWeight = FW_NORMAL;
            f.lfCharSet = DEFAULT_CHARSET;
        }
        std::memcpy(p, &f, size_t(std::clamp(n, 0, int(sizeof(LOGFONTW)))));
        return std::clamp(n, 0, int(sizeof(LOGFONTW)));
    }
    if (a->kind != Image) {
        missing("GetObjectW non-bitmap");
        return 0;
    }
    auto b = a->bitmap;
    if (!p)
        return sizeof(BITMAP);
    if (n < int(sizeof(BITMAP)))
        return 0;
    if (n >= int(sizeof(DIBSECTION))) { // CowKit 0.39.10
        DIBSECTION s{};
        s.dsBm = {0, b->w, b->h, b->w * 4, 1, 32, b->pixels.data()};
        s.dsBmih.biSize = sizeof s.dsBmih;
        s.dsBmih.biWidth = b->w;
        s.dsBmih.biHeight = b->bottom ? b->h : -b->h;
        s.dsBmih.biPlanes = 1;
        s.dsBmih.biBitCount = 32;
        s.dsBmih.biSizeImage = DWORD(b->w) * DWORD(b->h) * 4;
        *static_cast<DIBSECTION *>(p) = s;
        return sizeof s;
    }
    if (a->mono)
        *static_cast<BITMAP *>(p) = {0, b->w, b->h, (b->w + 15) / 16 * 2, 1, 1, nullptr};
    else
        *static_cast<BITMAP *>(p) = {0, b->w, b->h, b->w * 4, 1, 32, b->pixels.data()};
    return sizeof(BITMAP);
}
int SaveDC(HDC h) {
    auto c = dc(h);
    if (!c)
        return 0;
    c->stack.push_back(*c);
    return int(c->stack.size());
}
BOOL RestoreDC(HDC h, int n) {
    auto c = dc(h);
    if (!c || !n)
        return 0;
    int size = int(c->stack.size());
    int i = n < 0 ? size + n : n - 1;
    if (i < 0 || i >= size)
        return 0;
    static_cast<State &>(*c) = c->stack[i];
    c->stack.resize(i);
    return 1;
}
#define SETTER(T, name, field, fail)                                                                         \
    T name(HDC h, T v) {                                                                                     \
        auto c = dc(h);                                                                                      \
        return c ? std::exchange(c->field, v) : T(fail);                                                     \
    }
SETTER(COLORREF, SetTextColor, d.text, CLR_INVALID)
SETTER(COLORREF, SetBkColor, d.bg, CLR_INVALID)
SETTER(COLORREF, SetDCPenColor, dcPen, CLR_INVALID)
SETTER(COLORREF, SetDCBrushColor, dcBrush, CLR_INVALID)
SETTER(UINT, SetTextAlign, d.align, ~0u)
int SetROP2(HDC h, int v) {
    if (v != R2_XORPEN && v != R2_COPYPEN) {
        missing("ROP2 mode");
        return 0;
    }
    auto c = dc(h);
    return c ? std::exchange(c->d.rop, v) : 0;
}
int SetBkMode(HDC h, int v) {
    auto c = dc(h);
    return c && (v == 1 || v == 2) ? std::exchange(c->d.mode, v) : 0;
}
BOOL MoveToEx(HDC h, int x, int y, POINT *p) {
    auto c = dc(h);
    if (!c)
        return 0;
    if (p)
        *p = c->at;
    c->at = {x, y};
    return 1;
}
// A special pen's line (CowKit 0.39.12): gdi32/pen.cpp
static bool special(HDC h, const POINT *p, int n) {
    auto c = dc(h);
    auto pen = c ? find(c->selected[Pen]) : nullptr;
    return pen && pen->special && strokeLines(h, pen->stroke, p, n, pen->color);
}
bool yours::span(HDC h, RECT r, COLORREF col) {
    Command c{Op::Fill, r};
    c.color = col;
    return run(h, c);
}
bool yours::thin(HDC h, RECT r) { return go(h, {Op::Line, r}); }
BOOL LineTo(HDC h, int x, int y) {
    POINT p{};
    if (!MoveToEx(h, x, y, &p))
        return FALSE;
    const POINT both[]{p, {x, y}};
    return pathLine(h, p, {x, y}) || special(h, both, 2) || go(h, {Op::Line, {p.x, p.y, x, y}});
}
BOOL Polyline(HDC h, const POINT *p, int n) {
    if (!p || n < 2)
        return 0;
    if (special(h, p, n))
        return 1;
    for (int i = 1; i < n; i++)
        if (!go(h, {Op::Line, {p[i - 1].x, p[i - 1].y, p[i].x, p[i].y}}))
            return 0;
    return 1;
}
BOOL Ellipse(HDC h, int x, int y, int r, int b) { return go(h, {Op::Oval, {x, y, r, b}}); }
BOOL Rectangle(HDC h, int x, int y, int r, int b) { return go(h, {Op::Box, {x, y, r, b}}); }
BOOL RoundRect(HDC h, int x, int y, int r, int b, int a, int c) {
    return go(h, {Op::Round, {x, y, r, b}, a, c});
}
static int fill(HDC h, LPCRECT r, HBRUSH b, Op op) {
    if (uintptr_t(b) > 0 && uintptr_t(b) < 32)
        b = GetSysColorBrush(int(uintptr_t(b)) - 1);
    auto a = find(b);
    if (!a || !r || a->kind != Brush || !dc(h))
        return 0;
    Command cmd{op, *r};
    cmd.color = a->stock == DC_BRUSH ? dc(h)->dcBrush : a->color;
    return run(h, cmd);
}
// As on Windows SetROP2 does not count for these two (CowKit 0.39.12; before: it did)
static int copied(HDC h, LPCRECT r, HBRUSH b, Op op) {
    auto c = dc(h);
    if (!c)
        return 0;
    const int old = std::exchange(c->d.rop, R2_COPYPEN);
    const int result = fill(h, r, b, op);
    c->d.rop = old;
    return result;
}
int FillRect(HDC h, LPCRECT r, HBRUSH b) { return copied(h, r, b, Op::Fill); }
int FrameRect(HDC h, LPCRECT r, HBRUSH b) { return copied(h, r, b, Op::Frame); }
BOOL BitBlt(HDC h, int x, int y, int w, int t, HDC src, int u, int v, DWORD rop) {
    if (rop != SRCCOPY) {
        missing("BitBlt ROP");
        return 0;
    }
    auto c = dc(src), to = dc(h);
    if (!c || !to)
        return 0;
    // One bit and many colours (CowKit 0.39.12): into one bit the source's background becomes white and the rest black;
    // out of it black becomes the target's text colour and white its background
    auto a = find(c->selected[Image]), b = find(to->selected[Image]);
    const bool from1 = a && a->mono, to1 = b && b->mono;
    if (from1 != to1 && w > 0 && t > 0) {
        auto image = std::make_shared<Bitmap>();
        if (!image->resize(w, t))
            return 0;
        auto rgb = [](COLORREF k) { return 0xff000000u | uint32_t(GetRValue(k)) << 16 | uint32_t(GetGValue(k)) << 8 | GetBValue(k); };
        const uint32_t black = to1 ? 0xff000000u : rgb(to->d.text), white = to1 ? 0xffffffffu : rgb(to->d.bg);
        const uint32_t back = to1 ? rgb(c->d.bg) : 0xffffffffu;
        auto &s = *c->d.image;
        for (int j = 0; j < t; ++j)
            for (int i = 0; i < w; ++i) {
                const int sx = u + c->d.origin.x + i, sy = v + c->d.origin.y + j;
                const bool in = sx >= 0 && sy >= 0 && sx < s.w && sy < s.h;
                const auto p = in ? s.pixels[size_t(s.bottom ? s.h - 1 - sy : sy) * size_t(s.w) + size_t(sx)] : 0;
                image->pixels[size_t(j) * size_t(w) + size_t(i)] = (p | 0xff000000u) == back ? white : black;
            }
        return go(h, {Op::Copy, {x, y, x + w, y + t}, 0, 0, image});
    }
    // Past the edges of the source: what there is is copied, as Windows does (CowKit 0.39.12; before: nothing at all)
    int fx = u + c->d.origin.x, fy = v + c->d.origin.y;
    if (w > 0 && t > 0 && c->d.image) {
        const int cx = std::max(0, -fx), cy = std::max(0, -fy);
        w = std::min(w, c->d.image->w - fx) - cx, t = std::min(t, c->d.image->h - fy) - cy;
        if (w <= 0 || t <= 0)
            return 1;
        x += cx, y += cy, fx += cx, fy += cy;
    }
    return go(h, {Op::Copy, {x, y, x + w, y + t}, fx, fy, c->d.image});
}
BOOL PatBlt(HDC h, int x, int y, int w, int t, DWORD op) {
    auto c = dc(h);
    if (!c)
        return 0;
    if (op != PATCOPY && op != PATINVERT) {
        missing("PatBlt ROP");
        return 0;
    }
    RECT r{x, y, x + w, y + t};
    auto old = SetROP2(h, op == PATINVERT ? R2_XORPEN : R2_COPYPEN);
    auto result = fill(h, &r, HBRUSH(c->selected[Brush]), Op::Fill);
    SetROP2(h, old);
    return result;
}
COLORREF GetPixel(HDC h, int x, int y) {
    Command c{Op::Read, {x, y, 0, 0}};
    return run(h, c) ? c.color : CLR_INVALID;
}
BOOL SetPixelV(HDC h, int x, int y, COLORREF col) {
    Command c{Op::Pixel, {x, y, 0, 0}};
    c.color = col;
    return run(h, c);
}
BOOL GetViewportOrgEx(HDC h, POINT *p) {
    auto c = dc(h);
    if (!c || !p)
        return 0;
    *p = {c->d.origin.x-c->base.x,c->d.origin.y-c->base.y};
    return 1;
}
BOOL SetViewportOrgEx(HDC h, int x, int y, POINT *p) {
    auto c = dc(h);
    if (!c)
        return 0;
    if (p)
        *p = {c->d.origin.x-c->base.x,c->d.origin.y-c->base.y};
    c->d.origin = {x+c->base.x, y+c->base.y};
    return 1;
}
HRGN CreateRoundRectRgn(int x, int y, int r, int b, int a, int d) {
    auto o = make(Region);
    find(o)->region = {{x, y, r, b}, a, d, false};
    return HRGN(o);
}
HRGN CreateRectRgn(int x, int y, int r, int b) { return CreateRoundRectRgn(x, y, r, b, 0, 0); }
bool yours::updateRegion(HRGN h,RECT bounds,RECT hole) {
    auto a = find(h);
    if (!a || a->kind != Region) return false;
    a->region = {bounds};
    a->hole = hole;
    return true;
}
int OffsetRgn(HRGN h, int x, int y) {
    auto a = find(h);
    if (!a || a->kind != Region)
        return 0;
    if (!empty(a->hole)) a->hole = offset(a->hole,{x,y});
    a->region.box = offset(a->region.box, {x, y});
    return empty(a->region.box) ? NULLREGION : (a->region.rx || !empty(a->hole)) ? COMPLEXREGION : SIMPLEREGION;
}
int ExtSelectClipRgn(HDC h, HRGN r, int mode) {
    auto c = dc(h);
    if (!c)
        return 0;
    if (mode != RGN_COPY && mode != RGN_AND) {
        missing("region mode");
        return 0;
    }
    auto a = find(r);
    if ((r && (!a || a->kind != Region)) || (!r && mode != RGN_COPY))
        return 0;
    if (mode == RGN_COPY)
        c->d.clip.clear();
    if (!r)
        return 2;
    c->d.clip.push_back(a->region);
    if (!empty(a->hole)) c->d.clip.push_back({a->hole,0,0,true});
    return empty(a->region.box) ? NULLREGION : (a->region.rx || !empty(a->hole)) ? COMPLEXREGION : SIMPLEREGION;
}
int SelectClipRgn(HDC h, HRGN r) { return ExtSelectClipRgn(h, r, RGN_COPY); }
int ExcludeClipRect(HDC h, int l, int t, int r, int b) { return clip(h, {{l, t, r, b}, 0, 0, true}); }
int IntersectClipRect(HDC h, int l, int t, int r, int b) { return clip(h, {{l, t, r, b}}); }
HFONT CreateFontIndirectW(const LOGFONTW *f) {
    if (!f)
        return nullptr;
    if (f->lfEscapement || f->lfOrientation || f->lfWidth) {
        missing("rotated/explicit-width fonts");
        return nullptr;
    }
    auto o = make(Font);
    find(o)->font = *f;
    find(o)->font.lfFaceName[31] = 0;
    return HFONT(o);
}
HFONT CreateFontW(int h, int w, int e, int o, int weight, DWORD i, DWORD u, DWORD s, DWORD cs, DWORD out,
                  DWORD clipper, DWORD q, DWORD fam, LPCWSTR face) {
    LOGFONTW f{h,         w,       e,        o,         weight,        BYTE(i),
               BYTE(u),   BYTE(s), BYTE(cs), BYTE(out), BYTE(clipper), BYTE(q),
               BYTE(fam), {}};
    if (face)
        std::wcsncpy(f.lfFaceName, face, 31);
    return CreateFontIndirectW(&f);
}
static bool measure(HDC h, const std::wstring &s, SIZE *p, TEXTMETRICW *m) {
    auto c = dc(h);
    return c && platform::metrics(find(c->selected[Font])->font, s, p, m);
}
BOOL GetTextMetricsW(HDC h, TEXTMETRICW *m) { return m && measure(h, L"", nullptr, m); }
BOOL GetTextExtentPoint32W(HDC h, LPCWSTR s, int n, SIZE *p) {
    return s && n >= 0 && p && measure(h, std::wstring(s, n), p, nullptr);
}
BOOL GetTextExtentExPointW(HDC h, LPCWSTR s, int n, int most, int *fit, int *each, SIZE *z) {
    if (!s || n < 0 || !z || !GetTextExtentPoint32W(h, s, n, z))
        return FALSE;
    int count = 0;
    for (int i = 1; i <= n && (fit || each); ++i) {
        SIZE part{};
        GetTextExtentPoint32W(h, s, i, &part);
        if (each)
            each[i - 1] = part.cx;
        if (part.cx <= most)
            count = i;
        else if (fit)
            break;
    }
    if (fit)
        *fit = count;
    return TRUE;
}
BOOL TextOutW(HDC h, int x, int y, LPCWSTR s, int n) {
    return s && n >= 0 && go(h, {Op::Text, {x, y, 0, 0}, 0, 0, {}, std::wstring(s, n)});
}
BOOL ExtTextOutW(HDC h, int x, int y, UINT how, LPCRECT r, LPCWSTR s, UINT n, const int *step) {
    if (how & ~(ETO_CLIPPED | ETO_OPAQUE)) {
        missing("ExtTextOutW options");
        return FALSE;
    }
    if (r && (how & ETO_OPAQUE)) {
        auto back = SetBkColor(h, 0);
        SetBkColor(h, back);
        auto b = CreateSolidBrush(back);
        FillRect(h, r, b);
        DeleteObject(b);
    }
    if (!s || !n)
        return TRUE;
    SaveDC(h);
    if (r && (how & ETO_CLIPPED))
        IntersectClipRect(h, r->left, r->top, r->right, r->bottom);
    bool ok = true;
    if (!step)
        ok = TextOutW(h, x, y, s, int(n));
    else
        for (UINT i = 0; i < n; x += step[i++])
            ok = TextOutW(h, x, y, s + i, 1) && ok;
    RestoreDC(h, -1);
    return ok;
}
HBITMAP CreateDIBitmap(HDC h, const BITMAPINFOHEADER *head, DWORD how, const void *bits, const BITMAPINFO *info, UINT use) {
    if (!head)
        return nullptr;
    if (!(how & CBM_INIT) || !bits || !info)
        return CreateCompatibleBitmap(h, head->biWidth, std::abs(head->biHeight));
    if (use != DIB_RGB_COLORS || info->bmiHeader.biBitCount != 32 || info->bmiHeader.biCompression != BI_RGB) {
        missing("CreateDIBitmap other than 32-bit RGB");
        return nullptr;
    }
    void *to = nullptr;
    auto b = CreateDIBSection(h, info, use, &to, nullptr, 0);
    if (b && to)
        std::memcpy(to, bits, size_t(info->bmiHeader.biWidth) * size_t(std::abs(info->bmiHeader.biHeight)) * 4);
    return b;
}
int GetDeviceCaps(HDC h, int what) {
    if (!dc(h))
        return 0;
    auto r = platform::workArea(nullptr);
    switch (what) {
    case LOGPIXELSX: case LOGPIXELSY: return 96;
    case BITSPIXEL: return 32;
    case PLANES: return 1;
    case HORZRES: return r.right - r.left;
    case VERTRES: return r.bottom - r.top;
    case HORZSIZE: return MulDiv(r.right - r.left, 254, 960);
    case VERTSIZE: return MulDiv(r.bottom - r.top, 254, 960);
    }
    missing("GetDeviceCaps index");
    return 0;
}
int DrawTextW(HDC h, LPCWSTR s, int n, LPRECT r, UINT flags) {
    if (!s || !r)
        return 0;
    if (flags & ~(DT_SINGLELINE | DT_NOPREFIX | DT_CALCRECT | DT_LEFT | DT_CENTER | DT_RIGHT | DT_VCENTER | DT_BOTTOM |
                  DT_HIDEPREFIX | DT_WORDBREAK | DT_EXPANDTABS | DT_NOCLIP | DT_EXTERNALLEADING | DT_END_ELLIPSIS)) {
        missing("DrawTextW flags");
        return 0;
    }
    if (n < 0)
        n = int(std::wcslen(s));
    TEXTMETRICW tm{};
    if (!GetTextMetricsW(h, &tm))
        return 0;
    const bool one = flags & DT_SINGLELINE;
    const int step = tm.tmHeight, stop = std::max(1, 8 * int(tm.tmAveCharWidth)), room = r->right - r->left;
    struct Row { std::wstring s; int under = -1; };
    auto plain = [&](const std::wstring &t) {
        SIZE z{};
        return !t.empty() && GetTextExtentPoint32W(h, t.c_str(), int(t.size()), &z) ? int(z.cx) : 0;
    };
    // Calls put(piece, x) for what stands between the tabs; the whole width
    auto pieces = [&](const std::wstring &t, auto put) {
        int x = 0;
        for (size_t at = 0;;) {
            auto tab = flags & DT_EXPANDTABS ? t.find(L'\t', at) : t.npos;
            auto part = t.substr(at, tab == t.npos ? t.npos : tab - at);
            put(part, x);
            x += plain(part);
            if (tab == t.npos)
                return x;
            x = (x / stop + 1) * stop;
            at = tab + 1;
        }
    };
    auto wide = [&](const std::wstring &t) { return pieces(t, [](const std::wstring &, int) {}); };
    std::vector<Row> rows;
    std::wstring all(s, size_t(n));
    for (size_t at = 0; at < all.size();) {
        auto end = one ? all.npos : all.find_first_of(L"\r\n", at);
        auto raw = all.substr(at, end == all.npos ? all.npos : end - at);
        at = end == all.npos ? all.size() : end + (!all.compare(end, 2, L"\r\n") ? 2 : 1);
        Row row;
        for (size_t i = 0; i < raw.size(); ++i) {
            if (one && (raw[i] == L'\r' || raw[i] == L'\n'))
                continue;
            if (!(flags & DT_NOPREFIX) && raw[i] == L'&') {
                if (++i == raw.size())
                    break;
                if (raw[i] != L'&' && !(flags & DT_HIDEPREFIX))
                    row.under = int(row.s.size());
            }
            row.s += raw[i];
        }
        while ((flags & DT_WORDBREAK) && !one && wide(row.s) > room) { // a word longer than the room stays whole
            size_t cut = 0;
            for (size_t i = row.s.find(L' ', 1); i != row.s.npos; i = row.s.find(L' ', i + 1)) {
                if (cut && wide(row.s.substr(0, i)) > room)
                    break;
                cut = i;
                if (wide(row.s.substr(0, i)) > room)
                    break;
            }
            if (!cut)
                break;
            auto next = std::min(row.s.find_first_not_of(L' ', cut), row.s.size());
            rows.push_back({row.s.substr(0, cut), row.under < int(cut) ? row.under : -1});
            row.s.erase(0, next);
            row.under = row.under >= int(next) ? row.under - int(next) : -1;
            if (row.s.empty())
                break;
        }
        rows.push_back(row);
    }
    if ((flags & DT_END_ELLIPSIS) && !rows.empty() && wide(rows.back().s) > room) {
        auto &t = rows.back().s;
        while (!t.empty() && wide(t + L"...") > room)
            t.pop_back();
        t += L"...";
    }
    const int tall = one ? step : step * int(rows.size());
    if (flags & DT_CALCRECT) {
        int most = 0;
        for (auto &row : rows)
            most = std::max(most, wide(row.s));
        r->right = r->left + most;
        r->bottom = r->top + tall;
        return tall;
    }
    int y = r->top;
    if (one && (flags & DT_VCENTER))
        y += (r->bottom - r->top - step) / 2;
    else if (one && (flags & DT_BOTTOM))
        y = r->bottom - step;
    SaveDC(h);
    if (!(flags & DT_NOCLIP))
        IntersectClipRect(h, r->left, r->top, r->right, r->bottom);
    SetTextAlign(h, 0);
    for (auto &row : rows) {
        int size = wide(row.s), x = flags & DT_CENTER ? r->left + (room - size) / 2 : flags & DT_RIGHT ? r->right - size : r->left;
        pieces(row.s, [&](const std::wstring &t, int at) { TextOutW(h, x + at, y, t.c_str(), int(t.size())); });
        if (row.under >= 0 && row.under < int(row.s.size())) {
            int a = x + wide(row.s.substr(0, size_t(row.under))), b = x + wide(row.s.substr(0, size_t(row.under) + 1));
            auto ink = SetTextColor(h, 0);
            SetTextColor(h, ink);
            RECT line{a, y + tm.tmAscent + 1, b, y + tm.tmAscent + 2};
            auto brush = CreateSolidBrush(ink);
            FillRect(h, &line, brush);
            DeleteObject(brush);
        }
        y += step;
    }
    RestoreDC(h, -1);
    return tall;
}
HANDLE AddFontMemResourceEx(void *p, DWORD n, void *res, DWORD *c) {
    return p && n && !res && c ? platform::font(p, n, c) : nullptr;
}
BOOL RemoveFontMemResourceEx(HANDLE h) { return platform::removeFont(h); }
BOOL GdiFlush() { return TRUE; }
COLORREF GetSysColor(int i) {
    switch (i) {
    case COLOR_SCROLLBAR:
    case COLOR_BTNFACE:
        return RGB(212, 208, 200);
    case COLOR_HIGHLIGHT:
        return RGB(10, 36, 106);
    case COLOR_HIGHLIGHTTEXT:
        return 0xffffff;
    case COLOR_BTNTEXT:
    case COLOR_WINDOWTEXT:
    case COLOR_MENUTEXT:
    case COLOR_WINDOWFRAME:
    case COLOR_INFOTEXT:
        return 0;
    case COLOR_WINDOW:
    case COLOR_BTNHIGHLIGHT:
        return 0xffffff;
    case COLOR_MENU:
        return RGB(212, 208, 200);
    case COLOR_BTNSHADOW:
    case COLOR_APPWORKSPACE:
    case COLOR_GRAYTEXT:
        return RGB(128, 128, 128);
    case COLOR_INFOBK:
        return RGB(255, 255, 225);
    default:
        missing("system color");
        return 0;
    }
}
HBRUSH GetSysColorBrush(int i) {
    if (!stocks.count(100 + i)) {
        auto b = CreateSolidBrush(GetSysColor(i));
        find(b)->stock = 100 + i;
        stocks[100 + i] = b;
    }
    return HBRUSH(stocks[100 + i]);
}
