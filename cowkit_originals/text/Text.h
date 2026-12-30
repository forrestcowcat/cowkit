// CowKit 1.00.04 (requested by Forrest Cowcat: "能翻qt的 这回全翻qt 不建议翻的 拿纯c++ 实现"): small things done with text
// that the C++17 library has no function for. Plain C++17, no Qt. First used in Forrest's Qt port of Ardour in place
// of GLib's functions; written natively. (Regular expressions: std::regex.)

#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace cowkit::originals
{
	class Text
	{
	public:

		// A to Z like a to z, whatever the language; < 0, 0, > 0. atMost: compare no more than that
		static int compareNoCase(const char* a,const char* b,std::size_t atMost = static_cast<std::size_t>(-1));

		static bool matches(const std::string& pattern,const std::string& text);	// "*.so": * any, ? one character; the whole text

		// the pieces between any of these characters, empty ones left out (1.00.05)
		static std::vector<std::string> split(const std::string& text,const std::string& separators);

		static std::string toBase64(const void* data,std::size_t size);
		static std::string fromBase64(const std::string& text);	// what is no Base64 in between (line ends) is passed over

		static std::string sha1(const std::string& data);	// 40 hex digits; to name a thing, not to keep it safe

		// numbers with a point, whatever the language
		static std::string number(double value);	// 17 digits: read back, it is the same number
		static double toDouble(const char* text,char** end = nullptr);	// as strtod: errno is 0 or ERANGE afterwards

		// "/a/b c" <-> "file:///a/b%20c"; std::runtime_error: a path that is not absolute, a URI that is no file's
		static std::string fileUri(const std::string& path);
		static std::string pathOfUri(const std::string& uri);
	};
}
