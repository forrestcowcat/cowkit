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
// The newer file dialog (comdlg32/filedialog.cpp, CowKit 0.39.12): one file or one folder, by the system's own dialog.
// Places, events, several files, more controls than a text: NOT PORTED YET.
#include "shlobj.h"
DEFINE_GUID(CLSID_FileOpenDialog, 0xdc1c5a9c, 0xe88a, 0x4dde, 0xa5, 0xa1, 0x60, 0xf8, 0x2a, 0x20, 0xae, 0xf7);
DEFINE_GUID(CLSID_FileSaveDialog, 0xc0b4e2f3, 0xba21, 0x4773, 0x8d, 0xba, 0x33, 0x5e, 0xc9, 0x46, 0xeb, 0x8b);
DEFINE_GUID(IID_IFileOpenDialog, 0xd57c7288, 0xd4ad, 0x4768, 0xbe, 0x02, 0x9d, 0x96, 0x95, 0x32, 0xd9, 0x60);
DEFINE_GUID(IID_IFileDialog, 0x42f85136, 0xdb7e, 0x439c, 0x85, 0xf1, 0xe4, 0x07, 0x5d, 0x13, 0x5f, 0xc8);
DEFINE_GUID(IID_IFileDialogCustomize, 0xe6fdd21a, 0x163f, 0x4975, 0x9c, 0x8c, 0xa6, 0x9f, 0x1b, 0xa3, 0x70, 0x34);
DEFINE_GUID(IID_IShellItem, 0x43826d1e, 0xe718, 0x42ee, 0xbc, 0x55, 0xa1, 0xe2, 0x61, 0xc3, 0x7b, 0xfe);
#undef SIGDN_FILESYSPATH // constants.h has some of these as plain numbers
#undef FOS_FORCEFILESYSTEM
#undef FOS_FILEMUSTEXIST
#undef FOS_NOCHANGEDIR
#define FOS_OVERWRITEPROMPT 2
#define FOS_STRICTFILETYPES 4
#define FOS_NOCHANGEDIR 8
#define FOS_PICKFOLDERS 0x20
#define FOS_FORCEFILESYSTEM 0x40
#define FOS_ALLOWMULTISELECT 0x200
#define FOS_PATHMUSTEXIST 0x800
#define FOS_FILEMUSTEXIST 0x1000
#define FOS_CREATEPROMPT 0x2000
using FILEOPENDIALOGOPTIONS = DWORD;
enum SIGDN { SIGDN_NORMALDISPLAY = 0, SIGDN_FILESYSPATH = int(0x80058000u) };
struct COMDLG_FILTERSPEC {
    LPCWSTR pszName, pszSpec;
};
struct IBindCtx;
struct IShellItem : IUnknown {
    virtual HRESULT GetDisplayName(SIGDN, LPWSTR *) = 0;
};
struct IFileDialogCustomize : IUnknown {
    virtual HRESULT AddText(DWORD, LPCWSTR) = 0;
};
struct IFileDialog : IUnknown {
    virtual HRESULT Show(HWND) = 0;
    virtual HRESULT SetFileTypes(UINT, const COMDLG_FILTERSPEC *) = 0;
    virtual HRESULT SetFileTypeIndex(UINT) = 0;
    virtual HRESULT GetFileTypeIndex(UINT *) = 0;
    virtual HRESULT SetOptions(FILEOPENDIALOGOPTIONS) = 0;
    virtual HRESULT GetOptions(FILEOPENDIALOGOPTIONS *) = 0;
    virtual HRESULT SetFolder(IShellItem *) = 0;
    virtual HRESULT SetFileName(LPCWSTR) = 0;
    virtual HRESULT SetTitle(LPCWSTR) = 0;
    virtual HRESULT SetDefaultExtension(LPCWSTR) = 0;
    virtual HRESULT GetResult(IShellItem **) = 0;
};
struct IFileOpenDialog : IFileDialog {};
Y_IID(IFileOpenDialog)
Y_IID(IFileDialog)
Y_IID(IFileDialogCustomize)
Y_IID(IShellItem)
HRESULT SHCreateItemFromParsingName(PCWSTR, IBindCtx *, REFIID, void **);
