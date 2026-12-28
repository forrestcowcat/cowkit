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
// A window's picture into the program's own bitmap, and windows whose picture the program gives as a whole
// (CowKit 0.39.10)
#include "../core/drawing.h"
using namespace yours;
BOOL PrintWindow(HWND h, HDC to, UINT what) {
    auto w = get(h);
    if (!w || !to || (what & ~3u))
        return FALSE;
    UpdateWindow(h);
    for (auto k : w->children)
        if (get(k))
            RedrawWindow(k, nullptr, nullptr, RDW_UPDATENOW | RDW_ALLCHILDREN);
    const bool inner = what & PW_CLIENTONLY;
    auto from = inner ? GetDC(h) : frameDC(h);
    if (!from)
        return FALSE;
    RECT r{};
    if (inner)
        GetClientRect(h, &r);
    else {
        GetWindowRect(h, &r);
        OffsetRect(&r, -r.left, -r.top);
    }
    // The frame's DC begins where the client area does: below the menu bar
    const bool ok = BitBlt(to, 0, 0, r.right, r.bottom, from, 0, inner ? 0 : -inset(h), SRCCOPY);
    ReleaseDC(h, from);
    return ok;
}
// The picture is shown, its see-through parts are not (they come out black): NOT PORTED YET, xcb wants a visual with
// 32 bits for them
BOOL UpdateLayeredWindow(HWND h, HDC, POINT *at, SIZE *size, HDC from, POINT *where, COLORREF, BLENDFUNCTION *, DWORD) {
    auto w = get(h);
    if (!w || w->parent)
        return FALSE;
    SetWindowPos(h, nullptr, at ? at->x : 0, at ? at->y : 0, size ? size->cx : 0, size ? size->cy : 0,
                 SWP_NOZORDER | SWP_NOACTIVATE | (at ? 0 : SWP_NOMOVE) | (size ? 0 : SWP_NOSIZE));
    if (!from)
        return TRUE;
    static bool told = (missing("UpdateLayeredWindow: see-through parts"), true);
    (void)told;
    auto to = GetDC(h);
    if (!to)
        return FALSE;
    RECT r{};
    GetClientRect(h, &r);
    const bool ok = BitBlt(to, 0, 0, r.right, r.bottom, from, where ? where->x : 0, where ? where->y : 0, SRCCOPY);
    ReleaseDC(h, to);
    ValidateRect(h, nullptr);
    return ok;
}
BOOL SetLayeredWindowAttributes(HWND h, COLORREF, BYTE alpha, DWORD what) {
    if (!get(h))
        return FALSE;
    if (what == LWA_ALPHA && alpha == 255)
        return TRUE;
    missing("SetLayeredWindowAttributes");
    error = ERROR_NOT_SUPPORTED;
    return FALSE;
}
HWINEVENTHOOK SetWinEventHook(DWORD, DWORD, HMODULE, WINEVENTPROC, DWORD, DWORD, DWORD) {
    missing("SetWinEventHook");
    return nullptr;
}
BOOL UnhookWinEvent(HWINEVENTHOOK) { return FALSE; }
