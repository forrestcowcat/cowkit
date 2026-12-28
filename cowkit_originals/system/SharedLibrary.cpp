/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own parts. This one was first written for his Qt
 * port of Ardour; no Ardour code is used.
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
#include <windows.h>
#include "../text/Utf8.h"
#else
#include <dlfcn.h>
#endif

#include "SharedLibrary.h"

namespace cowkit::originals
{
	namespace
	{
		std::string& lastError()
		{
			static thread_local std::string text;
			return text;
		}

		void noteError()
		{
#ifdef _WIN32
			const DWORD code = GetLastError();
			wchar_t text[512] = {};
			FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,nullptr,code,0,text,512,nullptr);

			std::string s = Utf8::fromWide(text);

			while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();

			lastError() = s.empty() ? "error " + std::to_string(code) : s;
#else
			const char* text = dlerror();
			lastError() = text ? text : "unknown error";
#endif
		}
	}

	SharedLibrary::SharedLibrary(const std::string& path)
	{
#ifdef _WIN32
		// no message box of the system's about a missing DLL or an empty drive
		DWORD before = 0;
		SetThreadErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX,&before);
		handle = reinterpret_cast<void*>(LoadLibraryW(Utf8::toWide(path).c_str()));
		if (!handle) noteError();
		SetThreadErrorMode(before,nullptr);
#else
		handle = dlopen(path.c_str(),RTLD_NOW | RTLD_GLOBAL);
		if (!handle) noteError();
#endif
	}

	SharedLibrary::~SharedLibrary()
	{
		if (!handle || kept) return;
#ifdef _WIN32
		FreeLibrary(reinterpret_cast<HMODULE>(handle));
#else
		dlclose(handle);
#endif
	}

	bool SharedLibrary::symbol(const char* name,void*& address) const
	{
		address = nullptr;

		if (!handle)
		{
			lastError() = "the library is not open";
			return false;
		}
#ifdef _WIN32
		address = reinterpret_cast<void*>(GetProcAddress(reinterpret_cast<HMODULE>(handle),name));
#else
		address = dlsym(handle,name);
#endif
		if (!address) noteError();

		return address != nullptr;
	}

	std::string SharedLibrary::error()
	{
		return lastError();
	}
}
