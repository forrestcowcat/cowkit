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
#include <objbase.h>
#include <shlobj.h>

#ifdef _MSC_VER
#pragma comment(lib,"shell32.lib")
#endif

#include <vector>
#else
#include <pwd.h>
#include <unistd.h>

#include <cstdio>
#include <filesystem>
#include <system_error>
#endif

#include "Environment.h"
#include "FilePath.h"
#include "UserFolders.h"

namespace cowkit::originals
{
	namespace
	{
		// an absolute path in the variable, or nothing
		std::string fromVariable(const char* name)
		{
			const std::string value = Environment::get(name);
			return FilePath::isAbsolute(value) ? value : std::string();
		}

		std::string withoutEndSeparator(std::string path)
		{
			while (path.size() > 1 && (path.back() == '/' || path.back() == FilePath::separator) && !FilePath::withoutRoot(path).empty())
				path.pop_back();

			return path;
		}

#ifdef _WIN32
		std::string known(int csidl)
		{
			wchar_t w[MAX_PATH] = {};

			if (SHGetFolderPathW(nullptr,csidl,nullptr,SHGFP_TYPE_CURRENT,w) != S_OK)
				return std::string();

			const int bytes = WideCharToMultiByte(CP_UTF8,0,w,-1,nullptr,0,nullptr,nullptr);
			std::string path(static_cast<std::size_t>(bytes > 1 ? bytes - 1 : 0),'\0');

			if (bytes > 1)
				WideCharToMultiByte(CP_UTF8,0,w,-1,&path[0],bytes,nullptr,nullptr);

			return path;
		}
#else
		// one line of ~/.config/user-dirs.dirs: XDG_DOCUMENTS_DIR="$HOME/Documents"
		std::string fromUserDirs(const std::string& name)
		{
			std::FILE* const file = FilePath::open(FilePath::join(UserFolders::settings(),"user-dirs.dirs"),"r");

			if (!file)
				return std::string();

			std::string found;
			char line[4096];

			while (std::fgets(line,sizeof(line),file))
			{
				const std::string s = line;
				const std::size_t start = s.find_first_not_of(" \t");

				if (start == std::string::npos || s.compare(start,name.size() + 2,name + "=\"") != 0)
					continue;

				const std::size_t from = start + name.size() + 2;
				const std::size_t to = s.find('"',from);

				if (to == std::string::npos)
					continue;

				const std::string value = s.substr(from,to - from);

				if (value.compare(0,5,"$HOME") == 0)
					found = withoutEndSeparator(UserFolders::home() + value.substr(5));
				else if (FilePath::isAbsolute(value))
					found = withoutEndSeparator(value);
			}

			std::fclose(file);
			return found;
		}
#endif
	}

	std::string UserFolders::home()
	{
		const std::string set = fromVariable("HOME");
#ifdef _WIN32
		if (!set.empty() && FilePath::isFolder(set))
			return set;

		const std::string profile = fromVariable("USERPROFILE");
		return !profile.empty() ? profile : known(CSIDL_PROFILE);
#else
		if (!Environment::get("HOME").empty())
			return Environment::get("HOME");

		const struct passwd* const user = ::getpwuid(::getuid());
		return user && user->pw_dir ? std::string(user->pw_dir) : std::string("/");
#endif
	}

	std::string UserFolders::temporary()
	{
#ifdef _WIN32
		std::string path = Environment::get("TEMP");

		if (path.empty())
			path = Environment::get("TMP");

		return withoutEndSeparator(!path.empty() ? path : FilePath::join(known(CSIDL_LOCAL_APPDATA),"Temp"));
#else
		const std::string path = Environment::get("TMPDIR");
		return withoutEndSeparator(!path.empty() ? path : std::string("/tmp"));
#endif
	}

	std::string UserFolders::documents()
	{
#ifdef _WIN32
		return known(CSIDL_PERSONAL);
#else
		return fromUserDirs("XDG_DOCUMENTS_DIR");
#endif
	}

	std::string UserFolders::localData()
	{
		const std::string set = Environment::get("XDG_DATA_HOME");

		if (!set.empty())
			return set;
#ifdef _WIN32
		return known(CSIDL_LOCAL_APPDATA);
#else
		return FilePath::join(home(),".local","share");
#endif
	}

	std::string UserFolders::settings()
	{
		const std::string set = Environment::get("XDG_CONFIG_HOME");

		if (!set.empty())
			return set;
#ifdef _WIN32
		return known(CSIDL_LOCAL_APPDATA);
#else
		return FilePath::join(home(),".config");
#endif
	}

	std::string UserFolders::everybodysData()
	{
		const std::string set = Environment::get("XDG_CONFIG_DIRS");
		const std::string first = set.substr(0,set.find(FilePath::listSeparator));

		if (!first.empty())
			return first;
#ifdef _WIN32
		return known(CSIDL_COMMON_APPDATA);
#else
		return "/etc/xdg";
#endif
	}

	std::string UserFolders::program()
	{
#ifdef _WIN32
		std::vector<wchar_t> w(MAX_PATH);

		for (;;)
		{
			const DWORD length = GetModuleFileNameW(nullptr,w.data(),static_cast<DWORD>(w.size()));

			if (length == 0)
				return std::string();

			if (length < w.size())
				break;

			w.resize(w.size() * 2);
		}

		const int bytes = WideCharToMultiByte(CP_UTF8,0,w.data(),-1,nullptr,0,nullptr,nullptr);
		std::string path(static_cast<std::size_t>(bytes > 1 ? bytes - 1 : 0),'\0');

		if (bytes > 1)
			WideCharToMultiByte(CP_UTF8,0,w.data(),-1,&path[0],bytes,nullptr,nullptr);
#else
		std::error_code error;
		const std::string path = std::filesystem::read_symlink("/proc/self/exe",error).u8string();
#endif
		if (path.empty())
			return path;

		const std::string folder = FilePath::folderOf(path);
		std::string name = FilePath::nameOf(folder);

		for (char& c : name)
			if (c >= 'A' && c <= 'Z')
				c = static_cast<char>(c - 'A' + 'a');

		return name == "bin" || name == "lib" ? FilePath::folderOf(folder) : folder;
	}
}
