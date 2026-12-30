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
// dialogs.cpp: Windows' own file, folder and print dialogs for a program whose windows are an X server's (CowKit 0.39.15,
// requested by Forrest Cowcat).  Such a window cannot own one, so an unseen window of Windows' does, which also keeps the
// dialog above the X server's windows.  They run in a thread of their own: meanwhile the program's windows are still shown.
#include "surface.h"
#include "include/windows_dialog.h"
#include <commdlg.h>
#include <functional>
#include <shlobj.h>
using namespace yours;
namespace {
HWND unseen() {
    using Make = HWND (*)(DWORD, LPCWSTR, LPCWSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
    const auto make = windowsOwn<Make>("CreateWindowExW");
    return make ? make(8 | 0x80 /* topmost, no taskbar button */, L"STATIC", L"", 0x80000000u /* popup */, 200, 150, 0, 0, nullptr,
                       nullptr, nullptr, nullptr)
                : nullptr;
}
struct Job {
    const std::function<void(HWND)> &work;
};
DWORD WINAPI worker(void *p) {
    CoInitializeEx(nullptr, 2 /* apartment */);
    auto h = unseen();
    static_cast<Job *>(p)->work(h);
    if (auto end = windowsOwn<BOOL (*)(HWND)>("DestroyWindow"); end && h)
        end(h);
    CoUninitialize();
    platform::wake();
    return 0;
}
void apart(const std::function<void(HWND)> &work) {
    Job job{work};
    auto t = CreateThread(nullptr, 0, worker, &job, 0, nullptr);
    if (!t)
        return;
    while (WaitForSingleObject(t, 0) == WAIT_TIMEOUT)
        platform::pump(200);
    CloseHandle(t);
    releaseKeys();
}
template <class F> F from(const wchar_t *dll, const char *name) {
    auto m = LoadLibraryW(dll);
    return m ? reinterpret_cast<F>(reinterpret_cast<void *>(GetProcAddress(m, name))) : nullptr;
}
DWORD last = 0; // CommDlgExtendedError is each thread's own
template <class T> BOOL common(const char *name, T *what) {
    static const wchar_t dll[] = L"comdlg32.dll";
    const auto own = from<BOOL (*)(T *)>(dll, name);
    const auto why = from<DWORD (*)()>(dll, "CommDlgExtendedError");
    BOOL ok = FALSE;
    if (own && what) {
        const auto owner = what->hwndOwner;
        apart([&](HWND h) {
            what->hwndOwner = h;
            ok = own(what);
            last = ok || !why ? 0 : why();
        });
        what->hwndOwner = owner;
    }
    return ok;
}
} // namespace
void yoursWindowsDialog(const std::function<void(void *)> &work) {
    apart([&](HWND h) { work(h); });
}
BOOL GetOpenFileNameW(OPENFILENAMEW *o) { return common("GetOpenFileNameW", o); }
BOOL GetSaveFileNameW(OPENFILENAMEW *o) { return common("GetSaveFileNameW", o); }
BOOL PrintDlgW(PRINTDLGW *p) { return common("PrintDlgW", p); }
DWORD CommDlgExtendedError() { return last; }
// The program's callback is called from the dialog's thread, while the program waits here
LPITEMIDLIST SHBrowseForFolderW(BROWSEINFOW *b) {
    const auto own = from<LPITEMIDLIST (*)(BROWSEINFOW *)>(L"shell32.dll", "SHBrowseForFolderW");
    LPITEMIDLIST chosen = nullptr;
    if (own && b) {
        const auto owner = b->hwndOwner;
        apart([&](HWND h) {
            b->hwndOwner = h;
            chosen = own(b);
        });
        b->hwndOwner = owner;
    }
    return chosen;
}
