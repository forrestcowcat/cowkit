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

#include <QCursor>
#include <QImage>
#include <QPixmap>

#include "PenCursor_qt.h"

namespace cowkit::originals
{
	bool systemPenCursorQt(QCursor& cursor)
	{
#ifdef _WIN32
		const HCURSOR pen = LoadCursorW(nullptr,MAKEINTRESOURCEW(32631));	// IDC_PEN; today's winuser.h no longer names it
		ICONINFO info;

		if (!pen || !GetIconInfo(pen,&info))
			return false;

		if (info.hbmMask)
			DeleteObject(info.hbmMask);

		if (info.hbmColor)
			DeleteObject(info.hbmColor);

		const QImage image = QImage::fromHICON(static_cast<HICON>(pen));

		if (image.isNull())
			return false;

		cursor = QCursor(QPixmap::fromImage(image),static_cast<int>(info.xHotspot),static_cast<int>(info.yHotspot));
		return true;
#else
		static_cast<void>(cursor);
		return false;
#endif
	}
}
