/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
 * input through a backend (Qt 6 in cowkit_x11/qt; Win32 in cowkit_x11/win32). Written from
 * scratch; the libX11 source files that do not talk to an X server are compiled as they are, and
 * these files take the place of the ones that do, one file each, under the same names.
 * Its first use: porting Consed to Windows with its own Motif code unchanged (the Consed 29 Motif
 * line, tier 3b). Consed was written by David Gordon in Phil Green's group at the University of
 * Washington (Department of Genome Sciences). With thanks to the University of Washington, and
 * to Phil Green, David Gordon and Brent Ewing, whose permission to port Consed made all of this
 * possible. Consed first came to its author in Gerard McNeil's bioinformatics course at York
 * College, City University of New York -- a course its author then dropped.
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
// qrhi_on_hwnd_qt.cpp -- see qrhi_on_hwnd_qt.h (in qt/: the Win32 side includes no Qt header, check_headers.cmake)
#include "qrhi_on_hwnd_qt.h"

#include <QGuiApplication>
#include <QImage>
#include <QRegion>
#include <QWindow>

#include "app_qt.h"
#include "rhipresent_qt.h"

namespace cowx11 {
namespace be {

namespace {

class QrhiOnHwnd : public win32rhi::Presenter {
public:
    QrhiOnHwnd(QWindow* w) : window(w), presenter(new RhiPresenter(w)) {}
    ~QrhiOnHwnd() override
    {
        delete presenter;   // its swap chain first
        delete window;      // a foreign window: Qt leaves the HWND alone
    }
    win32rhi::Result present(const win32rhi::Image& img, int, int, const win32rhi::Rect* dirty, int n, uint32_t) override
    {
        return show(img, dirty, n, nullptr);
    }
    bool setHdr(const win32rhi::Hdr& h) override { return presenter->setHdr(h.on, h.sdrWhite, h.peak); }
    bool canDraw() const override { return RhiPresenter::canDraw(); }
    int maxSamples() const override { return RhiPresenter::maxSamples(); }
    win32rhi::Result presentDrawn(const win32rhi::Image& img, int, int, const win32rhi::Rect* dirty, int n, uint32_t,
                                  const win32rhi::Drawn& drawn) override
    {
        return show(img, dirty, n, &drawn);
    }

private:
    // RhiPresenter stretches the picture over the whole client area (the window's size is read from the HWND by Qt's swap
    // chain); the client area beyond the picture is at most the rounding of the scale, so `fill` has nothing to fill
    win32rhi::Result show(const win32rhi::Image& img, const win32rhi::Rect* dirty, int n, const win32rhi::Drawn* drawn)
    {
        if (!img.pixels || img.width <= 0 || img.height <= 0)
            return win32rhi::Result::Failed;
        // the surface's own pixels, not copied: 0x00RRGGBB a pixel, as QImage::Format_RGB32
        const QImage q(reinterpret_cast<const uchar*>(img.pixels), img.width, img.height, img.stride * 4, QImage::Format_RGB32);
        QRegion changed;
        if (n < 0 || !dirty) {
            changed = QRect(0, 0, img.width, img.height);
        } else {
            for (int i = 0; i < n; ++i)
                changed += QRect(dirty[i].x, dirty[i].y, dirty[i].w, dirty[i].h);
        }
        if (presenter->present(q, changed, drawn))
            return win32rhi::Result::Ok;
        // false and QRhi still on: it lost its device and made it again (qt/rhipresent_qt.cpp, at most 3 times a run), and this
        // frame went nowhere -- once more, all of it.  false and QRhi off: it has stopped; backend_win32.cpp's rhiGone() shows
        // the windows by GDI from then on
        if (rhiPresenting() && presenter->present(q, QRect(0, 0, img.width, img.height), drawn))
            return win32rhi::Result::Ok;
        return win32rhi::Result::Failed;
    }

    QWindow* window;
    RhiPresenter* presenter;
};

}  // namespace

bool qrhiWin32Start(std::string& why)
{
    qtAppInit();   // qt/app_qt.cpp: the program's own QGuiApplication, or one made here (qt/ensure_app_qt.h)
    if (!qobject_cast<QGuiApplication*>(QCoreApplication::instance())) {
        why = "no QGuiApplication";
        return false;
    }
    if (!rhiPresenting()) {
        why = qrhiInfo();   // "QPainter (<what was not possible>)": the QRhi's own words
        return false;
    }
    return true;
}

const char* qrhiWin32Info() { return qrhiInfo(); }

win32rhi::Api qrhiWin32Api()
{
    const std::string n = rhiApiName();
    if (n == "Direct3D 11") return win32rhi::Api::D3D11;
    if (n == "Direct3D 12") return win32rhi::Api::D3D12;
    if (n == "Vulkan") return win32rhi::Api::Vulkan;
    if (n == "OpenGL") return win32rhi::Api::OpenGL;
    if (n == "Metal") return win32rhi::Api::Metal;
    return win32rhi::Api::None;
}

win32rhi::Presenter* qrhiWin32CreatePresenter(void* hwnd, std::string& why)
{
    QWindow* w = QWindow::fromWinId(reinterpret_cast<WId>(hwnd));
    if (!w) {
        why = "Qt could not take the window (QWindow::fromWinId)";
        return nullptr;
    }
    w->setSurfaceType(rhiSurfaceType());
    rhiPrepareWindow(w);
    return new QrhiOnHwnd(w);
}

}  // namespace be
}  // namespace cowx11
