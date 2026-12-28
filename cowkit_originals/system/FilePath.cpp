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

#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <initializer_list>
#include <stdexcept>
#include <system_error>

#include <random>

#include <sys/stat.h>
#include <sys/types.h>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <share.h>
#include <sys/utime.h>
#include <wchar.h>
#else
#include <fcntl.h>
#include <unistd.h>
#include <utime.h>
#endif

#include "FilePath.h"
#include "UserFolders.h"

namespace cowkit::originals
{
	namespace
	{
		namespace fs = std::filesystem;

		// UTF-8 <-> the system's
		fs::path native(const std::string& path)
		{
			return fs::u8path(path);
		}

		bool isSeparator(char c)
		{
#ifdef _WIN32
			return c == '/' || c == '\\';
#else
			return c == '/';
#endif
		}

		// how much of the path is the root, which no step up leaves: "/" 1, "C:\" 3, "C:" 2, "\\server\share" all of it
		std::size_t rootLength(const std::string& path)
		{
#ifdef _WIN32
			if (path.size() > 1 && path[1] == ':' && ((path[0] >= 'A' && path[0] <= 'Z') || (path[0] >= 'a' && path[0] <= 'z')))
				return path.size() > 2 && isSeparator(path[2]) ? 3 : 2;

			if (path.size() > 2 && isSeparator(path[0]) && isSeparator(path[1]) && !isSeparator(path[2]))
			{
				std::size_t i = 2;

				while (i < path.size() && !isSeparator(path[i])) ++i;	// server
				while (i < path.size() &&  isSeparator(path[i])) ++i;
				while (i < path.size() && !isSeparator(path[i])) ++i;	// share

				return i;
			}
#endif
			return !path.empty() && isSeparator(path[0]) ? 1 : 0;
		}

		int result(const std::error_code& error)
		{
			if (!error)
				return 0;

			errno = error.default_error_condition().value();
			return -1;
		}

		std::runtime_error problem(const char* what,const std::string& path,int error)
		{
			return std::runtime_error(std::string(what) + " \"" + path + "\": " + FilePath::errorText(error));
		}
	}

	std::string FilePath::joined(const std::vector<std::string>& parts)
	{
		std::string path;
		bool ends = false;	// the last part came with a separator at its end

		for (const std::string& part : parts)
		{
			if (part.empty())
				continue;

			if (path.empty())
			{
				path = part;
			}
			else
			{
				std::size_t begin = 0;

				while (begin < part.size() && isSeparator(part[begin]))
					++begin;

				std::size_t keep = path.size();

				while (keep > rootLength(path) && isSeparator(path[keep-1]))
					--keep;

				path.resize(keep);

				if (begin == part.size())	// separators only
				{
					ends = true;
					continue;
				}

				if (!isSeparator(path.back()))
					path += separator;

				path.append(part,begin,std::string::npos);
			}

			ends = isSeparator(part.back());
		}

		if (ends && !path.empty() && !isSeparator(path.back()))
			path += separator;

		return path;
	}

	std::string FilePath::folderOf(const std::string& path)
	{
		const std::size_t root = rootLength(path);
		std::size_t end = path.size();

		while (end > root && !isSeparator(path[end-1]))
			--end;

		while (end > root && isSeparator(path[end-1]))
			--end;

		if (end == 0)
			return ".";

		return path.substr(0,end);
	}

	std::string FilePath::nameOf(const std::string& path)
	{
		if (path.empty())
			return ".";

		std::size_t begin = rootLength(path);
		std::size_t end = path.size();

		while (end > begin && isSeparator(path[end-1]))
			--end;

		if (end == begin)
			return std::string(1,separator);

		for (std::size_t i = begin; i < end; ++i)
			if (isSeparator(path[i]))
				begin = i + 1;

		return path.substr(begin,end-begin);
	}

	bool FilePath::isAbsolute(const std::string& path)
	{
#ifdef _WIN32
		const std::size_t root = rootLength(path);
		return root != 0 && !(root == 2 && path[1] == ':');	// "C:name": in the drive's current folder
#else
		return rootLength(path) != 0;
#endif
	}

	bool FilePath::exists(const std::string& path)
	{
		std::error_code error;
		return !path.empty() && fs::exists(native(path),error);
	}

	bool FilePath::isFolder(const std::string& path)
	{
		std::error_code error;
		return !path.empty() && fs::is_directory(native(path),error);
	}

	bool FilePath::isFile(const std::string& path)
	{
		std::error_code error;
		return !path.empty() && fs::is_regular_file(native(path),error);
	}

	bool FilePath::isLink(const std::string& path)
	{
		std::error_code error;
		return !path.empty() && fs::is_symlink(native(path),error);
	}

	bool FilePath::isExecutable(const std::string& path)
	{
		if (!isFile(path))
			return false;

#ifdef _WIN32
		std::string end = native(path).extension().u8string();

		for (char& c : end)
			if (c >= 'A' && c <= 'Z')
				c = static_cast<char>(c - 'A' + 'a');

		return end == ".exe" || end == ".com" || end == ".bat" || end == ".cmd";
#else
		std::error_code error;
		const fs::perms p = fs::status(native(path),error).permissions();
		return !error && (p & (fs::perms::owner_exec|fs::perms::group_exec|fs::perms::others_exec)) != fs::perms::none;
#endif
	}

	std::vector<std::string> FilePath::namesIn(const std::string& folder)
	{
		std::vector<std::string> names;
		std::error_code error;

		for (fs::directory_iterator i(native(folder),error), end; !error && i != end; i.increment(error))
			names.push_back(i->path().filename().u8string());

		return names;
	}

	std::FILE* FilePath::open(const std::string& path,const char* mode)
	{
#ifdef _WIN32
		std::wstring m;

		for (const char* c = mode; *c; ++c)
			m += static_cast<wchar_t>(*c);

		return _wfsopen(native(path).c_str(),m.c_str(),_SH_DENYNO);
#else
		return std::fopen(path.c_str(),mode);
#endif
	}

	std::string FilePath::read(const std::string& path)
	{
		errno = 0;
		std::FILE* const file = open(path,"rb");

		if (!file)
			throw problem("Cannot open",path,errno);

		std::string data;
		char piece[16384];
		std::size_t n;

		while ((n = std::fread(piece,1,sizeof(piece),file)) > 0)
			data.append(piece,n);

		const int error = std::ferror(file) ? (errno ? errno : EIO) : 0;
		std::fclose(file);

		if (error)
			throw problem("Cannot read",path,error);

		return data;
	}

	void FilePath::write(const std::string& path,const std::string& data)
	{
		// a link stays a link: what it leads to is written
		std::string target = path;
		std::error_code error;

		if (isLink(path))
		{
			const fs::path real = fs::canonical(native(path),error);

			if (!error)
				target = real.u8string();
		}

		static std::atomic<unsigned int> count(0);
		const std::string beside = target + "." + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + "-" + std::to_string(++count) + ".tmp";

		errno = 0;
		std::FILE* const file = open(beside,"wb");

		if (!file)
			throw problem("Cannot write",path,errno);

		bool good = data.empty() || std::fwrite(data.data(),1,data.size(),file) == data.size();
		good = std::fclose(file) == 0 && good;

		if (!good)
		{
			const int e = errno ? errno : EIO;
			remove(beside);
			throw problem("Cannot write",path,e);
		}

		// the rights of the file that was there
		const fs::file_status old = fs::status(native(target),error);

		if (!error && fs::exists(old))
			fs::permissions(native(beside),old.permissions(),error);

		if (rename(beside,target) != 0)
		{
			const int e = errno;
			remove(beside);
			throw problem("Cannot write",path,e);
		}
	}

	int FilePath::makeFolders(const std::string& path)
	{
		if (isFolder(path))
			return 0;

		// (a separator at the end: create_directories() says "not made" of the empty name after it with some libraries)
		std::string p = path;

		while (p.size() > rootLength(p) && isSeparator(p.back()))
			p.pop_back();

		std::error_code error;
		fs::create_directories(native(p),error);

		if (!error && !isFolder(p))
			error = std::make_error_code(std::errc::not_a_directory);

		return result(error);
	}

	int FilePath::remove(const std::string& path)
	{
		std::error_code error;

		if (!fs::remove(native(path),error) && !error)
			error = std::make_error_code(std::errc::no_such_file_or_directory);

		return result(error);
	}

	int FilePath::rename(const std::string& from,const std::string& to)
	{
		std::error_code error;
		fs::rename(native(from),native(to),error);
		return result(error);
	}

	std::string FilePath::withoutRoot(const std::string& path)
	{
		std::size_t i = rootLength(path);

		while (i < path.size() && i > 0 && isSeparator(path[i]))
			++i;

		return path.substr(i);
	}

	bool FilePath::mayWrite(const std::string& path)
	{
#ifdef _WIN32
		return _waccess(native(path).c_str(),2) == 0;
#else
		return ::access(path.c_str(),W_OK) == 0;
#endif
	}

	bool FilePath::isSame(const std::string& a,const std::string& b)
	{
		std::error_code error;
		return fs::equivalent(native(a),native(b),error) && !error;
	}

	int FilePath::status(const std::string& path,Status& status)
	{
		status = Status();
#ifdef _WIN32
		// the C library does not find "C:\\a\\" with the separator at its end
		std::string p = path;

		while (p.size() > rootLength(p) && isSeparator(p.back()))
			p.pop_back();

		struct _stat64 s;

		if (_wstat64(native(p).c_str(),&s) != 0)
			return -1;

		status.folder = (s.st_mode & _S_IFMT) == _S_IFDIR;
		status.file   = (s.st_mode & _S_IFMT) == _S_IFREG;
		status.ownerMayWrite = (s.st_mode & _S_IWRITE) != 0;
#else
		struct stat s;

		if (::stat(path.c_str(),&s) != 0)
			return -1;

		status.folder = S_ISDIR(s.st_mode);
		status.file   = S_ISREG(s.st_mode);
		status.ownerMayWrite = (s.st_mode & S_IWUSR) != 0;
#endif
		status.size    = static_cast<long long>(s.st_size);
		status.read    = s.st_atime;
		status.written = s.st_mtime;
		status.changed = s.st_ctime;
		return 0;
	}

	int FilePath::setTimes(const std::string& path,std::time_t read,std::time_t written)
	{
#ifdef _WIN32
		struct __utimbuf64 times;
		times.actime  = read;
		times.modtime = written;
		return _wutime64(native(path).c_str(),&times);
#else
		struct utimbuf times;
		times.actime  = read;
		times.modtime = written;
		return ::utime(path.c_str(),&times);
#endif
	}

	int FilePath::makeFolder(const std::string& path)
	{
		std::error_code error;

		if (!fs::create_directory(native(path),error) && !error)
			error = std::make_error_code(std::errc::file_exists);

		return result(error);
	}

	std::string FilePath::makeTemporaryFolder(const std::string& beginning)
	{
		static const char letters[] = "abcdefghijklmnopqrstuvwxyz0123456789";
		std::random_device chance;

		for (int attempt = 0; attempt < 100; ++attempt)
		{
			std::string name = beginning;

			for (int i = 0; i < 8; ++i)
				name += letters[chance() % (sizeof(letters) - 1)];

			const std::string path = join(UserFolders::temporary(),name);
#ifdef _WIN32
			if (makeFolder(path) == 0)	// the user's own temporary folder is nobody else's already
				return path;
#else
			if (::mkdir(path.c_str(),0700) == 0)
				return path;
#endif
			if (errno != EEXIST)
				break;
		}

		return std::string();
	}

	int FilePath::makeTemporaryFile(char* path)
	{
		const std::size_t length = std::strlen(path);

		if (length < 6 || std::strcmp(path + length - 6,"XXXXXX") != 0)
		{
			errno = EINVAL;
			return -1;
		}

		static const char letters[] = "abcdefghijklmnopqrstuvwxyz0123456789";
		std::random_device chance;

		for (int attempt = 0; attempt < 100; ++attempt)
		{
			for (std::size_t i = length - 6; i < length; ++i)
				path[i] = letters[chance() % (sizeof(letters) - 1)];
#ifdef _WIN32
			const int descriptor = openDescriptor(path,_O_CREAT | _O_EXCL | _O_RDWR | _O_BINARY,0600);
#else
			const int descriptor = openDescriptor(path,O_CREAT | O_EXCL | O_RDWR,0600);
#endif
			if (descriptor != -1 || errno != EEXIST)
				return descriptor;
		}

		errno = EEXIST;
		return -1;
	}

	int FilePath::openDescriptor(const std::string& path,int flags,int rights)
	{
#ifdef _WIN32
		int descriptor = -1;
		const int error = _wsopen_s(&descriptor,native(path).c_str(),flags,_SH_DENYNO,rights & (_S_IREAD | _S_IWRITE));

		if (error != 0)
		{
			errno = error;
			return -1;
		}

		return descriptor;
#else
		int descriptor;

		do
			descriptor = ::open(path.c_str(),flags,static_cast<mode_t>(rights));
		while (descriptor == -1 && errno == EINTR);

		return descriptor;
#endif
	}

	std::string FilePath::currentFolder()
	{
		std::error_code error;
		const fs::path path = fs::current_path(error);
		return error ? std::string() : path.u8string();
	}

	int FilePath::setCurrentFolder(const std::string& path)
	{
		std::error_code error;
		fs::current_path(native(path),error);
		return result(error);
	}

	std::string FilePath::errorText(int error)
	{
		return std::generic_category().message(error);
	}
}
