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
#include <stdlib.h>
#include <vector>
#ifdef _MSC_VER
#pragma comment(lib,"advapi32")	// GetUserNameW
#endif
#else
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <pwd.h>
#include <unistd.h>
#endif

#include "../text/Utf8.h"
#include "Environment.h"

namespace cowkit::originals
{
#ifdef _WIN32
	namespace
	{
		std::wstring wide(const std::string& text)
		{
			const int n = MultiByteToWideChar(CP_UTF8,0,text.data(),static_cast<int>(text.size()),nullptr,0);
			std::wstring w(static_cast<std::size_t>(n > 0 ? n : 0),L'\0');

			if (n > 0)
				MultiByteToWideChar(CP_UTF8,0,text.data(),static_cast<int>(text.size()),&w[0],n);

			return w;
		}

		bool look(const char* name,std::string& value)
		{
			const std::wstring n = wide(name);
			std::vector<wchar_t> w(256);

			for (;;)
			{
				SetLastError(ERROR_SUCCESS);
				const DWORD length = GetEnvironmentVariableW(n.c_str(),w.data(),static_cast<DWORD>(w.size()));

				if (length == 0)
				{
					value.clear();
					return GetLastError() != ERROR_ENVVAR_NOT_FOUND;
				}

				if (length >= w.size())
				{
					w.resize(static_cast<std::size_t>(length) + 1);
					continue;
				}

				const int bytes = WideCharToMultiByte(CP_UTF8,0,w.data(),static_cast<int>(length),nullptr,0,nullptr,nullptr);
				value.assign(static_cast<std::size_t>(bytes > 0 ? bytes : 0),'\0');

				if (bytes > 0)
					WideCharToMultiByte(CP_UTF8,0,w.data(),static_cast<int>(length),&value[0],bytes,nullptr,nullptr);

				return true;
			}
		}
	}

	bool Environment::isSet(const char* name)
	{
		std::string value;
		return look(name,value);
	}

	std::string Environment::get(const char* name,const std::string& without)
	{
		std::string value;
		return look(name,value) ? value : without;
	}

	void Environment::set(const char* name,const std::string& value)
	{
		_wputenv_s(wide(name).c_str(),wide(value).c_str());	// the C library's copy and the system's
	}

	void Environment::unset(const char* name)
	{
		_wputenv_s(wide(name).c_str(),L"");
	}
#else
	bool Environment::isSet(const char* name)
	{
		return std::getenv(name) != nullptr;
	}

	std::string Environment::get(const char* name,const std::string& without)
	{
		const char* const value = std::getenv(name);
		return value ? std::string(value) : without;
	}

	void Environment::set(const char* name,const std::string& value)
	{
		::setenv(name,value.c_str(),1);
	}

	void Environment::unset(const char* name)
	{
		::unsetenv(name);
	}
#endif

	std::string Environment::userRealName()
	{
		std::string name;
#ifdef _WIN32
		wchar_t wide[257] = {};
		DWORD size = 257;

		if (GetUserNameW(wide,&size)) name = Utf8::fromWide(wide);
#else
		if (const passwd* user = getpwuid(getuid()))
		{
			const std::string login = user->pw_name ? user->pw_name : "";
			std::string field = user->pw_gecos ? user->pw_gecos : "";	// "Name,room,phone"; & stands for the login name

			field.resize(std::min(field.size(),field.find(',')));

			for (const char c : field)
			{
				if (c != '&')
				{
					name += c;
					continue;
				}

				name += login;
				if (!login.empty()) name[name.size() - login.size()] = static_cast<char>(std::toupper(static_cast<unsigned char>(login[0])));
			}
		}
#endif
		return name.empty() ? "Unknown" : name;
	}
}
