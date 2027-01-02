/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
 * input through a backend (Qt 6 in cowkit_x11/qt; a Win32 one is planned).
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
// rhipresent_qt.cpp -- CowKit 0.37.7: presenting a window's X picture through QRhi (see the .h).
// Written for cowkit_x11 against QRhi's public API (Qt 6.6+); no Qt source in it.
// [patched] 0.37.8, requested by Forrest Cowcat: MSVC /W4 /O2 reported C4702 "unreachable code" twice
// in Qt 6.12's own QtCore\qnumeric.h (lines 115 and 395) when it compiled this file (Consed
// qt3b_m6_01, build_x64.log) -- inline Qt helpers whose compile-time-only branch the optimizer
// drops, pulled in through rhi/qrhi.h.  Not this file's code and nothing to change in it, so C4702
// alone is switched off for Qt's headers only: on before the first Qt header (C4702 is a code-
// generation warning, so the state where a function is *defined* counts), back on after the last.
// Every other warning in Qt's headers, and every warning in this file's own code, stays on.
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4702)
#endif
#include "rhipresent_qt.h"
#include "win32present_qt.h"   // [patched] 0.39.29, requested by Forrest Cowcat: when Win32RHI presents the Qt windows, QRhi stays off
#include "enlarge_qt.h"   // [patched] 0.39.14, requested by Forrest Cowcat

#include <QByteArray>
#include <QFile>
#include <QGuiApplication>
#include <QSettings>   // [patched] 0.37.10, requested by Forrest Cowcat: the saved choice
#include <QWindow>

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

#ifdef COWKIT_X11_RHI
#include <QOffscreenSurface>
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)   // [patched] 0.39.19
#if QT_CONFIG(opengl)
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#endif
#endif
#include "qrhi_qt.h"   // [patched] 0.39.19: Qt 6's or Qt 5.15's
#include "hwnd_qt.h"   // [patched] 0.39.26
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0) && defined(COWKIT_X11_QRHI_D3D11)
#include "d3d11name_qt5.h"
#endif
#include "rhidraw_qt.h"   // 0.37.35.17
#ifdef COWKIT_X11_QRHI_VULKAN
#include <QVersionNumber>
#include <QVulkanInstance>
#include <QVulkanFunctions>
#endif
#endif
#ifdef _MSC_VER
#pragma warning(pop)   // [patched] 0.37.8: C4702 back on for this file's own code
#endif

#ifdef COWKIT_X11_RHI   // [patched] 0.37.20: only where it is used (a build without QRhi warned "defined but not used")
static void initCowkitX11RhiResources()
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    Q_INIT_RESOURCE(cowkit_x11_rhi);
#else
    Q_INIT_RESOURCE(cowkit_x11_rhi_qt5);   // [patched] 0.39.19: Qt 5.15 reads an older form of .qsb
#endif
}
#endif

namespace cowx11 {
namespace be {

namespace {
bool decided = false;
#ifdef COWKIT_X11_RHI
bool useRhi = false;   // [patched] 0.37.20: QRhi builds only (see above)
#endif
std::string info = "QPainter";

// [patched] 0.37.10, requested by Forrest Cowcat: where the program keeps the user's choice (CowkitX11SetSettings):
// QSettings(organization, application), key "rhiBackend" -- the Consed Qt 6 line's own key and
// values ("", off, d3d11, d3d12, vulkan, opengl, metal).  COWKIT_X11_SETTINGS_INI=<file> puts it in
// that ini file instead (tests, so they never touch the user's own setting).
#ifndef COWKIT_X11_WIN32_WINDOWS_QRHI   // [patched] 0.39.34: with Win32 windows the settings are win32/backend_win32.cpp's
QString settingsOrganization, settingsApplication;
std::string preferred;   // [patched] 0.37.35.08

QSettings* openSettings()
{
    const QByteArray ini = qgetenv("COWKIT_X11_SETTINGS_INI");
    if (!ini.isEmpty())
        return new QSettings(QString::fromLocal8Bit(ini), QSettings::IniFormat);
    if (settingsOrganization.isEmpty())
        return nullptr;
    return new QSettings(settingsOrganization, settingsApplication);
}
#endif
}

#ifndef COWKIT_X11_WIN32_WINDOWS_QRHI

void setSettings(const char* organization, const char* application)
{
    settingsOrganization = QString::fromUtf8(organization ? organization : "");
    settingsApplication = QString::fromUtf8(application ? application : "");
}

// [patched] 0.37.35.08, requested by Forrest Cowcat
void preferPresenter(const char* key)
{
    preferred = QString::fromUtf8(key ? key : "").trimmed().toLower().toStdString();
    if (preferred == "auto")
        preferred.clear();
}

#endif

// [patched] 0.39.31, requested by Forrest Cowcat ("有现成方案的 不做"): an environment variable, trimmed, lower case.  This file and
// qt/win32present_qt.cpp each had the line
std::string envLower(const char* name)
{
    return QString::fromLocal8Bit(qgetenv(name)).trimmed().toLower().toStdString();
}

#ifndef COWKIT_X11_WIN32_WINDOWS_QRHI
std::string savedPresenter()
{
    if (!preferred.empty())
        return preferred;
    QSettings* s = openSettings();
    if (!s)
        return std::string();
    const std::string v = s->value(QStringLiteral("rhiBackend")).toString().trimmed().toLower().toStdString();
    delete s;
    return v;
}

void setSavedPresenter(const char* key)
{
    QSettings* s = openSettings();
    if (!s)
        return;
    s->setValue(QStringLiteral("rhiBackend"), QString::fromUtf8(key ? key : ""));
    s->sync();
    delete s;
    fprintf(stderr, "cowkit_x11: graphics API for the next start: %s\n", key && *key ? key : "automatic");
}

const char* presenterKeys()
{
#ifndef COWKIT_X11_RHI
    return "";
#else
    // the APIs this build can use (as the Consed Qt 6 line's Graphics API menu lists them)
    static const std::string keys = [] {
        std::string k;
#if defined(COWKIT_X11_QRHI_D3D11)   // [patched] 0.39.26, requested by Forrest Cowcat: a Cygwin program too, when its Qt has Windows' own windows
        if (qtWindowsAreHwnds())
            k += "d3d11 d3d12 ";
#elif defined(Q_OS_MACOS) || defined(Q_OS_IOS)
        k += "metal ";
#endif
#ifdef COWKIT_X11_QRHI_VULKAN
        k += "vulkan ";
#endif
#if QT_CONFIG(opengl)
        k += "opengl ";
#endif
        if (!k.empty())
            k.pop_back();
        return k;
    }();
    return keys.c_str();
#endif
}
#endif   // COWKIT_X11_WIN32_WINDOWS_QRHI

#ifndef COWKIT_X11_RHI

bool rhiPresenting()
{
    if (win32Took())   // [patched] 0.39.29
        return false;
    if (!decided) {
        decided = true;
        info = "QPainter (built without COWKIT_X11_RHI)";
        fprintf(stderr, "cowkit_x11: windows presented by %s\n", info.c_str());
    }
    return false;
}
QSurface::SurfaceType rhiSurfaceType() { return QSurface::RasterSurface; }
void rhiPrepareWindow(QWindow*) {}
#ifndef COWKIT_X11_WIN32_WINDOWS_QRHI
const char* presentInfo()
{
#ifdef COWKIT_X11_QT_WIN32RHI
    if (win32Took())   // [patched] 0.39.29
        return win32PresentInfo();
#endif
    rhiPresenting();
    return info.c_str();
}
#endif
// [patched] 0.39.34, requested by Forrest Cowcat: the QRhi's own line ("Direct3D 11 on <device>", or why not), for a window part
// that has a presentInfo() of its own (qt/qrhi_on_hwnd_qt.cpp)
const char* qrhiInfo()
{
    rhiPresenting();
    return info.c_str();
}
void rhiForWidgets() { rhiPresenting(); }   // 0.37.42.00

struct RhiPresenter::Impl {};
RhiPresenter::RhiPresenter(QWindow*) : d(nullptr) {}
RhiPresenter::~RhiPresenter() {}
bool RhiPresenter::present(const QImage&, const QRegion&, const win32rhi::Drawn*) { return false; }
bool RhiPresenter::presentFrame(const QImage&, const QRegion&, const win32rhi::Drawn*) { return false; }
bool RhiPresenter::canDraw() { return false; }
int RhiPresenter::maxSamples() { return 1; }
void setRhiStoppedHandler(void (*)()) {}
std::string rhiApiName() { return "QPainter"; }
bool rhiCanHdr() { return false; }
bool RhiPresenter::setHdr(bool on, float, float) { return !on; }
void RhiPresenter::setVsync(bool) {}
void RhiPresenter::releaseResources() {}

#else

namespace {

// [patched] 0.39.34: with Win32 windows this file is one presenter among backend_win32.cpp's, which says the line about the windows
#ifdef COWKIT_X11_WIN32_WINDOWS_QRHI
const char kSays[] = "cowkit_x11: Qt's QRhi, for the Win32 windows: %s\n";
#else
const char kSays[] = "cowkit_x11: windows presented by %s\n";
#endif
QRhi::Implementation impl = QRhi::Null;
QRhi* rhi = nullptr;
[[maybe_unused]] QOffscreenSurface* fallbackSurface = nullptr;   // OpenGL
#ifdef COWKIT_X11_QRHI_VULKAN
QVulkanInstance* vulkan = nullptr;
#endif
QShader vertShader, fragShader, hdrShader;   // [patched] 0.37.35.08: + hdrShader
// [patched] 0.37.20 (3b, as 3a's Win32RHI since 0.37.18), requested by Forrest Cowcat (15:55 "这三个 每一项两边要一致"):
// run-time fallback -- a lost device is made again (at most 3 times a run), any other failure (or a
// device that cannot be made again) stops QRhi and every window goes on with QPainter
int restarts = 0;
long presents = 0, testLose = -1, testFail = -1;   // COWKIT_X11_RHI_TEST_LOSE / _FAIL (tests only)
void (*stoppedHandler)() = nullptr;               // backend_qt: switch the windows to QPainter
QRhiBuffer* quad = nullptr;          // 4 vertices: position, texture coordinate
bool quadUploaded = false;
QRhiSampler* sampler = nullptr;
std::shared_ptr<RhiDrawShared> drawing;   // [patched] 0.37.35.17: "drawn by the GPU"; made when first asked for
bool drawingAsked = false, drawingFailed = false;
std::vector<RhiPresenter*> presenters;

QString envValue(const char* name)
{
    return QString::fromStdString(envLower(name));   // [patched] 0.39.31: one place reads it (above)
}

QShader loadShader(const char* path)
{
    QFile f(QString::fromLatin1(path));
    return f.open(QIODevice::ReadOnly) ? QShader::fromSerialized(f.readAll()) : QShader();
}

const char* implName(QRhi::Implementation i)
{
    switch (i) {
    case QRhi::D3D11: return "Direct3D 11";
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    case QRhi::D3D12: return "Direct3D 12";
#endif
    case QRhi::Vulkan: return "Vulkan";
    case QRhi::OpenGLES2: return "OpenGL";
    case QRhi::Metal: return "Metal";
    default: return "?";
    }
}

const char* implKey(QRhi::Implementation i)
{
    switch (i) {
    case QRhi::D3D11: return "d3d11";
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    case QRhi::D3D12: return "d3d12";
#endif
    case QRhi::Vulkan: return "vulkan";
    case QRhi::OpenGLES2: return "opengl";
    case QRhi::Metal: return "metal";
    default: return "";
    }
}

bool implOfKey(const QString& k, QRhi::Implementation& i)
{
    if (k == QLatin1String("d3d11")) i = QRhi::D3D11;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    else if (k == QLatin1String("d3d12")) i = QRhi::D3D12;
#endif
    else if (k == QLatin1String("vulkan")) i = QRhi::Vulkan;
    else if (k == QLatin1String("opengl") || k == QLatin1String("gl")) i = QRhi::OpenGLES2;
    else if (k == QLatin1String("metal")) i = QRhi::Metal;
    else return false;
    return true;
}

// makes the QRhi for impl; nullptr when that API is not there
QRhi* makeRhi(QRhi::Implementation i)
{
    switch (i) {
#ifdef COWKIT_X11_QRHI_D3D11
    case QRhi::D3D11: {
        if (!qtWindowsAreHwnds())
            return nullptr;
        QRhiD3D11InitParams p;
        return QRhi::create(QRhi::D3D11, &p);
    }
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    case QRhi::D3D12: {
        QRhiD3D12InitParams p;
        return QRhi::create(QRhi::D3D12, &p);
    }
#endif
#endif
#ifdef COWKIT_X11_QRHI_VULKAN
    case QRhi::Vulkan: {
        if (!vulkan) {
            vulkan = new QVulkanInstance;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
            vulkan->setExtensions(QRhiVulkanInitParams::preferredInstanceExtensions());
#else
            vulkan->setExtensions(QByteArrayList() << "VK_KHR_get_physical_device_properties2");
#endif
            vulkan->setApiVersion(QVersionNumber(1, 0));   // (0 is not a valid Vulkan API version)
            if (!vulkan->create()) {
                delete vulkan;
                vulkan = nullptr;
                return nullptr;
            }
        }
        QRhiVulkanInitParams p;
        p.inst = vulkan;
        return QRhi::create(QRhi::Vulkan, &p);
    }
#endif
#if QT_CONFIG(opengl)
    case QRhi::OpenGLES2: {
        if (!fallbackSurface)
            fallbackSurface = QRhiGles2InitParams::newFallbackSurface();
        QRhiGles2InitParams p;
        p.fallbackSurface = fallbackSurface;
        return QRhi::create(QRhi::OpenGLES2, &p);
    }
#endif
#if defined(Q_OS_MACOS) || defined(Q_OS_IOS)
    case QRhi::Metal: {
        QRhiMetalInitParams p;
        return QRhi::create(QRhi::Metal, &p);
    }
#endif
    default:
        return nullptr;
    }
}

// a renderer on the CPU: QPainter is as fast there and simpler.  OpenGL does not always say
// CpuDevice, so the known names count too (as the Consed Qt 6 line does)
bool isSoftware(QRhi* r)
{
    bool cpu = false;
    const QString n = QString::fromStdString(rhiDevice(r, &cpu)).toLower();
    if (cpu)
        return true;
    return n.contains(QLatin1String("llvmpipe")) || n.contains(QLatin1String("softpipe")) ||
           n.contains(QLatin1String("swiftshader")) || n.contains(QLatin1String("basic render")) ||
           n.contains(QLatin1String("warp")) || n.contains(QLatin1String("software"));
}

QRhi::Implementation platformDefault()
{
#if defined(Q_OS_WIN)
    return QRhi::D3D11;
#elif defined(Q_OS_CYGWIN) && defined(COWKIT_X11_QRHI_D3D11)   // [patched] 0.39.26, requested by Forrest Cowcat: a Cygwin program too, when its Qt has Windows' own windows
    return qtWindowsAreHwnds() ? QRhi::D3D11 : QRhi::OpenGLES2;
#elif defined(Q_OS_MACOS) || defined(Q_OS_IOS)
    return QRhi::Metal;
#elif defined(Q_OS_ANDROID)
    return QRhi::Vulkan;   // [patched] 0.37.42.00: as Consed's Qt 6 GUI there
#else
    return QRhi::OpenGLES2;
#endif
}

void decide()
{
    decided = true;
    initCowkitX11RhiResources();
    QString want = envValue("COWKIT_X11_RHI");
    // [patched] 0.37.10, requested by Forrest Cowcat: without COWKIT_X11_RHI, the choice saved in the program's
    // menu (as the Consed Qt 6 line: CONSED_RHI first, then the menu's choice).
    // [patched] 0.37.20, requested by Forrest Cowcat (15:55, the same rules as 3a's Win32RHI): what to try, in order --
    // COWKIT_X11_RHI=<api> (forced): that API alone; the menu's choice: it, then the others; automatic:
    // the platform's default, then the others (this build's list, presenterKeys); an API counts as not
    // possible when it cannot be made or is only a software renderer (COWKIT_X11_RHI_SOFTWARE=1 allows
    // that); none possible: QPainter.  The line says what was not possible and why.
    bool fromMenu = false;
    if (want.isEmpty()) {
        const std::string saved = savedPresenter();
        if (!saved.empty()) {
            want = QString::fromStdString(saved);
            fromMenu = true;
            fprintf(stderr, "cowkit_x11: graphics API from the menu: %s\n", saved.c_str());
        }
    }
    const bool forced = !fromMenu && !want.isEmpty() && want != QLatin1String("auto");
    const QString platform = QGuiApplication::platformName();
    const std::string tl = envValue("COWKIT_X11_RHI_TEST_LOSE").toStdString(), tf = envValue("COWKIT_X11_RHI_TEST_FAIL").toStdString();
    if (!tl.empty())
        testLose = std::atol(tl.c_str());
    if (!tf.empty())
        testFail = std::atol(tf.c_str());
    if (want == QLatin1String("off") || want == QLatin1String("0") || want == QLatin1String("no")) {
        info = fromMenu ? "QPainter (off: chosen in the menu)" : "QPainter (COWKIT_X11_RHI=off)";
    } else if (platform == QLatin1String("offscreen") || platform == QLatin1String("minimal")) {
        info = "QPainter (" + platform.toStdString() + " platform: no windows on a screen)";
    } else {
        vertShader = loadShader(":/cowkit_x11/rhi/present.vert.qsb");
        fragShader = loadShader(":/cowkit_x11/rhi/present.frag.qsb");
        hdrShader = loadShader(":/cowkit_x11/rhi/hdr.frag.qsb");   // [patched] 0.37.35.08
        // the build's APIs, the platform's default first
        std::vector<QRhi::Implementation> all(1, platformDefault());
        for (const QString& k : QString::fromLatin1(presenterKeys()).split(QLatin1Char(' '), Qt::SkipEmptyParts)) {
            QRhi::Implementation i;
            if (implOfKey(k, i) && i != all[0])
                all.push_back(i);
        }
        std::vector<QRhi::Implementation> order;
        std::string notPossible;
        QRhi::Implementation asked = QRhi::Null;   // [patched] 0.37.21: set by implOfKey when known (MSVC C4701)
        const bool known = !want.isEmpty() && want != QLatin1String("auto") && implOfKey(want, asked);
        if (forced) {
            if (known)
                order.push_back(asked);
            else
                notPossible = "COWKIT_X11_RHI=" + want.toStdString() + ": not in this build; ";
        } else {
            if (known)
                order.push_back(asked);
            else if (fromMenu)
                notPossible = "saved \"" + want.toStdString() + "\" is not in this build: automatic; ";
            for (QRhi::Implementation i : all)
                if (!known || i != asked)
                    order.push_back(i);
        }
        const QString refuse = envValue("COWKIT_X11_RHI_TEST_REFUSE");   // tests only: as if that API could not start
        const bool software = envValue("COWKIT_X11_RHI_SOFTWARE") == QLatin1String("1");
        if (!vertShader.isValid() || !fragShader.isValid()) {
            info = "QPainter (the presenter's shaders did not load)";
        } else {
            for (QRhi::Implementation i : order) {
                if (!refuse.isEmpty() && refuse == QLatin1String(implKey(i))) {
                    notPossible += std::string(implName(i)) + " not possible: refused for the test (COWKIT_X11_RHI_TEST_REFUSE); ";
                    continue;
                }
                rhi = makeRhi(i);
                if (!rhi) {
                    notPossible += std::string(implName(i)) + " not possible: not available; ";
                    continue;
                }
                if (isSoftware(rhi) && !software) {
                    notPossible += std::string(implName(i)) + " not possible: only a software renderer here (" +
                                   rhiDevice(rhi) + "); ";
                    delete rhi;
                    rhi = nullptr;
                    continue;
                }
                impl = i;
                useRhi = true;
                break;
            }
            if (forced && known)
                notPossible += "COWKIT_X11_RHI=" + want.toStdString() + "; ";
            if (notPossible.size() >= 2)
                notPossible.resize(notPossible.size() - 2);
            if (useRhi)
                info = std::string("QRhi: ") + implName(impl) + " on " + rhiDevice(rhi) +
                       (notPossible.empty() ? "" : " (" + notPossible + ")");
            else
                info = "QPainter (" + (notPossible.empty() ? std::string("no graphics API") : notPossible) + ")";
        }
    }
    fprintf(stderr, kSays, info.c_str());
}

void dropShared()
{
    drawing.reset();
    drawingAsked = false;
    delete quad;
    quad = nullptr;
    quadUploaded = false;
    delete sampler;
    sampler = nullptr;
}

// [patched] 0.37.20: QRhi stops for good -- everything made from it goes and the windows go on with QPainter
void stopRhi(const std::string& why)
{
    for (RhiPresenter* p : presenters)
        p->releaseResources();
    dropShared();
    delete rhi;
    rhi = nullptr;
    useRhi = false;
    info = std::string("QPainter (QRhi ") + implName(impl) + " stopped: " + why + ")";
    fprintf(stderr, kSays, info.c_str());
    if (stoppedHandler)
        stoppedHandler();
}

// the device is gone (driver update, TDR, a GPU taken away): everything made from the QRhi goes,
// a new QRhi of the same API is made, and each window makes its resources again on its next frame.
// [patched] 0.37.20, requested by Forrest Cowcat: at most 3 times a run (as 3a); after that, or when it cannot be made
// again, QPainter
void deviceLost()
{
    for (RhiPresenter* p : presenters)
        p->releaseResources();
    dropShared();
    delete rhi;
    rhi = nullptr;
    if (restarts >= 3) {
        stopRhi("the device was lost again (3 restarts already)");
        return;
    }
    ++restarts;
    rhi = makeRhi(impl);
    if (!rhi) {
        stopRhi("the device was lost and could not be made again");
        return;
    }
    info = std::string("QRhi: ") + implName(impl) + " on " + rhiDevice(rhi) +
           " (started again after: the device was lost)";
    fprintf(stderr, kSays, info.c_str());
}

}  // namespace

// [patched] 0.39.19: Qt 5.15's QRhi does not tell the card's name: asked of the API itself
std::string rhiDevice(QRhi* r, bool* onCpu)
{
    if (onCpu)
        *onCpu = false;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    if (onCpu)
        *onCpu = r->driverInfo().deviceType == QRhiDriverInfo::CpuDevice;
    return r->driverInfo().deviceName.toStdString();
#else
    std::string name;
#if QT_CONFIG(opengl)
    if (r->backend() == QRhi::OpenGLES2) {
        r->makeThreadLocalNativeContextCurrent();
        const auto* h = static_cast<const QRhiGles2NativeHandles*>(r->nativeHandles());
        if (h && h->context)
            if (const GLubyte* s = h->context->functions()->glGetString(GL_RENDERER))
                name = reinterpret_cast<const char*>(s);
    }
#endif
#ifdef COWKIT_X11_QRHI_VULKAN
    if (r->backend() == QRhi::Vulkan && vulkan) {
        const auto* h = static_cast<const QRhiVulkanNativeHandles*>(r->nativeHandles());
        if (h && h->physDev) {
            VkPhysicalDeviceProperties p;
            vulkan->functions()->vkGetPhysicalDeviceProperties(h->physDev, &p);
            name = p.deviceName;
            if (onCpu)
                *onCpu = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU;
        }
    }
#endif
#ifdef COWKIT_X11_QRHI_D3D11
    if (r->backend() == QRhi::D3D11) {
        const auto* h = static_cast<const QRhiD3D11NativeHandles*>(r->nativeHandles());
        if (h && h->dev)
            name = d3d11DeviceName(h->dev);
    }
#endif
    return name.empty() ? "a graphics card" : name;
#endif
}

bool rhiPresenting()
{
    if (win32Took())   // [patched] 0.39.29: Win32RHI has the windows (or had: QPainter after it)
        return false;
    if (!decided)
        decide();
    return useRhi;
}

// [patched] 0.37.42.00, requested by Forrest Cowcat: for the QWidget windows (backend_widget_qt.cpp).  The same decision as for
// QWindows; Qt Widgets then draws into its own backing store, and Qt sends that to the screen
// through its own QRhi of the API chosen (QT_WIDGETS_RHI, QT_WIDGETS_RHI_BACKEND: read by Qt when a
// window is made).  The QRhi made to find out goes again.
void rhiForWidgets()
{
    static bool done = false;
    if (done)
        return;
    done = true;
    if (!rhiPresenting())
        return;
    const std::string device = rhi ? rhiDevice(rhi) : std::string();
    delete rhi;
    rhi = nullptr;
    useRhi = false;
    if (qEnvironmentVariableIsEmpty("QT_WIDGETS_RHI")) {
        qputenv("QT_WIDGETS_RHI", "1");
        qputenv("QT_WIDGETS_RHI_BACKEND", implKey(impl));
    }
    info = std::string("Qt Widgets, QRhi: ") + implName(impl) + " on " + device;
    fprintf(stderr, "cowkit_x11: windows are QWidgets: %s\n", info.c_str());
}

void setRhiStoppedHandler(void (*f)()) { stoppedHandler = f; }

QSurface::SurfaceType rhiSurfaceType()
{
    switch (impl) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    case QRhi::D3D11: case QRhi::D3D12: return QSurface::Direct3DSurface;
#else
    case QRhi::D3D11: return QSurface::OpenGLSurface;   // Qt 5's word for "not a raster window"; no OpenGL is made
#endif
    case QRhi::Vulkan: return QSurface::VulkanSurface;
    case QRhi::OpenGLES2: return QSurface::OpenGLSurface;
    case QRhi::Metal: return QSurface::MetalSurface;
    default: return QSurface::RasterSurface;
    }
}

void rhiPrepareWindow(QWindow* w)
{
#ifdef COWKIT_X11_QRHI_VULKAN
    if (impl == QRhi::Vulkan && vulkan)
        w->setVulkanInstance(vulkan);
#endif
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0) && QT_CONFIG(opengl)
    if (impl == QRhi::OpenGLES2)
        w->setFormat(QRhiGles2InitParams::adjustedFormat());   // the context's: Qt 5 does not make them fit by itself
#endif
    (void)w;
}

#ifndef COWKIT_X11_WIN32_WINDOWS_QRHI
const char* presentInfo()
{
#ifdef COWKIT_X11_QT_WIN32RHI
    if (win32Took())   // [patched] 0.39.29
        return win32PresentInfo();
#endif
    rhiPresenting();
    return info.c_str();
}
#endif
// [patched] 0.39.34, requested by Forrest Cowcat: the QRhi's own line ("Direct3D 11 on <device>", or why not), for a window part
// that has a presentInfo() of its own (qt/qrhi_on_hwnd_qt.cpp)
const char* qrhiInfo()
{
    rhiPresenting();
    return info.c_str();
}

struct RhiPresenter::Impl {
    Enlarger enlarger;   // [patched] 0.39.14, requested by Forrest Cowcat
    QWindow* window = nullptr;
    QRhiSwapChain* sc = nullptr;
    QRhiRenderPassDescriptor* rp = nullptr;
    QRhiTexture* tex = nullptr;
    QRhiShaderResourceBindings* srb = nullptr;
    QRhiGraphicsPipeline* ps = nullptr;
    // [patched] 0.37.35.08
    QRhiBuffer* params = nullptr;       // the HDR shader's
    bool hdr = false, vsync = true;
    float sdrWhite = 1.0f, peak = 1.0f;
    std::unique_ptr<RhiDrawer> drawer;  // [patched] 0.37.35.17
    bool bgra = true;   // the texture is BGRA8 (QImage RGB32's own bytes); else RGBA8, converted
};

RhiPresenter::RhiPresenter(QWindow* w) : d(new Impl)
{
    d->window = w;
    presenters.push_back(this);
}

RhiPresenter::~RhiPresenter()
{
    releaseResources();
    for (size_t i = 0; i < presenters.size(); ++i)
        if (presenters[i] == this) {
            presenters.erase(presenters.begin() + (long)i);
            break;
        }
    delete d;
}

void RhiPresenter::releaseResources()
{
    d->drawer.reset();
    delete d->ps;  d->ps = nullptr;
    delete d->srb; d->srb = nullptr;
    delete d->params; d->params = nullptr;
    delete d->tex; d->tex = nullptr;
    delete d->sc;  d->sc = nullptr;   // before its render pass descriptor
    delete d->rp;  d->rp = nullptr;
}

// [patched] 0.37.35.08, requested by Forrest Cowcat
std::string rhiApiName() { return implName(impl); }
bool rhiCanHdr()
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return useRhi && (impl == QRhi::D3D11 || impl == QRhi::D3D12) && hdrShader.isValid();
#elif defined(COWKIT_X11_QT5_HDR)   // not_cowkit's Qt 5.15.2
    return useRhi && impl == QRhi::D3D11 && hdrShader.isValid();
#else
    return false;
#endif
}

bool RhiPresenter::setHdr(bool on, float sdrWhite, float peak)
{
    d->sdrWhite = sdrWhite;
    d->peak = peak > sdrWhite ? peak : sdrWhite;
    if (on == d->hdr)
        return true;
    if (on) {
        if (!rhi || !rhiCanHdr())
            return false;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0) || defined(COWKIT_X11_QT5_HDR)
        QRhiSwapChain* s = rhi->newSwapChain();
        s->setWindow(d->window);
        const bool ok = s->isFormatSupported(QRhiSwapChain::HDRExtendedSrgbLinear);
        delete s;
        if (!ok)
            return false;
#endif
    }
    releaseResources();   // another format: made again with the next frame
    d->hdr = on;
    return true;
}

void RhiPresenter::setVsync(bool on)
{
    if (on != d->vsync) {
        releaseResources();
        d->vsync = on;
    }
}

// [patched] 0.37.35.17, requested by Forrest Cowcat
bool RhiPresenter::canDraw()
{
    if (rhi && !drawingAsked && !drawingFailed) {
        drawingAsked = true;
        drawing = newRhiDraw(rhi);
    }
    return rhi && drawing && !drawingFailed;
}
int RhiPresenter::maxSamples() { return canDraw() ? rhiDrawSamples(*drawing) : 1; }

bool RhiPresenter::present(const QImage& img, const QRegion& dirtyIn, const win32rhi::Drawn* drawn)
{
    if (!rhi || img.isNull())
        return false;
    const bool ok = presentFrame(img, dirtyIn, drawn);
    if (!ok || !rhi)
        return false;
    // [patched] 0.37.20: test switches (as 3a's): the present after the n-th counts as a lost device / a failure
    ++presents;
    if (testLose >= 0 && presents > testLose) {
        testLose = -1;
        deviceLost();
        return false;
    }
    if (testFail >= 0 && presents > testFail) {
        testFail = -1;
        stopRhi("a present failed");
        return false;
    }
    return true;
}

bool RhiPresenter::presentFrame(const QImage& picture, const QRegion& dirtyIn, const win32rhi::Drawn* drawn)
{
    QImage img = picture;
    QRegion dirty = dirtyIn;
    if (!d->sc) {
        d->sc = rhi->newSwapChain();
        d->sc->setWindow(d->window);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0) || defined(COWKIT_X11_QT5_HDR)
        if (d->hdr)   // [patched] 0.37.35.08
            d->sc->setFormat(QRhiSwapChain::HDRExtendedSrgbLinear);
#endif
        if (!d->vsync)
            d->sc->setFlags(QRhiSwapChain::NoVSync);
        d->rp = d->sc->newCompatibleRenderPassDescriptor();
        d->sc->setRenderPassDescriptor(d->rp);
        if (!makeOrResize(d->sc)) {
            releaseResources();
            if (!d->window->size().isEmpty())
                stopRhi("its swap chain could not be made");   // [patched] 0.37.20
            return false;
        }
        dirty = QRect(QPoint(0, 0), img.size());
    } else if (d->sc->currentPixelSize() != d->sc->surfacePixelSize()) {
        if (!makeOrResize(d->sc))
            return false;
    }
    if (d->sc->currentPixelSize().isEmpty())
        return true;   // minimized or not shown yet: nothing to draw into

    // [patched] 0.39.14, requested by Forrest Cowcat: at 125%, 150% ... the picture made at the screen's size (core/enlarge.h)
    const QSize pxNow = d->sc->currentPixelSize();
    if (!drawn && wantsEnlarger(d->window->devicePixelRatio()) && picture.size() == d->window->size()) {
        img = enlargedImage(d->enlarger, picture, pxNow, dirty);
        if (img.isNull())
            img = picture;
    }

    QRhi::FrameOpResult r = rhi->beginFrame(d->sc);
    if (r == QRhi::FrameOpSwapChainOutOfDate) {
        if (!makeOrResize(d->sc))
            return false;
        r = rhi->beginFrame(d->sc);
    }
    if (r == QRhi::FrameOpDeviceLost) {
        deviceLost();
        return false;
    }
    if (r == QRhi::FrameOpError) {
        stopRhi("a frame could not begin");   // [patched] 0.37.20
        return false;
    }
    if (r != QRhi::FrameOpSuccess)
        return false;

    QRhiResourceUpdateBatch* u = rhi->nextResourceUpdateBatch();
    // a strip over the whole window; texture (0,0) is the picture's top-left on every API, and
    // the top of the window is y = +1 where NDC has y up (all but Vulkan)
    static float v[16];
    if (!quad) {
        quad = rhi->newBuffer(QRhiBuffer::Immutable, QRhiBuffer::VertexBuffer, sizeof(v));
        makeIt(quad);
        sampler = rhi->newSampler(QRhiSampler::Nearest, QRhiSampler::Nearest, QRhiSampler::None,
                                  QRhiSampler::ClampToEdge, QRhiSampler::ClampToEdge);
        makeIt(sampler);
        quadUploaded = false;
    }
    if (!quadUploaded) {
        const float top = rhi->isYUpInNDC() ? 1.0f : -1.0f;
        const float data[16] = { -1.0f, top, 0.0f, 0.0f,   -1.0f, -top, 0.0f, 1.0f,
                                  1.0f, top, 1.0f, 0.0f,    1.0f, -top, 1.0f, 1.0f };
        for (int i = 0; i < 16; ++i)
            v[i] = data[i];
        u->uploadStaticBuffer(quad, v);
        quadUploaded = true;
    }
    if (!d->tex || d->tex->pixelSize() != img.size()) {
        delete d->srb; d->srb = nullptr;
        delete d->tex;
        d->bgra = rhi->isTextureFormatSupported(QRhiTexture::BGRA8);
        const QRhiTexture::Format format = d->bgra ? QRhiTexture::BGRA8 : QRhiTexture::RGBA8;
        QRhiTexture::Flags flags;
        if (canDraw() && rhi->isTextureFormatSupported(format, QRhiTexture::RenderTarget))
            flags = QRhiTexture::RenderTarget;   // [patched] 0.37.35.17: drawn on too
        d->tex = rhi->newTexture(format, img.size(), 1, flags);
        if (!makeIt(d->tex)) {
            delete d->tex;
            d->tex = nullptr;
            rhi->endFrame(d->sc);
            return false;
        }
        d->srb = rhi->newShaderResourceBindings();
        if (d->hdr) {   // [patched] 0.37.35.08
            if (!d->params) {
                d->params = rhi->newBuffer(QRhiBuffer::Dynamic, QRhiBuffer::UniformBuffer, 16);
                makeIt(d->params);
            }
            d->srb->setBindings({ QRhiShaderResourceBinding::sampledTexture(
                                      1, QRhiShaderResourceBinding::FragmentStage, d->tex, sampler),
                                  QRhiShaderResourceBinding::uniformBuffer(
                                      2, QRhiShaderResourceBinding::FragmentStage, d->params) });
        } else {
            d->srb->setBindings({ QRhiShaderResourceBinding::sampledTexture(
                0, QRhiShaderResourceBinding::FragmentStage, d->tex, sampler) });
        }
        makeIt(d->srb);
        dirty = QRect(QPoint(0, 0), img.size());
        if (d->ps) {   // the pipeline's layout is the same; it is made against srb's layout
            delete d->ps;
            d->ps = nullptr;
        }
    }
    if (!d->ps) {
        d->ps = rhi->newGraphicsPipeline();
        d->ps->setTopology(QRhiGraphicsPipeline::TriangleStrip);
        d->ps->setShaderStages({ { QRhiShaderStage::Vertex, vertShader },
                                 { QRhiShaderStage::Fragment, d->hdr ? hdrShader : fragShader } });
        QRhiVertexInputLayout layout;
        layout.setBindings({ { 4 * sizeof(float) } });
        layout.setAttributes({ { 0, 0, QRhiVertexInputAttribute::Float2, 0 },
                               { 0, 1, QRhiVertexInputAttribute::Float2, 2 * sizeof(float) } });
        d->ps->setVertexInputLayout(layout);
        d->ps->setShaderResourceBindings(d->srb);
        d->ps->setRenderPassDescriptor(d->rp);
        if (!makeIt(d->ps)) {
            delete d->ps;
            d->ps = nullptr;
            rhi->endFrame(d->sc);
            return false;
        }
    }
    if (d->hdr) {   // [patched] 0.37.35.08: mode, SDR white, peak, the top byte says what may shine
        const float v4[4] = { 1.0f, d->sdrWhite, d->peak, 1.0f };
        u->updateDynamicBuffer(d->params, 0, sizeof v4, v4);
    }
    // the changed part of the picture into the texture (the rest stays from earlier frames)
    const QRect all(QPoint(0, 0), img.size());
    QList<QRhiTextureUploadEntry> entries;
    for (const QRect& rr : dirty) {
        const QRect rc = rr.intersected(all);
        if (rc.isEmpty())
            continue;
        QRhiTextureSubresourceUploadDescription desc;
        if (d->bgra) {
            desc = QRhiTextureSubresourceUploadDescription(img);
            desc.setSourceTopLeft(rc.topLeft());
            desc.setSourceSize(rc.size());
        } else {
            desc = QRhiTextureSubresourceUploadDescription(img.copy(rc).convertToFormat(QImage::Format_RGBA8888));
        }
        desc.setDestinationTopLeft(rc.topLeft());
        entries.append(QRhiTextureUploadEntry(0, 0, desc));
    }
    if (!entries.isEmpty()) {
        QRhiTextureUploadDescription up;
        up.setEntries(entries.cbegin(), entries.cend());
        u->uploadTexture(d->tex, up);
    }

    QRhiCommandBuffer* cb = d->sc->currentFrameCommandBuffer();
    // [patched] 0.37.35.17: the drawings onto that texture
    if (drawn) {
        if (d->tex->flags().testFlag(QRhiTexture::RenderTarget) && canDraw()) {
            if (!d->drawer)
                d->drawer = std::make_unique<RhiDrawer>(drawing);
            if (d->drawer->prepare(*drawn, d->tex, u))
                d->drawer->draw(cb, u);
            else
                d->drawer.reset();
        }
        if (!d->drawer) {
            drawingFailed = true;
            fprintf(stderr, "cowkit_x11: %s can not draw the shapes here; the CPU does\n", implName(impl));
        }
    }
    const QSize px = d->sc->currentPixelSize();
    cb->beginPass(d->sc->currentFrameRenderTarget(), Qt::black, { 1.0f, 0 }, u);
    cb->setGraphicsPipeline(d->ps);
    cb->setViewport({ 0, 0, float(px.width()), float(px.height()) });
    cb->setShaderResources(d->srb);
    const QRhiCommandBuffer::VertexInput vin(quad, 0);
    cb->setVertexInput(0, 1, &vin);
    cb->draw(4);
    cb->endPass();
    // [patched] 0.37.20: the present itself
    const QRhi::FrameOpResult e = rhi->endFrame(d->sc);
    if (e == QRhi::FrameOpDeviceLost) {
        deviceLost();
        return false;
    }
    if (e == QRhi::FrameOpError) {
        stopRhi("a present failed");
        return false;
    }
    return !drawn || !drawingFailed;
}

#endif  // COWKIT_X11_RHI

}  // namespace be
}  // namespace cowx11
