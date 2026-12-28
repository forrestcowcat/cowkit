// CowKit 1.00.04 (requested by Forrest Cowcat: "能翻qt的 这回全翻qt 不建议翻的 拿纯c++ 实现"): a DLL / .so / .dylib opened while
// the program runs (plugins, parts of the program). Paths in UTF-8, also on Windows. Plain C++17, no Qt. First used in
// Forrest's Qt port of Ardour in place of Glib::Module; written natively.

#pragma once

#include <string>

namespace cowkit::originals
{
	class SharedLibrary
	{
	public:

		explicit SharedLibrary(const std::string& path);
		~SharedLibrary();	// closes it, unless keep() was called

		SharedLibrary(const SharedLibrary&) = delete;
		SharedLibrary& operator=(const SharedLibrary&) = delete;

		explicit operator bool() const { return handle != nullptr; }

		bool symbol(const char* name,void*& address) const;	// false: not there

		void keep() { kept = true; }	// stays in memory until the program ends

		static std::string error();	// the reason for what last went wrong in this thread

	private:

		void* handle = nullptr;
		bool kept = false;
	};
}
