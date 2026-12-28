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

#include "ConsoleUtf8.h"

namespace cowkit::originals
{
#ifdef _WIN32
	ConsoleUtf8::ConsoleUtf8()
	: previous(GetConsoleOutputCP())
	{
		SetConsoleOutputCP(CP_UTF8);
	}

	ConsoleUtf8::~ConsoleUtf8()
	{
		if (previous)
			SetConsoleOutputCP(previous);
	}
#else
	ConsoleUtf8::ConsoleUtf8()
	: previous(0)
	{
	}

	ConsoleUtf8::~ConsoleUtf8()
	{
		static_cast<void>(previous);
	}
#endif
}
