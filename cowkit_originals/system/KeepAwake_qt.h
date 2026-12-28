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

// CowKit 1.00.00 (requested by Forrest Cowcat: "彻底摆脱x11"). Keeps the screen (and the computer) from going to
// sleep while the program does something long without mouse or keyboard: playing, recording. Qt has no call for it.
//   Windows: SetThreadExecutionState. For the calling thread: call it from the GUI thread.
//   macOS:   an IOKit power assertion.
//   Linux:   the desktop's org.freedesktop.ScreenSaver over D-Bus (KDE, GNOME, Xfce ...; X11 and Wayland alike),
//            with Qt's own D-Bus library; without that library, or on a desktop without the service, nothing.
// The system forgets it when the program ends.

#pragma once

#include <QString>

namespace cowkit::originals
{
	// on: from now on; off: as usual again. program, why: what the desktop may show the user (Linux, macOS)
	void keepAwakeQt(bool on,const QString& program = QString(),const QString& why = QString());

	bool isKeptAwakeQt();
}
