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
// win32present_qt.cpp -- [patched] CowKit 0.39.29, requested by Forrest Cowcat: see win32present_qt.h.
#include "win32present_qt.h"

#ifdef COWKIT_X11_QT_WIN32RHI

#include "hwnd_qt.h"
#include "rhipresent_qt.h"                  // savedPresenter()
#include "../core/backend_draw.h"           // drawInfo()
#include "../present/choose_win32rhi.h"

#include <QByteArray>
#include <QGuiApplication>
#include <QString>
#include <QWindow>

#include <cmath>
#include <cstdio>
#include <vector>

namespace cowx11 {
namespace be {

namespace {

bool decided = false;
bool took = false;       // chosen at the start
bool running = false;    // and still presenting
std::string info;
void (*stoppedHandler)() = nullptr;
long presents = 0, testFail = -1;   // COWKIT_X11_RHI_TEST_FAIL=<n>: after n presents the next one counts as failed
bool trace = false;

void decide()
{
    decided = true;
    const std::string family = envLower("COWKIT_X11_PRESENT");
    const std::string rhi = envLower("COWKIT_X11_RHI");
    bool want = family == "win32rhi";
    if (family.empty() || family == "auto") {
        want = rhi == "d3d9";
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
        want = want || rhi == "d3d12";
#endif
    } else if (!want && family != "qt") {
        std::fprintf(stderr, "cowkit_x11: COWKIT_X11_PRESENT=%s: win32rhi, qt or auto; taken as auto\n", family.c_str());
    }
    if (!want)
        return;
    if (!qtWindowsAreHwnds()) {
        std::fprintf(stderr, "cowkit_x11: Win32RHI was asked for, but this Qt's windows are not Windows' own (platform %s): Qt presents\n",
                     QGuiApplication::platformName().toLocal8Bit().constData());
        return;
    }
    const Win32RhiChoice c = chooseWin32Rhi(rhi, savedPresenter(), envLower("COWKIT_X11_RHI_SOFTWARE") == "1", envLower("COWKIT_X11_RHI_TEST_REFUSE"));
    if (!c.on) {
        std::string why = c.envOff ? "COWKIT_X11_RHI=off" : c.envUnknown ? "COWKIT_X11_RHI=" + rhi + ": not in this build"
                          : c.savedOff ? "off: chosen in the menu" : c.note + c.notPossible;
        std::fprintf(stderr, "cowkit_x11: Win32RHI was asked for and does not present (%s): Qt presents\n", why.c_str());
        return;
    }
    took = running = true;
    const std::string tf = envLower("COWKIT_X11_RHI_TEST_FAIL");
    if (!tf.empty())
        testFail = std::atol(tf.c_str());
    trace = envLower("COWKIT_X11_RHI_TRACE") == "1";
    info = std::string(win32rhi::info()) + " (" + c.note + c.notPossible + (c.forced ? "COWKIT_X11_RHI=" + rhi + "; " : "") +
           "Qt windows, presented by Win32RHI; drawing: " + drawInfo() + ")";
    std::fprintf(stderr, "cowkit_x11: windows presented by %s\n", info.c_str());
}

void stop(const std::string& why)
{
    if (!running)
        return;
    running = false;
    info = "QPainter (Win32RHI stopped: " + why + "; Qt windows)";
    std::fprintf(stderr, "cowkit_x11: windows presented by %s\n", info.c_str());
    if (stoppedHandler)
        stoppedHandler();
}

}  // namespace

bool win32Presenting()
{
    if (!decided)
        decide();
    return running;
}

bool win32Took()
{
    if (!decided)
        decide();
    return took;
}

const char* win32PresentInfo() { return info.c_str(); }
std::string win32ApiName() { return win32rhi::displayName(win32rhi::started()); }
void setWin32StoppedHandler(void (*f)()) { stoppedHandler = f; }

Win32Presenter::~Win32Presenter()
{
    delete p_;
}

// [patched] 0.39.31, requested by Forrest Cowcat ("两者各取所邪"): as win32rhi/qt/rhi_qt.cpp's Window does it -- Qt is about to destroy
// the native window (it makes a new one when flags change, or the window moves to another kind of screen): the swap chain
// on the old HWND goes first; the next present makes one on the new HWND
void Win32Presenter::windowGone()
{
    delete p_;
    p_ = nullptr;
    lastW_ = lastH_ = lastImgW_ = lastImgH_ = -1;
}

bool Win32Presenter::present(const QImage& img, const QRegion& dirty)
{
    if (!running || img.isNull())
        return false;
    std::string why;
    bool all = false;
    if (!p_) {
        p_ = win32rhi::createPresenter(reinterpret_cast<void*>(w_->winId()), why);
        if (!p_) {
            stop(why);
            return false;
        }
        all = true;
    }
    // the window's inside in screen pixels: the picture fills it
    const qreal dpr = w_->devicePixelRatio();
    const int dstW = (int)std::lround(w_->width() * dpr), dstH = (int)std::lround(w_->height() * dpr);
    if (dstW <= 0 || dstH <= 0)
        return true;
    if (dstW != lastW_ || dstH != lastH_ || img.width() != lastImgW_ || img.height() != lastImgH_)
        all = true;
    // the drawing part's pictures are 32 bits a pixel, 0x00RRGGBB (core/backend_draw.h); anything else is made so
    const QImage rgb = img.format() == QImage::Format_RGB32 || img.format() == QImage::Format_ARGB32 ? img : img.convertToFormat(QImage::Format_RGB32);
    win32rhi::Image im;
    im.pixels = reinterpret_cast<const uint32_t*>(rgb.constBits());
    im.width = rgb.width();
    im.height = rgb.height();
    im.stride = (int)(rgb.bytesPerLine() / 4);
    std::vector<win32rhi::Rect> rects;
    if (!all)
        for (const QRect& r : dirty & QRect(0, 0, rgb.width(), rgb.height()))
            rects.push_back(win32rhi::Rect{ r.x(), r.y(), r.width(), r.height() });
    win32rhi::Result r = p_->present(im, dstW, dstH, rects.data(), all ? -1 : (int)rects.size(), 0xffffffu);
    ++presents;
    if (trace)
        std::fprintf(stderr, "cowkit_x11 win32rhi (Qt window): present %ld %dx%d -> %dx%d dirty %d -> %d\n", presents, im.width, im.height,
                     dstW, dstH, all ? -1 : (int)rects.size(), (int)r);
    if (r == win32rhi::Result::Ok && testFail >= 0 && presents > testFail) {
        testFail = -1;
        r = win32rhi::Result::Failed;   // tests only
    }
    if (r != win32rhi::Result::Ok) {
        stop(r == win32rhi::Result::DeviceLost ? "the device was lost" : "a present failed");
        return false;
    }
    lastW_ = dstW;
    lastH_ = dstH;
    lastImgW_ = im.width;
    lastImgH_ = im.height;
    return true;
}

}  // namespace be
}  // namespace cowx11

#endif   // COWKIT_X11_QT_WIN32RHI
