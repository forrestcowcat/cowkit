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
// Windows' compositor (CowKit 0.39.10).  There is none here: every function says so, and a program goes on without
#include "windows.h"
#define DWM_E_COMPOSITIONDISABLED HRESULT(0x80263001u)
struct MARGINS {
    int cxLeftWidth, cxRightWidth, cyTopHeight, cyBottomHeight;
};
struct DWM_BLURBEHIND {
    DWORD dwFlags;
    BOOL fEnable;
    HRGN hRgnBlur;
    BOOL fTransitionOnMaximized;
};
inline HRESULT DwmFlush() { return DWM_E_COMPOSITIONDISABLED; }
inline HRESULT DwmIsCompositionEnabled(BOOL *on) { return on ? *on = FALSE, S_OK : E_INVALIDARG; }
inline HRESULT DwmSetWindowAttribute(HWND, DWORD, LPCVOID, DWORD) { return DWM_E_COMPOSITIONDISABLED; }
inline HRESULT DwmGetWindowAttribute(HWND, DWORD, LPVOID, DWORD) { return DWM_E_COMPOSITIONDISABLED; }
inline HRESULT DwmExtendFrameIntoClientArea(HWND, const MARGINS *) { return DWM_E_COMPOSITIONDISABLED; }
inline HRESULT DwmEnableBlurBehindWindow(HWND, const DWM_BLURBEHIND *) { return DWM_E_COMPOSITIONDISABLED; }
