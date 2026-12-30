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

#include <algorithm>
#include <vector>

#include "PenCursor_qt.h"

namespace cowkit::originals
{
#ifdef _WIN32
	namespace
	{
		// (Not QImage::fromHICON: that is for icons, whose hotspot is their middle, and takes twice the hotspot for
		// the size. A cursor's hotspot is anywhere; the pen's is its tip, in the corner: an empty image.)
		// Drawn on black and on white: what differs is what shows through.
		QImage cursorImage(HCURSOR cursor,int w,int h)
		{
			if (w <= 0 || h <= 0)
				return QImage();

			BITMAPINFO info = {};
			info.bmiHeader.biSize = sizeof(info.bmiHeader);
			info.bmiHeader.biWidth = w;
			info.bmiHeader.biHeight = -h;	// the top row first
			info.bmiHeader.biPlanes = 1;
			info.bmiHeader.biBitCount = 32;
			info.bmiHeader.biCompression = BI_RGB;

			void* bits = nullptr;
			const HDC dc = CreateCompatibleDC(nullptr);
			const HBITMAP bitmap = dc ? CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0) : nullptr;
			QImage image;

			if (bitmap)
			{
				const HGDIOBJ before = SelectObject(dc,bitmap);
				const DWORD* const pixels = static_cast<const DWORD*>(bits);
				const int count = w * h;
				std::vector<DWORD> onBlack;

				PatBlt(dc,0,0,w,h,BLACKNESS);
				bool drawn = DrawIconEx(dc,0,0,cursor,w,h,0,nullptr,DI_NORMAL) != 0;
				GdiFlush();
				onBlack.assign(pixels,pixels + count);

				PatBlt(dc,0,0,w,h,WHITENESS);
				drawn = DrawIconEx(dc,0,0,cursor,w,h,0,nullptr,DI_NORMAL) != 0 && drawn;
				GdiFlush();

				if (drawn)
				{
					image = QImage(w,h,QImage::Format_ARGB32_Premultiplied);

					for (int i = 0; i < count; ++i)
					{
						const int black = static_cast<int>(onBlack[static_cast<size_t>(i)] >> 8 & 0xff);
						const int white = static_cast<int>(pixels[i] >> 8 & 0xff);
						const int alpha = std::clamp(255 - (white - black),0,255);	// (one that inverts: solid)
						const int red = std::min(alpha,static_cast<int>(onBlack[static_cast<size_t>(i)] >> 16 & 0xff));
						const int green = std::min(alpha,black);
						const int blue = std::min(alpha,static_cast<int>(onBlack[static_cast<size_t>(i)] & 0xff));
						reinterpret_cast<QRgb*>(image.scanLine(i / w))[i % w] = qRgba(red,green,blue,alpha);
					}
				}

				SelectObject(dc,before);
				DeleteObject(bitmap);
			}

			if (dc)
				DeleteDC(dc);

			return image;
		}
	}
#endif

	bool systemPenCursorQt(QCursor& cursor)
	{
#ifdef _WIN32
		const HCURSOR pen = LoadCursorW(nullptr,MAKEINTRESOURCEW(32631));	// IDC_PEN; today's winuser.h no longer names it
		ICONINFO info;

		if (!pen || !GetIconInfo(pen,&info))
			return false;

		// the size: the colours', or the mask's, which without colours holds two pictures one above the other
		BITMAP bitmap = {};
		const bool sized = GetObjectW(info.hbmColor ? info.hbmColor : info.hbmMask,sizeof(bitmap),&bitmap) != 0;

		if (info.hbmMask)
			DeleteObject(info.hbmMask);

		if (info.hbmColor)
			DeleteObject(info.hbmColor);

		const QImage image = sized ? cursorImage(pen,bitmap.bmWidth,info.hbmColor ? bitmap.bmHeight : bitmap.bmHeight / 2) : QImage();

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
