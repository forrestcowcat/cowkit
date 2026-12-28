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
// The objects of <shobjidl.h> over platform::chooseFile (CowKit 0.39.12)
#include "../core/state.h"
#include <cstring>
#include <shobjidl.h>
namespace yours {
namespace {
template <class T> struct Counted : T {
    ULONG count = 1;
    virtual ~Counted() = default;
    ULONG AddRef() override { return ++count; }
    ULONG Release() override {
        const auto left = --count;
        if (!left)
            delete this;
        return left;
    }
};
struct Item final : Counted<IShellItem> {
    std::string path; // the system's
    HRESULT QueryInterface(REFIID i, void **p) override {
        if (!p)
            return E_POINTER;
        *p = i == IID_IShellItem || i == IID_IUnknown ? this : nullptr;
        return *p ? AddRef(), S_OK : E_NOINTERFACE;
    }
    HRESULT GetDisplayName(SIGDN how, LPWSTR *out) override {
        if (!out)
            return E_POINTER;
        auto s = shownPath(path);
        if (how == SIGDN_NORMALDISPLAY)
            s = s.substr(s.find_last_of(L"/\\") + 1);
        *out = static_cast<LPWSTR>(CoTaskMemAlloc((s.size() + 1) * sizeof(wchar_t)));
        if (!*out)
            return HRESULT(0x8007000eu);
        std::memcpy(*out, s.c_str(), (s.size() + 1) * sizeof(wchar_t));
        return S_OK;
    }
};
struct Dialog final : Counted<IFileOpenDialog> {
    struct More final : IFileDialogCustomize { // lives as long as the dialog
        Dialog *of{};
        HRESULT QueryInterface(REFIID i, void **p) override { return of->QueryInterface(i, p); }
        ULONG AddRef() override { return of->AddRef(); }
        ULONG Release() override { return of->Release(); }
        HRESULT AddText(DWORD, LPCWSTR s) override {
            if (s)
                of->words += of->words.empty() ? s : L" " + std::wstring(s);
            return S_OK;
        }
    } more;
    platform::FileAsk ask{};
    std::wstring words; // a text in the dialog: the system's has no place for it but the title
    DWORD options{FOS_PATHMUSTEXIST | FOS_FILEMUSTEXIST};
    std::string chosen;
    explicit Dialog(bool save) {
        more.of = this;
        ask.save = save;
        if (save)
            options = FOS_PATHMUSTEXIST | FOS_OVERWRITEPROMPT;
    }
    HRESULT QueryInterface(REFIID i, void **p) override {
        if (!p)
            return E_POINTER;
        *p = i == IID_IFileOpenDialog || i == IID_IFileDialog || i == IID_IUnknown ? static_cast<void *>(static_cast<IFileOpenDialog *>(this))
             : i == IID_IFileDialogCustomize ? static_cast<void *>(static_cast<IFileDialogCustomize *>(&more)) : nullptr;
        return *p ? AddRef(), S_OK : E_NOINTERFACE;
    }
    HRESULT Show(HWND owner) override {
        auto a = ask;
        a.owner = GetAncestor(owner, GA_ROOT);
        a.directory = options & FOS_PICKFOLDERS;
        a.overwrite = options & FOS_OVERWRITEPROMPT;
        if (!words.empty())
            a.title += (a.title.empty() ? L"" : L": ") + words;
        if (options & FOS_ALLOWMULTISELECT)
            missing("IFileOpenDialog: several files");
        auto waits = get(a.owner) && IsWindowEnabled(a.owner) ? a.owner : nullptr; // the window it belongs to
        auto focus = GetFocus();
        if (waits)
            EnableWindow(waits, FALSE);
        std::wstring path;
        auto r = platform::chooseFile(a, path);
        if (r == platform::Answer::Impossible)
            r = chooseHere(a, path);
        if (get(waits)) {
            EnableWindow(waits, TRUE);
            SetFocus(get(focus) && IsWindowEnabled(focus) ? focus : waits);
        }
        if (r != platform::Answer::Chosen)
            return HRESULT(0x800704c7u); // ERROR_CANCELLED
        ask.filter = a.filter;
        chosen = systemPath(path.c_str());
        return S_OK;
    }
    HRESULT SetFileTypes(UINT n, const COMDLG_FILTERSPEC *f) override {
        if (n && !f)
            return E_INVALIDARG;
        ask.filters.clear();
        for (UINT i = 0; i < n; ++i)
            ask.filters.push_back({f[i].pszName, f[i].pszSpec});
        return S_OK;
    }
    HRESULT SetFileTypeIndex(UINT n) override {
        ask.filter = std::max(0, int(n) - 1);
        return S_OK;
    }
    HRESULT GetFileTypeIndex(UINT *n) override { return n ? *n = UINT(ask.filter + 1), S_OK : E_POINTER; }
    HRESULT SetOptions(FILEOPENDIALOGOPTIONS o) override {
        options = o;
        return S_OK;
    }
    HRESULT GetOptions(FILEOPENDIALOGOPTIONS *o) override { return o ? *o = options, S_OK : E_POINTER; }
    HRESULT SetFolder(IShellItem *i) override {
        if (!i)
            return E_INVALIDARG;
        ask.folder = wideName(static_cast<Item *>(i)->path);
        return S_OK;
    }
    HRESULT SetFileName(LPCWSTR s) override {
        ask.name = s ? s : L"";
        return S_OK;
    }
    HRESULT SetTitle(LPCWSTR s) override {
        ask.title = s ? s : L"";
        return S_OK;
    }
    HRESULT SetDefaultExtension(LPCWSTR s) override {
        ask.extension = s ? s : L"";
        return S_OK;
    }
    HRESULT GetResult(IShellItem **out) override {
        if (!out)
            return E_POINTER;
        *out = nullptr;
        if (chosen.empty())
            return E_FAIL;
        auto i = new Item;
        i->path = chosen;
        *out = i;
        return S_OK;
    }
};
} // namespace
void *fileDialog(bool save) { return static_cast<IFileOpenDialog *>(new Dialog(save)); }
} // namespace yours
HRESULT SHCreateItemFromParsingName(PCWSTR name, IBindCtx *, REFIID i, void **out) {
    if (!out)
        return E_POINTER;
    *out = nullptr;
    const auto path = yours::systemPath(name);
    if (path.empty() || GetFileAttributesW(name) == INVALID_FILE_ATTRIBUTES)
        return HRESULT(0x80070002u); // ERROR_FILE_NOT_FOUND
    auto item = new yours::Item;
    item->path = path;
    const auto r = item->QueryInterface(i, out);
    item->Release();
    return r;
}
