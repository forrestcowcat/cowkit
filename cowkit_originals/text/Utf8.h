// CowKit 1.00.04 (requested by Forrest Cowcat: "能翻qt的 这回全翻qt 不建议翻的 拿纯c++ 实现"): text in UTF-8 as std::string and the
// other forms it comes in: UTF-16 (Windows, VST3), Latin-1 (old MIDI files, CD text), the system's own encoding.
// Plain C++17, no Qt. First used in Forrest's Qt port of Ardour in place of GLib's functions; written natively.

#pragma once

#include <cstddef>
#include <string>

namespace cowkit::originals
{
	class Utf8
	{
	public:

		static bool isValid(const std::string& text,std::size_t* goodUntil = nullptr);	// goodUntil: the first byte that is not right
		static std::size_t length(const std::string& text);	// in characters
		static std::string part(const std::string& text,std::size_t from,std::size_t count = std::string::npos);	// in characters

		// empty when the text is not right (or empty)
		static std::u16string toUtf16(const std::string& text);
		static std::string fromUtf16(const std::u16string& text);
		static std::string fromUtf16(const char16_t* text);	// up to the 0

#ifdef _WIN32
		// for the ...W functions
		static std::wstring toWide(const std::string& text);
		static std::string fromWide(const wchar_t* text);
#endif

		static std::string fromLatin1(const std::string& text);
		static std::string toLatin1(const std::string& text,char instead = '_');	// std::runtime_error when the text is not UTF-8

		// the system's encoding (Windows: the ANSI code page); std::runtime_error when it cannot be done
		static std::string fromLocal(const std::string& text);
		static std::string toLocal(const std::string& text);

		static std::string foldCase(const std::string& text);	// to compare without regard to case, all of Unicode

		static void append(std::string& text,char32_t character);
	};
}
