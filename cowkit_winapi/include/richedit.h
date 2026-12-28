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
// The rich edit control (user32/edit.cpp, CowKit 0.39.10): text, selection, colours.  RTF, OLE, fonts for parts: NOT PORTED YET
#include "windows.h"
#ifndef EM_EXGETSEL
#define EM_EXGETSEL 1076
#endif
#ifndef EM_GETCHARFORMAT
#define EM_GETCHARFORMAT 1082
#endif
#ifndef EM_GETEVENTMASK
#define EM_GETEVENTMASK 1083
#endif
#ifndef EM_SETEVENTMASK
#define EM_SETEVENTMASK 1093
#endif
#ifndef ENM_CHANGE
#define ENM_CHANGE 1
#endif
#ifndef ENM_UPDATE
#define ENM_UPDATE 2
#endif
#ifndef ENM_SCROLL
#define ENM_SCROLL 4
#endif
#ifndef SCF_DEFAULT
#define SCF_DEFAULT 0
#endif
#ifndef SCF_SELECTION
#define SCF_SELECTION 1
#endif
#ifndef SCF_WORD
#define SCF_WORD 2
#endif
#ifndef SCF_ALL
#define SCF_ALL 4
#endif
#ifndef ST_DEFAULT
#define ST_DEFAULT 0
#endif
#ifndef ST_KEEPUNDO
#define ST_KEEPUNDO 1
#endif
#ifndef ST_SELECTION
#define ST_SELECTION 2
#endif
#ifndef CFM_COLOR
#define CFM_COLOR 0x40000000
#endif
#ifndef CFM_BACKCOLOR
#define CFM_BACKCOLOR 0x04000000
#endif
#ifndef CFM_BOLD
#define CFM_BOLD 1
#endif
#ifndef CFM_ITALIC
#define CFM_ITALIC 2
#endif
#ifndef CFM_UNDERLINE
#define CFM_UNDERLINE 4
#endif
#ifndef CFM_SIZE
#define CFM_SIZE 0x80000000u
#endif
#ifndef CFM_FACE
#define CFM_FACE 0x20000000
#endif
#ifndef CFE_AUTOCOLOR
#define CFE_AUTOCOLOR 0x40000000
#endif
#ifndef CFE_AUTOBACKCOLOR
#define CFE_AUTOBACKCOLOR 0x04000000
#endif
#ifndef CFE_BOLD
#define CFE_BOLD 1
#endif
#define RICHEDIT_CLASSW L"RichEdit20W"
#define MSFTEDIT_CLASS L"RICHEDIT50W"
struct CHARRANGE {
    LONG cpMin, cpMax;
};
struct SETTEXTEX {
    DWORD flags;
    UINT codepage;
};
struct CHARFORMATW {
    UINT cbSize;
    DWORD dwMask, dwEffects;
    LONG yHeight, yOffset;
    COLORREF crTextColor;
    BYTE bCharSet, bPitchAndFamily;
    WCHAR szFaceName[LF_FACESIZE];
};
struct CHARFORMAT2W : CHARFORMATW {
    WORD wWeight;
    SHORT sSpacing;
    COLORREF crBackColor;
    LCID lcid;
    DWORD dwCookie;
    SHORT sStyle;
    WORD wKerning;
    BYTE bUnderlineType, bAnimation, bRevAuthor, bUnderlineColor;
};
