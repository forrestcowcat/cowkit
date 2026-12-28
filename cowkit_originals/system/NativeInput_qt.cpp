/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own parts. This one was first written for his Qt
 * port of Ardour (Hush Host); no Ardour code is used.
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

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include <QChar>
#include <QEvent>
#include <QGuiApplication>
#include <QKeyEvent>

#include "NativeInput_qt.h"

#ifdef COWKIT_ORIGINALS_XCB
#include <cstdlib>
#include <xcb/xcb.h>
#endif

namespace cowkit::originals
{
#ifdef COWKIT_ORIGINALS_XCB
	namespace
	{
		// Qt's own connection to the X server; none with Wayland, offscreen
		xcb_connection_t* connection()
		{
#if QT_VERSION >= QT_VERSION_CHECK(6,2,0)
			const QNativeInterface::QX11Application* const x11 = qApp ? qApp->nativeInterface<QNativeInterface::QX11Application>() : nullptr;
			return x11 ? x11->connection() : nullptr;
#else
			return nullptr;
#endif
		}
	}
#endif

	Qt::MouseButtons mouseButtonsNowQt()
	{
#ifdef _WIN32
		const auto down = [](int key) { return (GetAsyncKeyState(key) & 0x8000) != 0; };
		const bool swapped = GetSystemMetrics(SM_SWAPBUTTON) != 0;	// GetAsyncKeyState names the buttons themselves, not their jobs

		Qt::MouseButtons buttons;

		if (down(swapped ? VK_RBUTTON : VK_LBUTTON)) buttons |= Qt::LeftButton;
		if (down(swapped ? VK_LBUTTON : VK_RBUTTON)) buttons |= Qt::RightButton;
		if (down(VK_MBUTTON))  buttons |= Qt::MiddleButton;
		if (down(VK_XBUTTON1)) buttons |= Qt::XButton1;
		if (down(VK_XBUTTON2)) buttons |= Qt::XButton2;

		return buttons;
#else
		return QGuiApplication::mouseButtons();
#endif
	}

	char32_t characterWithoutShiftQt(const QKeyEvent& event)
	{
#ifdef _WIN32
		const UINT c = MapVirtualKeyW(static_cast<UINT>(event.nativeVirtualKey()),MAPVK_VK_TO_CHAR) & 0x7fffffff;	// the top bit: a dead key

		if (c > 0x20 && c < 0xffff)
			return QChar(static_cast<char16_t>(c)).toUpper().unicode();
#else
		static_cast<void>(event);
#endif
		return 0;
	}

	bool sendKeyToNativeWindowQt(WId window,const QKeyEvent& event)
	{
#ifdef _WIN32
		const HWND hwnd = reinterpret_cast<HWND>(window);
		const bool press = event.type() == QEvent::KeyPress;

		if (!IsWindow(hwnd) || (!press && event.type() != QEvent::KeyRelease))
			return false;

		// one repeat, the scan code with its "extended" bit; for a release: it was down before
		const LPARAM l = 1 | (static_cast<LPARAM>(event.nativeScanCode() & 0x1ff) << 16) | (press ? 0 : (static_cast<LPARAM>(3) << 30));

		return PostMessageW(hwnd,press ? WM_KEYDOWN : WM_KEYUP,event.nativeVirtualKey(),l) != 0;
#else
#ifdef COWKIT_ORIGINALS_XCB
		if (xcb_connection_t* const c = connection())
		{
			const bool press = event.type() == QEvent::KeyPress;

			if (!window || (!press && event.type() != QEvent::KeyRelease))
				return false;

			// Qt gives the X server's own values with X11
			xcb_key_press_event_t e = {};
			e.response_type = press ? XCB_KEY_PRESS : XCB_KEY_RELEASE;
			e.detail        = static_cast<xcb_keycode_t>(event.nativeScanCode());
			e.time          = static_cast<xcb_timestamp_t>(event.timestamp());
			e.root          = xcb_setup_roots_iterator(xcb_get_setup(c)).data->root;
			e.event         = static_cast<xcb_window_t>(window);
			e.state         = static_cast<uint16_t>(event.nativeModifiers());
			e.same_screen   = 1;

			xcb_send_event(c,0,static_cast<xcb_window_t>(window),XCB_EVENT_MASK_NO_EVENT,reinterpret_cast<const char*>(&e));
			xcb_flush(c);
			return true;
		}
#endif
		static_cast<void>(window);
		static_cast<void>(event);
		return false;
#endif
	}

	QSize nativeWindowSizeQt(WId window)
	{
#if defined(_WIN32)
		RECT r;

		if (window && GetWindowRect(reinterpret_cast<HWND>(window),&r))
			return QSize(r.right-r.left,r.bottom-r.top);
#elif defined(COWKIT_ORIGINALS_XCB)
		if (xcb_connection_t* const c = window ? connection() : nullptr)
		{
			QSize size;
			xcb_generic_error_t* error = nullptr;

			if (xcb_get_geometry_reply_t* const g = xcb_get_geometry_reply(c,xcb_get_geometry(c,static_cast<xcb_drawable_t>(window)),&error))
			{
				size = QSize(g->width,g->height);
				std::free(g);
			}

			std::free(error);
			return size;
		}
#else
		static_cast<void>(window);
#endif
		return QSize();
	}
}
