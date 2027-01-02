/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
 * input through a backend (Qt 6 in cowkit_x11/qt; a Win32 GDI one is planned). Written from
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
// backend_qt.cpp -- cowkit_x11's Qt 6 window half (backend.h): a top-level X window is a QWindow
// showing its surface (0.37.7: through QRhi when built with COWKIT_X11_RHI and it works, else through
// its QBackingStore as QRasterWindow did -- rhipresent_qt.h), input, focus, cursors and the clipboard
// through Qt.  [patched] CowKit 0.37.11 (tier 3a-M1), requested by Forrest Cowcat: the drawing half (surfaces, X drawing,
// fonts) moved to draw_qt.cpp, unchanged, so the Win32 window half (tier 3a) can draw with it too;
// the X values and Surf moved to surf_qt.h.  Only Qt headers here.
#include "../core/backend.h"
#include "../core/backend_draw.h"
#include "backend_common_qt.h"   // [patched] 0.37.42.00: shared with backend_widget_qt.cpp
#include "surf_qt.h"
#include "../core/backend_draw.h"   // [patched] 0.39.30: surfaceBits
#include "enlarge_qt.h"   // [patched] 0.39.14, requested by Forrest Cowcat

#include "../core/scenetap.h"         // [patched] 0.37.35.17
#include "../graphics/gfxfeed.h"
#include "graphics_qt.h"   // [patched] 0.37.35.08, requested by Forrest Cowcat: the graphics options
#include "rhipresent_qt.h"
#include "win32present_qt.h"   // [patched] 0.39.29, requested by Forrest Cowcat: Qt windows presented by Win32RHI

#include <QAbstractEventDispatcher>
#include <QBackingStore>
#include <QBrush>
#include <QClipboard>
#include <QColor>
#include <QCursor>
#include <QElapsedTimer>
#include <QEnterEvent>
#include <QEventLoop>
#include <QFocusEvent>
#include <QFont>
#include <QFontDatabase>
#include <QFontInfo>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QHash>
#include <QIcon>
#include <QImage>
#include <QKeyEvent>
#include <QMimeData>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>
#include <QPolygon>
#include <QRegion>
#include <QScreen>
#include <QString>
#include <QTimer>
#include <QWheelEvent>
#include <QWindow>
#include <QtGlobal>
#include <QtMath>

#include <algorithm>   // std::find, std::remove (0.37.20)
#include <cstdio>
#include <cstdlib>   // std::atexit (qt3b_m45_05)
#include <memory>
#include <vector>

#include "hwnd_qt.h"   // [patched] 0.39.26, requested by Forrest Cowcat: a Cygwin program too, when its Qt has Windows' own windows
#ifdef COWKIT_X11_QT_HWND
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>   // MessageBeep
// [patched] qt3b_m1_03 (requested by Forrest Cowcat): winuser.h makes PaintState a macro (for its
// DrawStateA / DrawStateW); backend.h's be::PaintState would turn into DrawStateW below this line
#undef PaintState
#include "../graphics/gfxwin_win32.h"   // [patched] 0.37.35.20
#endif

namespace cowx11 {
namespace be {

class TopWindow;
static TopWindow* pointerGrabber = nullptr;   // the window holding the pointer grab (3b-M3)

// ---- top-level windows

// [patched] 0.39.30, requested by Forrest Cowcat ("任何一步 混接都可以"): Qt windows with the GDI drawing part (COWKIT_X11_DRAW=GDI or
// GDI_QPAINTER; win32/draw_gdi*.cpp).  This file then knows nothing of what a surface is: it asks the drawing part for the
// pixels (core/backend_draw.h, surfaceBits) and looks at them as a QImage, no copy.  With QPainter drawing: as before.
#ifdef COWKIT_X11_QT_DRAW_GDI
typedef void TopSurf;
static QImage imageOfSurface(Surface s)
{
    const SurfaceBits b = surfaceBits(s);
    return QImage(reinterpret_cast<const uchar*>(b.pixels), b.width, b.height, b.stride * 4, QImage::Format_RGB32);
}
#else
typedef Surf TopSurf;
#endif

class TopWindow;
static TopWindow* delivering = nullptr;   // the window whose event is being handed to the X side
static std::vector<TopWindow*> allTops;   // [patched] 0.37.20: to switch them all to QPainter when QRhi stops
static void rhiStopped();
#ifdef COWKIT_X11_QT_WIN32RHI
static void win32Stopped();   // [patched] 0.39.29
#endif

// [patched] 0.39.18, requested by Forrest Cowcat: Wayland knows no window without a window manager and no places on the screen; a menu
// is an xdg_popup of the window it belongs to.  Qt makes one of a Qt::ToolTip that has a transient parent
static bool onWayland()
{
    static const bool yes = QGuiApplication::platformName().startsWith(QLatin1String("wayland"));
    return yes;
}

class TopWindow : public QWindow {
public:
    TopWindow(unsigned long xid, bool bypassWm) : xid_(xid), bypass_(bypassWm)
    {
        if (bypassWm)
            setFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::WindowDoesNotAcceptFocus |
                     Qt::BypassWindowManagerHint);
        if (bypassWm && onWayland())   // [patched] 0.39.18
            setFlags(Qt::ToolTip | Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus);
        // [patched] CowKit 0.37.7 (3b-M6), requested by Forrest Cowcat: how the picture gets on the
        // screen -- QRhi when built and working (not for menus and tool tips), else QPainter
#ifdef COWKIT_X11_QT_WIN32RHI
        // [patched] 0.39.29, requested by Forrest Cowcat ("任何一步 混接都可以"): or CowKit's Win32RHI on this Qt window's HWND
        // (win32present_qt.h); asked before QRhi, which is then not started at all
        if (!bypassWm && win32Presenting()) {
            setSurfaceType(QSurface::RasterSurface);
            win32Presenter_ = new Win32Presenter(this);
            setWin32StoppedHandler(win32Stopped);
        } else
#endif
        if (!bypassWm && rhiPresenting()) {
            setSurfaceType(rhiSurfaceType());
            rhiPrepareWindow(this);
            presenter_ = new RhiPresenter(this);
            setRhiStoppedHandler(rhiStopped);
        } else {
            setSurfaceType(QSurface::RasterSurface);
        }
        allTops.push_back(this);
    }
    ~TopWindow() override
    {
        allTops.erase(std::remove(allTops.begin(), allTops.end(), this), allTops.end());
        graphics_.reset();   // [patched] 0.37.35.08
        delete presenter_;   // its swap chain before the native window goes
#ifdef COWKIT_X11_QT_WIN32RHI
        delete win32Presenter_;
#endif
        delete backingStore_;
#ifdef COWKIT_X11_QT_DRAW_GDI
        if (surf_)
            freeSurface(surf_);   // [patched] 0.39.30
#else
        delete surf_;
#endif
    }
    TopSurf* surf_ = nullptr;
    // [patched] 0.37.20, requested by Forrest Cowcat (as 3a's GDI fallback): QRhi stopped while running -- this window goes
    // on with QPainter.  A window's surface type is fixed when its native window is made, so the native
    // window is made again as a raster one (same geometry, same visibility; the X side sees nothing but
    // a new expose).  Called later from the event loop, never inside the failed present.
    void switchToQPainter()
    {
#ifdef COWKIT_X11_QT_WIN32RHI
        // [patched] 0.39.29: the same for a window Win32RHI presented (its swap chain goes with the native window)
        if (win32Presenter_) {
            delete win32Presenter_;
            win32Presenter_ = nullptr;
        } else
#endif
        if (!presenter_)
            return;
        delete presenter_;
        presenter_ = nullptr;
        cowkit::graphics::setGpuCapable(false);   // [patched] 0.37.35.17
        if (graphics_)
            graphics_->failed();
        const bool shown = isVisible();
        const QRect g = geometry();
        destroy();
        setSurfaceType(QSurface::RasterSurface);
        setGeometry(g);
        if (shown)
            setVisible(true);
        pending_ = QRect(QPoint(0, 0), size());
        requestUpdate();
    }
    // a rectangle of the surface changed: shown at the next frame (Qt's update request)
    void updateRegion(const QRegion& r)
    {
        pending_ += r;
        requestUpdate();
    }
    // [patched] 0.37.35.08, requested by Forrest Cowcat: the graphics options (graphics_qt.h)
    WindowGraphicsQt* graphics()
    {
        if (!graphics_)
            graphics_ = std::make_unique<WindowGraphicsQt>(this, [this] {
                if (isExposed()) {
                    const QRegion r = pending_;
                    pending_ = QRegion();
                    present(r);
                } else {
                    graphics_->hideFloats();   // until it is shown again
                }
            });
        return graphics_.get();
    }

    // [patched] 0.37.35.20, requested by Forrest Cowcat: the title bar's colours; nothing but on Windows
    void titleBar()
    {
#ifdef COWKIT_X11_QT_HWND
        if (be::qtWindowsAreHwnds() && !bypass_ && QWindow::handle())
            cowkit::graphics::titleBar(reinterpret_cast<HWND>(winId()));
#endif
    }

protected:
    // [patched] CowKit 0.37.7: what QRasterWindow's paintEvent did (QPainter onto the backing store,
    // Source mode), or the QRhi presenter
    void present(QRegion region)
    {
        if (!surf_)
            return;
#ifdef COWKIT_X11_QT_DRAW_GDI
        const QImage surface = imageOfSurface(surf_);   // [patched] 0.39.30: the drawing part's pixels, looked at in place
#else
        const QImage& surface = surf_->img;
#endif
        const bool drawn = !region.isEmpty();   // [patched] 0.37.35.09
        // [patched] 0.37.35.08: the graphics options over it, HDR when they say so
        std::vector<cowkit::graphics::Placed> at;
        if (!bypass_)
            graphicsViews(xid_, at);
        bool laid = false;
        const win32rhi::Drawn* drawing = nullptr;
        QImage composed;
        if (!at.empty() || graphics_) {
            std::string api = presenter_ ? rhiApiName() : std::string("QPainter");
#ifdef COWKIT_X11_QT_WIN32RHI
            if (win32Presenter_)
                api = win32ApiName();   // [patched] 0.39.29: the options' window names it; no HDR, nothing drawn by the card yet
#endif
            drawing = drawnFrame(at, api, region);   // [patched] 0.37.35.17
            laid = drawing || graphics()->prepare(at, api, presenter_ && !noHdr_ && rhiCanHdr(), surface, region);
            if (presenter_) {
                presenter_->setVsync(at.empty() || cowkit::graphics::options().vsync);
                if (!presenter_->setHdr(laid && graphics_->hdr(), graphics_->sdrWhite(), graphics_->peak())) {
                    noHdr_ = true;   // not here after all: once more without
                    graphics_->failed();
                    drawing = nullptr;
                    laid = graphics_->prepare(at, api, false, surface, QRect(QPoint(0, 0), surface.size()));
                    presenter_->setHdr(false, 1.0f, 1.0f);
                }
            }
            if (laid) {
                composed = graphics_->picture();
                region = graphics_->changed();
            } else if (laid_) {
                region = QRect(QPoint(0, 0), surface.size());   // the screen still has them on it
            }
        }
        const QImage& img = laid ? composed : surface;
        if (show(img, region, drawing) && graphics_) {
            laid_ = laid;
            if (drawing)
                feeder_.shown();
            graphics_->presented(at, drawn);
        } else if (graphics_) {
            graphics_->failed();
            if (drawing) {                           // the device could not after all: the pixels, soon
                pending_ = QRect(QPoint(0, 0), size());
                requestUpdate();
            }
        }
    }
    // [patched] 0.37.35.17, requested by Forrest Cowcat: "drawn by the GPU" (graphics/gfxscene.h) through QRhi, as
    // win32/backend_win32.cpp does it through Win32RHI: the views' shapes; nullptr: show the pixels
    const win32rhi::Drawn* drawnFrame(const std::vector<cowkit::graphics::Placed>& at, const std::string& api, const QRegion& region)
    {
        if (bypass_)
            return nullptr;
        // [patched] 0.39.14, requested by Forrest Cowcat: at 125%, 150% ... the CPU's picture, enlarged (as win32/backend_win32.cpp)
        const bool can = presenter_ && RhiPresenter::canDraw() && !wantsEnlarger(devicePixelRatio());
        cowkit::graphics::setGpuCapable(can);
        if (!can || !cowkit::graphics::options().gpu || at.empty())
            return nullptr;
        std::vector<const cowkit::graphics::Scene*> scenes;
        for (const cowkit::graphics::Placed& p : at)
            scenes.push_back(scene::of(static_cast<Surface>(surf_), p.view, Rect{ p.at.x, p.at.y, p.at.w, p.at.h }));
        cowkit::graphics::GpuFrame frame;
#ifdef COWKIT_X11_QT_DRAW_GDI
        const QImage surface = imageOfSurface(surf_);
#else
        const QImage& surface = surf_->img;
#endif
        if (!graphics()->prepareDrawn(at, scenes, api, !noHdr_ && rhiCanHdr(), surface, region, frame))
            return nullptr;
        return feeder_.feed(frame);
    }
    // false: not this time
    bool show(const QImage& img, QRegion region, const win32rhi::Drawn* drawing = nullptr)
    {
        if (presenter_)
            return presenter_->present(img, region, drawing);
#ifdef COWKIT_X11_QT_WIN32RHI
        // [patched] 0.39.29: Win32RHI; when it stops, this picture goes the QPainter way below at once, and the window is
        // made again as a QPainter one from the event loop (win32Stopped)
        if (win32Presenter_ && win32Presenter_->present(img, region))
            return true;
#endif
        if (!backingStore_)
            backingStore_ = new QBackingStore(this);
        if (backingStore_->size() != size()) {
            backingStore_->resize(size());
            region = QRect(QPoint(0, 0), size());
        }
        const bool smooth = wantsEnlarger(devicePixelRatio()) && img.size() == size();   // [patched] 0.39.14, requested by Forrest Cowcat
        if (smooth)
            region = withEdges(region);
        region &= QRect(QPoint(0, 0), size());
        if (region.isEmpty())
            return true;
        QImage big;
        if (smooth) {
            QRegion part = region;
            big = enlargedImage(enlarger_, img, (QSizeF(img.size()) * devicePixelRatio()).toSize(), part);
            big.setDevicePixelRatio(devicePixelRatio());
        }
        backingStore_->beginPaint(region);
        {
            QPainter p(backingStore_->paintDevice());
            p.setCompositionMode(QPainter::CompositionMode_Source);
            if (!big.isNull()) {
                p.setClipRegion(region);
                p.drawImage(QPointF(0, 0), big);
            } else
                for (const QRect& r : region)
                    p.drawImage(r, img, r);
        }
        backingStore_->endPaint();
        backingStore_->flush(region);
        return true;
    }
    void exposeEvent(QExposeEvent*) override
    {
        if (isExposed())
            present(QRect(QPoint(0, 0), size()));
        else if (graphics_)
            graphics_->hideFloats();   // [patched] 0.37.35.08
    }
    void moveEvent(QMoveEvent* e) override { QWindow::moveEvent(e); configured(); frameCheck(); }
    void resizeEvent(QResizeEvent* e) override { QWindow::resizeEvent(e); configured(); frameCheck(); }
    void focusInEvent(QFocusEvent*) override { Event ev = base(Ev::FocusGot); deliver(ev); }
    void focusOutEvent(QFocusEvent*) override { Event ev = base(Ev::FocusLost); deliver(ev); }
    bool event(QEvent* e) override
    {
        TopWindow* outer = delivering;
        delivering = this;
        bool r = handle(e);
        delivering = outer;
        return r;
    }
    bool handle(QEvent* e)
    {
        if (e->type() == QEvent::PlatformSurface &&
            static_cast<QPlatformSurfaceEvent*>(e)->surfaceEventType() == QPlatformSurfaceEvent::SurfaceCreated)
            titleBar();   // each native window: Qt gives it Windows' own colours
#ifdef COWKIT_X11_QT_WIN32RHI
        // [patched] 0.39.31, requested by Forrest Cowcat: Win32RHI's swap chain belongs to the native window Qt is about to destroy
        if (e->type() == QEvent::PlatformSurface && win32Presenter_ &&
            static_cast<QPlatformSurfaceEvent*>(e)->surfaceEventType() == QPlatformSurfaceEvent::SurfaceAboutToBeDestroyed)
            win32Presenter_->windowGone();
#endif
        if (e->type() == QEvent::UpdateRequest) {
            QRegion r = pending_;
            pending_ = QRegion();
            if (isExposed())
                present(r);
            return true;
        }
        if (e->type() == QEvent::Close) {   // (closeEvent in Qt 6 only: here for both, [patched] 0.39.19)
            e->ignore();   // the X side decides (WM_DELETE_WINDOW)
            Event ev = base(Ev::Close);
            deliver(ev);
            return true;
        }
        // QWindow has no enterEvent / leaveEvent of its own
        if (e->type() == QEvent::Enter) {
            QEnterEvent* ee = static_cast<QEnterEvent*>(e);
            Event ev = pointer(Ev::PointerIn, placeOf(ee), screenPlaceOf(ee), QGuiApplication::mouseButtons(),
                               QGuiApplication::keyboardModifiers());
            deliver(ev);
            return true;
        }
        if (e->type() == QEvent::Leave) {
            QPoint gp = QCursor::pos();
            Event ev = pointer(Ev::PointerOut, mapFromGlobal(gp), gp, QGuiApplication::mouseButtons(),
                               QGuiApplication::keyboardModifiers());
            deliver(ev);
            return true;
        }
        return QWindow::event(e);
    }
    void mousePressEvent(QMouseEvent* e) override { button(e, true); }
    void mouseReleaseEvent(QMouseEvent* e) override { button(e, false); }
    // [patched] qt3b_m5_02, requested by Forrest Cowcat: nothing here.  Qt gives the second click
    // of a double click as a press AND then a double-click event (checked: Press Release Press
    // DblClick Release), so turning the double-click event into a press too gave Motif two presses
    // with no release between them: Consed's contig list took a double click for single clicks and
    // opened the contig only on a triple click (Windows, 2026-12-17; the Qt 5 line had the same).
    // X has no double-click events; Xt / Motif find double clicks from the press times themselves.
    void mouseDoubleClickEvent(QMouseEvent* e) override { e->accept(); }
    void mouseMoveEvent(QMouseEvent* e) override
    {
        Event ev = pointer(Ev::Motion, placeOf(e), screenPlaceOf(e), e->buttons(), e->modifiers());
        deliver(ev);
    }
    void wheelEvent(QWheelEvent* e) override
    {
        // a wheel step is a press and release of button 4 (up) or 5 (down), as on X
        wheelAccum_ += e->angleDelta().y();
        while (wheelAccum_ >= 120 || wheelAccum_ <= -120) {
            int b = wheelAccum_ > 0 ? 4 : 5;
            wheelAccum_ += wheelAccum_ > 0 ? -120 : 120;
            Event ev = pointer(Ev::Press, e->position(), e->globalPosition(), e->buttons(), e->modifiers());
            ev.button = b;
            deliver(ev);
            ev.type = Ev::Release;
            deliver(ev);
        }
    }
    void keyPressEvent(QKeyEvent* e) override { key(e, true); }
    void keyReleaseEvent(QKeyEvent* e) override { key(e, false); }

private:
    unsigned long xid_;
public:
    bool bypass_;
    QPoint asked_;   // [patched] 0.39.18: see setTopGeometry
    bool usePosition_ = false, frameAt_ = false;
    // [patched] 0.39.19, requested by Forrest Cowcat: some window managers took the place for the window's inside when it came with a new size
    // (Openbox, now and then: the title bar was above the screen).  Once the frame is known: put right, within the first
    // seconds only -- later it is where the user put it
    void frameCheck()
    {
        if (!frameAt_ || !shownAt_.isValid() || shownAt_.elapsed() > 3000)
            return;
        QTimer::singleShot(150, this, [this]() {
            QWindow* const w = this;
            if (!frameAt_ || !w || !w->isVisible() || (w->windowStates() & (Qt::WindowMinimized | Qt::WindowMaximized)))
                return;
            const QMargins m = w->frameMargins();
            if (m.top() > 0 && w->y() == asked_.y() && corrected_ < 2) {
                corrected_++;
                w->setPosition(asked_ + QPoint(m.left(), m.top()));
            }
        });
    }
    QElapsedTimer shownAt_;
    int corrected_ = 0;
    // [patched] 0.39.18: Wayland: the window this popup is shown from
    void findOwner();
private:
    int wheelAccum_ = 0;
    RhiPresenter* presenter_ = nullptr;     // 0.37.7: QRhi, or none (QPainter)
#ifdef COWKIT_X11_QT_WIN32RHI
    Win32Presenter* win32Presenter_ = nullptr;   // [patched] 0.39.29: Win32RHI on this window's HWND, or none
#endif
    QBackingStore* backingStore_ = nullptr;
    Enlarger enlarger_;   // [patched] 0.39.14, requested by Forrest Cowcat
    std::unique_ptr<WindowGraphicsQt> graphics_;   // [patched] 0.37.35.08
    bool laid_ = false, noHdr_ = false;
    cowkit::graphics::Feeder feeder_;              // [patched] 0.37.35.17
    QRegion pending_;                       // changed since the last frame

    Event base(Ev t)
    {
        Event ev;
        ev.type = t;
        ev.top = xid_;
        ev.time = timeNow();
        return ev;
    }
    Event pointer(Ev t, QPointF pos, QPointF global, Qt::MouseButtons b, Qt::KeyboardModifiers m)
    {
        Event ev = base(t);
        ev.x = (int)qFloor(pos.x());
        ev.y = (int)qFloor(pos.y());
        ev.rootX = (int)qFloor(global.x());
        ev.rootY = (int)qFloor(global.y());
        ev.state = modState(m) | buttonState(b);
        return ev;
    }
    void button(QMouseEvent* e, bool press)
    {
        int b = e->button() == Qt::LeftButton ? 1 : e->button() == Qt::MiddleButton ? 2 : e->button() == Qt::RightButton ? 3 : 0;
        if (!b)
            return;
        // X's state is from before the event: a press without its own button, a release with it
        Qt::MouseButtons before = e->buttons();
        if (press) before &= ~e->button(); else before |= e->button();
        Event ev = pointer(press ? Ev::Press : Ev::Release, placeOf(e), screenPlaceOf(e), before, e->modifiers());
        ev.button = b;
        deliver(ev);
    }
    void key(QKeyEvent* e, bool press);
    void configured()
    {
        QRect g = geometry();
        Event ev = base(Ev::Configure);
        ev.x = g.x(); ev.y = g.y();
        ev.w = g.width(); ev.h = g.height();
        deliver(ev);
    }
};

// [patched] 0.37.20, requested by Forrest Cowcat: QRhi stopped (rhipresent_qt.cpp) -- every window to QPainter, from the
// event loop (the call comes from inside a window's present)
static void rhiStopped()
{
    QTimer::singleShot(0, [] {
        const std::vector<TopWindow*> tops = allTops;
        for (TopWindow* t : tops)
            if (std::find(allTops.begin(), allTops.end(), t) != allTops.end())
                t->switchToQPainter();
    });
}

#ifdef COWKIT_X11_QT_WIN32RHI
// [patched] 0.39.29, requested by Forrest Cowcat: Win32RHI stopped (win32present_qt.cpp) -- the same
static void win32Stopped()
{
    rhiStopped();
}
#endif

void TopWindow::key(QKeyEvent* e, bool press)
{
    unsigned long ks = keysymOf(e);
    if (!ks)
        return;   // NOT PORTED YET: keys with no X keysym here (input methods, other scripts)
    Event ev = base(press ? Ev::KeyDown : Ev::KeyUp);
    QPoint gp = QCursor::pos();
    QPoint lp = mapFromGlobal(gp);
    ev.x = lp.x(); ev.y = lp.y();
    ev.rootX = gp.x(); ev.rootY = gp.y();
    ev.state = modState(e->modifiers()) | buttonState(QGuiApplication::mouseButtons());
    // X's state is from before the event: a modifier key's own bit is not in its press, is in its release
    unsigned int own = ks == 0xffe1 ? xShiftMask : ks == 0xffe3 ? xControlMask : ks == 0xffe9 ? xMod1Mask : ks == 0xffeb ? xMod4Mask : 0;
    if (press) ev.state &= ~own; else ev.state |= own;
    QString t = e->text();
    if (t.size() == 1 && t[0].unicode() >= 0xc0 && t[0].unicode() <= 0xde && t[0].unicode() != 0xd7)
        ev.state |= xShiftMask;   // a capital Latin-1 letter
    ev.keysym = ks;
    deliver(ev);
}

// The newest popup at whose edge or in which this one begins (a menu's submenu), else the program's active window
void TopWindow::findOwner()
{
    const QPoint at = position();
    TopWindow *found = nullptr, *any = nullptr;
    for (TopWindow* t : allTops) {
        if (t == this || !t->isVisible())
            continue;
        if (t->bypass_) {
            if (t->geometry().adjusted(-4, -4, 4, 4).contains(at))
                found = t;
        } else if (!any || t->isActive() || (!any->isActive() && t->geometry().contains(at))) {
            any = t;
        }
    }
    setTransientParent(found ? found : any);
}

Top newTop(unsigned long xid, int x, int y, int w, int h, bool bypassWm, bool usePosition)
{
    TopWindow* t = new TopWindow(xid, bypassWm);
    t->asked_ = QPoint(x, y);
    t->usePosition_ = usePosition;
    t->frameAt_ = usePosition && !bypassWm && y >= 0 && y < 30;
    t->surf_ = static_cast<TopSurf*>(newSurface(w, h, 24));
    scene::plain(static_cast<Surface>(t->surf_));   // [patched] 0.37.35.17: its views have scenes, not the window
    // [patched] 0.39.18, requested by Forrest Cowcat: a window at the screen's top edge (Consed's main window asks for 0, 0): its frame
    // goes there, as window managers do it (ICCCM 4.1.2.3, NorthWestGravity), or its title bar would be above the screen
    if (t->frameAt_) {
        t->resize(w, h);
        t->setFramePosition(QPoint(x, y));
    } else if (usePosition)
        t->setGeometry(x, y, w, h);
    else
        t->resize(w, h);
    return t;
}


void freeTop(Top t)
{
    TopWindow* tw = static_cast<TopWindow*>(t);
    if (tw == pointerGrabber) {
        tw->setMouseGrabEnabled(false);
        pointerGrabber = nullptr;
    }
    tw->hide();
    if (tw == delivering)
        tw->deleteLater();   // destroyed from its own event (WM_DELETE_WINDOW not taken): after it
    else
        delete tw;
}

Surface topSurface(Top t) { return static_cast<TopWindow*>(t)->surf_; }
void beforeWidgets() {}   // [patched] 0.37.42.00
void showTop(Top t, bool show)
{
    TopWindow* w = static_cast<TopWindow*>(t);
    if (show && w->bypass_ && onWayland()) {   // [patched] 0.39.18
        const QRect g = w->geometry();
        if (g.right() < 0 || g.bottom() < 0)
            return;   // hidden beyond the screen's edge (Motif's own at -100, -100): Wayland has no such place
        w->findOwner();
    }
    if (show && w->frameAt_ && !w->shownAt_.isValid())
        w->shownAt_.start();   // [patched] 0.39.19: see frameCheck
    w->setVisible(show);
    if (show)
        w->frameCheck();
}
void titleColors(bool dark, uint32_t caption, uint32_t text)   // [patched] 0.37.35.20
{
#ifdef COWKIT_X11_QT_HWND
    cowkit::graphics::setTitleColors(dark, caption, text);
    for (TopWindow* t : allTops)
        t->titleBar();
#else
    (void)dark;
    (void)caption;
    (void)text;
#endif
}
void setTopTitle(Top t, const char* utf8) { static_cast<TopWindow*>(t)->setTitle(QString::fromUtf8(utf8)); }
// [patched] 0.39.18, requested by Forrest Cowcat: as the Win32 backend since 0.37.21: a window the window manager placed keeps its place
// when the X side only resizes it (Xt's shells do so with the 0, 0 they had: the title bar was above the screen's top edge)
void setTopGeometry(Top t, int x, int y, int w, int h)
{
    TopWindow* tw = static_cast<TopWindow*>(t);
    const bool again = QPoint(x, y) == tw->asked_;
    tw->asked_ = QPoint(x, y);
    if (again && tw->frameAt_) {   // the place newTop gave its frame
        tw->resize(w, h);   // [patched] 0.39.19: only its size (one request; and where the user moved it, it stays)
    } else if (again && !tw->usePosition_) {
        tw->resize(w, h);
    } else {
        tw->frameAt_ = false;
        tw->setGeometry(x, y, w, h);
    }
}
// [patched] 0.37.35.08, requested by Forrest Cowcat: the graphics options
void graphicsFrame(Top t)
{
    static_cast<TopWindow*>(t)->updateRegion(QRegion());
}

void graphicsFloat(Top t, cowkit::graphics::View* v, bool on, int x, int y)
{
    WindowGraphicsQt* g = static_cast<TopWindow*>(t)->graphics();
    if (on)
        g->openFloat(v, x, y);
    else
        g->closeFloat(v);
}

// [patched] 0.39.16, requested by Forrest Cowcat
int topState(Top t, int want)
{
    TopWindow* w = static_cast<TopWindow*>(t);
    if (want == 1)
        w->showMinimized();
    else if (want == 2)
        w->showMaximized();
    else if (want == 0)
        w->showNormal();
    const auto s = w->windowStates();
    return (s & Qt::WindowMinimized) ? 1 : (s & Qt::WindowMaximized) ? 2 : 0;
}

// [patched] 0.39.18, requested by Forrest Cowcat
void setTopOwner(Top t, Top owner)
{
    TopWindow* w = static_cast<TopWindow*>(t);
    w->setTransientParent(static_cast<TopWindow*>(owner));
    // (Qt tells the window manager only for its dialogs; the buttons in the title bar stay)
    const Qt::WindowType kind = owner ? Qt::Dialog : Qt::Window;
    if (w->type() != kind)
        w->setFlags(kind | Qt::WindowTitleHint | Qt::WindowSystemMenuHint | Qt::WindowMinMaxButtonsHint | Qt::WindowCloseButtonHint);
}

bool placesUnknown() { return onWayland(); }

void setTopIcon(Top t, int w, int h, const uint32_t* argb)
{
    const QImage i(reinterpret_cast<const uchar*>(argb), w, h, w * 4, QImage::Format_ARGB32);
    static_cast<TopWindow*>(t)->setIcon(QIcon(QPixmap::fromImage(i)));
}

void raiseTop(Top t)
{
    if (platformGrabs())
        static_cast<TopWindow*>(t)->raise();
}

void topPosition(Top t, int& x, int& y)
{
    QRect g = static_cast<TopWindow*>(t)->geometry();
    x = g.x();
    y = g.y();
}

void updateTop(Top t, const Rect& r)
{
    static_cast<TopWindow*>(t)->updateRegion(QRect(r.x, r.y, r.w, r.h));
}

void setTopCursor(Top t, int glyph)
{
    TopWindow* tw = static_cast<TopWindow*>(t);
    if (glyph < 0)
        tw->unsetCursor();
    else
        tw->setCursor(QCursor(cursorShapeOf(glyph)));
}

// [patched] qt3b_m3_01 (requested by Forrest Cowcat): XGrabPointer as QWindow's mouse grab (on
// Windows SetCapture: the mouse comes to the window also outside it); the X side finds the window
// under the pointer from the screen position, so where Qt sends the event does not matter
void grabPointer(Top t)
{
    if (!platformGrabs() || onWayland())   // ([patched] 0.39.18: Wayland has none; while a button is down the mouse is the window's anyway)
        return;
    TopWindow* tw = static_cast<TopWindow*>(t);
    if (pointerGrabber && pointerGrabber != tw)
        pointerGrabber->setMouseGrabEnabled(false);
    pointerGrabber = tw;
    if (tw)
        tw->setMouseGrabEnabled(true);
}

// [patched] qt3b_m3_01 (requested by Forrest Cowcat): XSetInputFocus into another top-level window
void activateTop(Top t)
{
    TopWindow* tw = static_cast<TopWindow*>(t);
    if (tw->isVisible())
        tw->requestActivate();
}

void setTopMinMax(Top t, int minW, int minH, int maxW, int maxH)
{
    TopWindow* tw = static_cast<TopWindow*>(t);
    const int maxSize = (1 << 24) - 1;   // QWindow's own limit
    tw->setMinimumSize(QSize(minW > 0 ? minW : 0, minH > 0 ? minH : 0));
    tw->setMaximumSize(QSize(maxW > 0 ? maxW : maxSize, maxH > 0 ? maxH : maxSize));
}

}  // namespace be
}  // namespace cowx11
