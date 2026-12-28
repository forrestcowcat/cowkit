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

// CowKit 1.00.00 (requested by Forrest Cowcat): what Qt has no answer for about mouse, keyboard and the
// windows of others (a plug-in's).

#pragma once

#include <QtGui/qwindowdefs.h>
#include <QSize>
#include <Qt>

QT_BEGIN_NAMESPACE
class QKeyEvent;
QT_END_NAMESPACE

namespace cowkit::originals
{
	// The mouse buttons that are down at this moment. QGuiApplication::mouseButtons() is what Qt's last event said; after
	// QDrag::exec() on Windows (where Windows, not Qt, saw the mouse) that is out of date. Used to tell a drag that was
	// given up with Esc (the button is still down) from one let go over nothing.
	Qt::MouseButtons mouseButtonsNowQt();

	// The character the pressed key gives without Shift on the user's keyboard layout, in upper case for a letter:
	// Shift+7 gives '7' where event->key() gives '&' ('/' on a German keyboard ...). 0: the key has no character, or this
	// system cannot say (only Windows can here) -- use event->key().
	char32_t characterWithoutShiftQt(const QKeyEvent& event);

	// Hands a key to a native window that is not Qt's: a plug-in's, inside a window of ours, while our window has the
	// focus. Windows: WM_KEYDOWN / WM_KEYUP, posted; Linux with X11: a key event on Qt's own connection (built with
	// libxcb, as isNativeWindowVisibleQt). False: not possible here -- give the window the focus instead
	// (QWindow::fromWinId(id)->requestActivate()).
	bool sendKeyToNativeWindowQt(WId window,const QKeyEvent& event);

	// The size of such a window in the system's pixels, as it is now. QWindow::fromWinId(id)->size() gives it in Qt's
	// pixels, rounded (at 125 % a window of 301 is 241, and that is 301 or 302), and with X11 before Qt 6.5 not at all.
	// Empty: no such window, or this system cannot say.
	QSize nativeWindowSizeQt(WId window);
}
