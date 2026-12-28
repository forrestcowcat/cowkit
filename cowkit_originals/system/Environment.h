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

// CowKit 1.00.01 (requested by Forrest Cowcat): environment variables as std::string in UTF-8. On Windows the C
// library's getenv() / putenv() -- and Qt's qputenv() -- go through the system's code page: a PATH with a Chinese
// folder in it comes out broken. What is set here is seen by getenv(), by the system's functions and by programs
// started from this one. No Qt.

#pragma once

#include <string>

namespace cowkit::originals
{
	class Environment
	{
	public:

		static bool isSet(const char* name);	// also when it is empty (Windows has no empty ones)
		static std::string get(const char* name,const std::string& without = std::string());	// without: when it is not set
		static void set(const char* name,const std::string& value);
		static void unset(const char* name);

		static std::string userRealName();	// 1.00.04: the name of who is logged in, as the account has it; "Unknown" when it has none
	};
}
