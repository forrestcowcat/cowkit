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

// CowKit 1.00.01 (requested by Forrest Cowcat: "能翻qt的 这回全翻qt 不建议翻的 拿纯c++ 实现"): files and paths as
// std::string in UTF-8, on every system -- also on Windows, where the C library's functions take the system's code
// page and lose a Chinese name. Plain C++17 (std::filesystem), no Qt: for code that keeps its paths in std::string,
// with a GUI or without. First used in Hush Host in place of GLib's file functions; written natively.
//
// Paths come back with the system's own separator. A function that returns int gives 0, or -1 with the reason in errno.

#pragma once

#include <cstdint>
#include <cstdio>
#include <ctime>
#include <string>
#include <vector>

namespace cowkit::originals
{
	class FilePath
	{
	public:

#ifdef _WIN32
		static constexpr char separator = '\\';
		static constexpr char listSeparator = ';';	// between the folders of a PATH
#else
		static constexpr char separator = '/';
		static constexpr char listSeparator = ':';
#endif

		// "a", "b", "c" -> "a/b/c": one separator between two parts however many they have there; an empty part is left out
		template<typename... More>
		static std::string join(const std::string& first,const std::string& second,const More&... more)
		{
			return joined( {first,second,std::string(more)...} );
		}

		static std::string join(const std::vector<std::string>& parts) { return joined(parts); }

		static std::string folderOf(const std::string& path);	// "/a/b.wav" -> "/a"; "b.wav" -> "."; "/a/b/" -> "/a/b"
		static std::string nameOf(const std::string& path);	// "/a/b.wav" -> "b.wav"; "/a/b/" -> "b"; "" -> "."
		static bool isAbsolute(const std::string& path);
		static std::string withoutRoot(const std::string& path);	// "/a/b" -> "a/b", "C:\a" -> "a"; the same when it is not absolute

		// a link counts as what it leads to (isLink: the link itself)
		static bool exists(const std::string& path);
		static bool isFolder(const std::string& path);
		static bool isFile(const std::string& path);
		static bool isLink(const std::string& path);
		static bool isExecutable(const std::string& path);	// a file that may be run; Windows: by its ending (exe, com, bat, cmd)

		static bool mayWrite(const std::string& path);	// by the rights and the disk (read-only): access()
		static bool isSame(const std::string& a,const std::string& b);	// both there and one file or folder, whatever the way to it

		// 1.00.03: what the system knows about a file or folder (of what a link leads to)
		struct Status
		{
			long long size = 0;
			std::time_t read = 0,written = 0,changed = 0;	// st_atime, st_mtime, st_ctime
			bool folder = false,file = false,ownerMayWrite = false;
		};

		static int status(const std::string& path,Status& status);	// 0; -1 with errno
		static int setTimes(const std::string& path,std::time_t read,std::time_t written);

		static std::vector<std::string> namesIn(const std::string& folder);	// without "." and ".."; empty: none, or not readable

		// the whole file; std::runtime_error with the reason
		static std::string read(const std::string& path);
		// the whole file at once: written beside it and put in its place, so that a crash leaves the old one
		static void write(const std::string& path,const std::string& data);

		static int makeFolders(const std::string& path);	// with those above it; 0 when it is there already
		static int makeFolder(const std::string& path);	// this one only; -1 with EEXIST when it is there already
		static std::string makeTemporaryFolder(const std::string& beginning);	// new, only for this user; empty with errno
		static int makeTemporaryFile(char* pathEndingInXXXXXX);	// as mkstemp(): the X are replaced; an open descriptor, or -1 with errno
		static int remove(const std::string& path);	// a file or an empty folder
		static int rename(const std::string& from,const std::string& to);	// takes the place of a file that is there

		// as std::fopen; nullptr with errno
		static std::FILE* open(const std::string& path,const char* mode);

		// as POSIX's open(): a descriptor for read(), write(), close(); -1 with errno. flags, rights: O_RDONLY ..., 0644
		static int openDescriptor(const std::string& path,int flags,int rights = 0);

		static std::string currentFolder();
		static int setCurrentFolder(const std::string& path);

		// the text for an errno, e.g. "No such file or directory"
		static std::string errorText(int error);

	private:

		static std::string joined(const std::vector<std::string>& parts);
	};
}
