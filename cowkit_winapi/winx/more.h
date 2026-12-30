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
// more.h: what winx/ calls of Windows itself beyond include/windows.h (CowKit 0.39.15, requested by Forrest Cowcat)
#pragma once
#include <windows.h>
extern "C" {
BOOL SetRectRgn(HRGN, int, int, int, int);
int CombineRgn(HRGN, HRGN, HRGN, int);
int SetMetaRgn(HDC);
HDC CreateDCW(LPCWSTR, LPCWSTR, LPCWSTR, const void *);
BOOL GdiFlush();
HANDLE CreateFileMappingW(HANDLE, void *, DWORD, DWORD, DWORD, LPCWSTR);
int GetDIBits(HDC, HBITMAP, UINT, UINT, void *, BITMAPINFO *, UINT);
struct YoursIconInfo { // ICONINFO
    BOOL icon;
    DWORD x, y;
    HBITMAP mask, colour;
};
BOOL GetIconInfo(HICON, YoursIconInfo *);
BOOL DrawIconEx(HDC, int, int, HICON, int, int, UINT, HBRUSH, UINT);
int WSAStartup(WORD, void *);
HANDLE WSACreateEvent();
int WSAEventSelect(uintptr_t, HANDLE, LONG);
int WSAEnumNetworkEvents(uintptr_t, HANDLE, void *);
}
#ifndef RGN_DIFF
#define RGN_DIFF 4
#endif
#ifndef RGN_AND
#define RGN_AND 1
#endif
