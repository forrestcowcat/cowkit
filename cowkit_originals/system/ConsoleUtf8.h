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

// CowKit 1.00.00 (requested by Forrest Cowcat: "win32 的部分 拿qt重写", what Qt has nothing for goes into CowKit).
// While one of these exists, the console the program was started from shows UTF-8 (Windows; elsewhere nothing
// happens). The console's code page belongs to the console window, not to the program: the one before is put back at
// the end, or the shell goes on in UTF-8 (Windows PowerShell then garbles Chinese input). No Qt.

#pragma once

namespace cowkit::originals
{
	class ConsoleUtf8
	{
	public:

		ConsoleUtf8();
		~ConsoleUtf8();

		ConsoleUtf8(const ConsoleUtf8&) = delete;
		ConsoleUtf8& operator = (const ConsoleUtf8&) = delete;

	private:

		unsigned int previous;	// 0: there is no console
	};
}
