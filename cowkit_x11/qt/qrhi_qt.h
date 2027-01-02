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
// qrhi_qt.h -- CowKit 0.39.19, requested by Forrest Cowcat ("qt5 现在都有rhi了 不接上mine 感觉猫生不完整"): QRhi, from Qt 6.6+
// (public) or from Qt 5.15: made public by not_cowkit's apply_qrhi_public.py, or the private one of a stock Qt 5.15.  The names that
// changed between the two.
#ifndef COWKIT_X11_QT_QRHI_QT_H
#define COWKIT_X11_QT_QRHI_QT_H

#include <QtGlobal>
#include <QtGui/qtguiglobal.h>

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <rhi/qrhi.h>
#ifdef Q_OS_WIN
#define COWKIT_X11_QRHI_D3D11
#endif
#if QT_CONFIG(vulkan)
#define COWKIT_X11_QRHI_VULKAN
#endif
#else
#if QT_CONFIG(vulkan) && __has_include(<vulkan/vulkan.h>)
#define COWKIT_X11_QRHI_VULKAN
#endif
#if __has_include(<QtGui/qrhi.h>)
#include <QtGui/qrhi.h>
#if QT_CONFIG(opengl)
#include <QtGui/qrhigles2.h>
#endif
#ifdef COWKIT_X11_QRHI_VULKAN
#include <QtGui/qrhivulkan.h>
#endif
#ifdef Q_OS_WIN
#include <QtGui/qrhid3d11.h>
#define COWKIT_X11_QRHI_D3D11
#elif defined(Q_OS_CYGWIN) && __has_include(<QtGui/qrhid3d11.h>)   // [patched] 0.39.26, requested by Forrest Cowcat: a Cygwin program too, when its Qt has Windows' own windows (not_cowkit's qt5152_cygwin)
#include <QtGui/qrhid3d11.h>
#define COWKIT_X11_QRHI_D3D11
#endif
#else
#include <private/qrhi_p.h>
#if QT_CONFIG(opengl)
#include <private/qrhigles2_p.h>
#endif
#ifdef COWKIT_X11_QRHI_VULKAN
#include <private/qrhivulkan_p.h>
#endif
#ifdef Q_OS_WIN
#include <private/qrhid3d11_p.h>
#define COWKIT_X11_QRHI_D3D11
#endif
#endif
#endif

#include <string>

namespace cowx11 {
namespace be {

template <class R> bool makeIt(R* r)          // the resource itself, on the device
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return r->create();
#else
    return r->build();
#endif
}
inline bool makeOrResize(QRhiSwapChain* s)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return s->createOrResize();
#else
    return s->buildOrResize();
#endif
}
// the graphics card's name; onCpu: a renderer that says it has none (rhipresent_qt.cpp)
std::string rhiDevice(QRhi*, bool* onCpu = nullptr);

}  // namespace be
}  // namespace cowx11

#endif
