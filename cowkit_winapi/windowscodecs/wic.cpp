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
// The objects of <wincodec.h> around pictures.cpp (CowKit 0.38.09)
#include "../core/state.h"
#include "pictures.h"
#include <cstdio>
#include <wincodec.h>
namespace yours {
namespace {
template <class T> struct Counted : T {
    ULONG count = 1;
    virtual ~Counted() = default;
    HRESULT QueryInterface(REFIID, void **p) override { return p ? *p = nullptr, E_NOINTERFACE : E_POINTER; }
    ULONG AddRef() override { return ++count; }
    ULONG Release() override {
        const auto left = --count;
        if (!left)
            delete this;
        return left;
    }
};
struct Stream final : Counted<IWICStream> {
    std::wstring file;
    HRESULT InitializeFromFilename(LPCWSTR s, DWORD) override {
        file = s ? s : L"";
        return s ? S_OK : E_INVALIDARG;
    }
};
struct Picture { // of the encoder and its frame
    std::wstring file;
    bool jpeg{};
    UINT w{}, h{};
    std::vector<BYTE> pixels;
};
struct Bits final : Counted<IWICBitmap> { // a copy, 24 bits a pixel, the first row on top
    UINT w{}, h{};
    std::vector<BYTE> rgb;
    HRESULT GetSize(UINT *x, UINT *y) override {
        if (!x || !y)
            return E_INVALIDARG;
        *x = w;
        *y = h;
        return S_OK;
    }
};
struct Frame final : Counted<IWICBitmapFrameEncode> {
    std::shared_ptr<Picture> p;
    HRESULT Initialize(IPropertyBag2 *) override { return S_OK; }
    HRESULT SetSize(UINT w, UINT h) override {
        if (!w || !h || w > 65535 || h > 65535)
            return E_INVALIDARG;
        p->w = w;
        p->h = h;
        return S_OK;
    }
    HRESULT SetPixelFormat(WICPixelFormatGUID *g) override {
        if (!g)
            return E_INVALIDARG;
        *g = GUID_WICPixelFormat24bppBGR; // the only one; the program looks what it got
        return S_OK;
    }
    HRESULT WritePixels(UINT rows, UINT stride, UINT bytes, BYTE *b) override {
        if (!b || stride < p->w * 3 || (rows && (bytes < p->w * 3 || (bytes - p->w * 3) / stride < rows - 1)))
            return E_INVALIDARG;
        for (UINT y = 0; y < rows; ++y)
            p->pixels.insert(p->pixels.end(), b + size_t(y) * stride, b + size_t(y) * stride + p->w * 3);
        return S_OK;
    }
    HRESULT WriteSource(IWICBitmapSource *s, WICRect *r) override {
        auto b = static_cast<Bits *>(s); // the only kind there is
        if (!b)
            return E_INVALIDARG;
        if (r) {
            missing("WIC: WriteSource of a part");
            return E_INVALIDARG;
        }
        if (!p->w)
            SetSize(b->w, b->h);
        return b->w == p->w && b->h == p->h ? WritePixels(b->h, b->w * 3, UINT(b->rgb.size()), b->rgb.data()) : E_INVALIDARG;
    }
    HRESULT Commit() override { return !p->pixels.empty() && p->pixels.size() == size_t(p->w) * 3 * p->h ? S_OK : E_FAIL; }
};
struct Encoder final : Counted<IWICBitmapEncoder> {
    std::shared_ptr<Picture> p = std::make_shared<Picture>();
    HRESULT Initialize(IWICStream *s, WICBitmapEncoderCacheOption) override {
        if (!s)
            return E_INVALIDARG;
        p->file = static_cast<Stream *>(s)->file;
        return S_OK;
    }
    HRESULT CreateNewFrame(IWICBitmapFrameEncode **out, IPropertyBag2 **bag) override {
        if (bag)
            *bag = nullptr;
        auto f = new Frame;
        f->p = p;
        *out = f;
        return S_OK;
    }
    HRESULT Commit() override {
        if (p->pixels.empty() || p->pixels.size() != size_t(p->w) * 3 * p->h)
            return E_FAIL;
        auto bytes = (p->jpeg ? jpegOf(p->pixels.data(), p->w, p->h, p->w * 3, 90) : pngOf(p->pixels.data(), p->w, p->h, p->w * 3));
        auto f = std::fopen(systemPath(p->file.c_str()).c_str(), "wb");
        if (!f)
            return E_FAIL;
        const bool ok = std::fwrite(bytes.data(), 1, bytes.size(), f) == bytes.size();
        return !std::fclose(f) && ok ? S_OK : E_FAIL;
    }
};
struct Factory final : Counted<IWICImagingFactory> {
    HRESULT CreateStream(IWICStream **out) override {
        *out = new Stream;
        return S_OK;
    }
    HRESULT CreateEncoder(REFGUID g, const GUID *, IWICBitmapEncoder **out) override {
        *out = nullptr;
        if (g != GUID_ContainerFormatPng && g != GUID_ContainerFormatJpeg) {
            missing("WIC formats but PNG and JPEG");
            return E_INVALIDARG;
        }
        auto e = new Encoder;
        e->p->jpeg = g == GUID_ContainerFormatJpeg;
        *out = e;
        return S_OK;
    }
    HRESULT CreateBitmapFromHBITMAP(HBITMAP from, HPALETTE, WICBitmapAlphaChannelOption, IWICBitmap **out) override {
        if (!out)
            return E_POINTER;
        *out = nullptr;
        DIBSECTION d{};
        if (!GetObjectW(from, sizeof d, &d) || !d.dsBm.bmBits)
            return E_INVALIDARG;
        auto b = new Bits;
        b->w = UINT(d.dsBm.bmWidth);
        b->h = UINT(d.dsBm.bmHeight);
        b->rgb.resize(size_t(b->w) * b->h * 3);
        auto px = static_cast<const uint32_t *>(d.dsBm.bmBits);
        auto to = b->rgb.data();
        for (UINT y = 0; y < b->h; ++y) // a bitmap's pixels are kept from the top here, or as the program wants its DIB
            for (UINT x = 0; x < b->w; ++x) {
                const auto c = px[size_t(d.dsBmih.biHeight > 0 ? b->h - 1 - y : y) * b->w + x];
                *to++ = BYTE(c);
                *to++ = BYTE(c >> 8);
                *to++ = BYTE(c >> 16);
            }
        *out = b;
        return S_OK;
    }
};
} // namespace
void *imagingFactory() { return static_cast<IWICImagingFactory *>(new Factory); }
} // namespace yours
