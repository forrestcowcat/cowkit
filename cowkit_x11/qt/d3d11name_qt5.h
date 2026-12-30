/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_motif, the half without Qt (0.37.35.03): things Motif, Xt and Xlib give a program and
 * Win32 does not, written for Forrest Cowcat's native Windows version of XEphem. No Motif code is
 * used, in namespace cowkit::motif. No Qt, no X server; portable C++17.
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
// d3d11name_qt5.h -- CowKit 0.39.19, requested by Forrest Cowcat: the name of the graphics card a Direct3D 11 device is on (Qt 5.15's QRhi
// does not tell it; Windows only)
#ifndef COWKIT_X11_QT_D3D11NAME_QT5_H
#define COWKIT_X11_QT_D3D11NAME_QT5_H

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dxgi.h>
#include <string>

namespace cowx11 {
namespace be {

inline std::string d3d11DeviceName(void* device)
{
    // IID_IDXGIDevice by its number: no dxguid.lib needed
    static const GUID iid = { 0x54ec77fa, 0x1377, 0x44e6, { 0x8c, 0x32, 0x88, 0xfd, 0x5f, 0x44, 0xc8, 0x4c } };
    std::string name;
    IDXGIDevice* dxgi = nullptr;
    if (FAILED(static_cast<IUnknown*>(device)->QueryInterface(iid, reinterpret_cast<void**>(&dxgi))))
        return name;
    IDXGIAdapter* adapter = nullptr;
    if (SUCCEEDED(dxgi->GetAdapter(&adapter))) {
        DXGI_ADAPTER_DESC d;
        if (SUCCEEDED(adapter->GetDesc(&d))) {
            char b[512];
            const int n = WideCharToMultiByte(CP_UTF8, 0, d.Description, -1, b, static_cast<int>(sizeof b), nullptr, nullptr);
            if (n > 1)
                name.assign(b, static_cast<size_t>(n - 1));
        }
        adapter->Release();
    }
    dxgi->Release();
    return name;
}

}  // namespace be
}  // namespace cowx11

#endif
