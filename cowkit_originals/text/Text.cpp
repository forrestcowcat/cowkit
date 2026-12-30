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

#include <array>
#include <cerrno>
#include <charconv>
#include <clocale>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <stdexcept>

#include <locale.h>
#if defined(__APPLE__)
#include <xlocale.h>
#endif

#include "../system/FilePath.h"
#include "Text.h"
#include "Utf8.h"

namespace cowkit::originals
{
	namespace
	{
		int lower(char c)
		{
			return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : static_cast<unsigned char>(c);
		}

		const char base64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

		int hexDigit(char c)
		{
			return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
		}
	}

	int Text::compareNoCase(const char* a,const char* b,std::size_t atMost)
	{
		for (; atMost; --atMost,++a,++b)
		{
			const int difference = lower(*a) - lower(*b);

			if (difference || !*a) return difference;
		}

		return 0;
	}

	bool Text::matches(const std::string& pattern,const std::string& text)
	{
		const auto step = [&text](std::size_t i)	// behind the character at i
		{
			do ++i; while (i < text.size() && (static_cast<unsigned char>(text[i]) & 0xC0) == 0x80);

			return i;
		};

		std::size_t p = 0,t = 0,star = std::string::npos,from = 0;

		while (t < text.size())
		{
			if (p < pattern.size() && pattern[p] == '*')
			{
				star = p++;
				from = t;
			}
			else if (p < pattern.size() && pattern[p] == '?')
			{
				++p;
				t = step(t);
			}
			else if (p < pattern.size() && pattern[p] == text[t])
			{
				++p;
				++t;
			}
			else if (star != std::string::npos)
			{
				p = star + 1;
				t = from = step(from);
			}
			else
				return false;
		}

		while (p < pattern.size() && pattern[p] == '*') ++p;

		return p == pattern.size();
	}

	std::vector<std::string> Text::split(const std::string& text,const std::string& separators)
{
	std::vector<std::string> pieces;
	for (std::size_t at = text.find_first_not_of(separators); at != std::string::npos; )
	{
		const std::size_t to = text.find_first_of(separators,at);
		pieces.push_back(text.substr(at,to == std::string::npos ? to : to - at));
		at = to == std::string::npos ? to : text.find_first_not_of(separators,to);
	}
	return pieces;
}

std::string Text::toBase64(const void* data,std::size_t size)
	{
		const unsigned char* d = static_cast<const unsigned char*>(data);
		std::string out;
		out.reserve((size + 2) / 3 * 4);

		for (std::size_t i = 0; i < size; i += 3)
		{
			const std::uint32_t v = static_cast<std::uint32_t>(d[i] << 16 | (i + 1 < size ? d[i + 1] : 0) << 8 | (i + 2 < size ? d[i + 2] : 0));

			out += base64[v >> 18];
			out += base64[(v >> 12) & 63];
			out += i + 1 < size ? base64[(v >> 6) & 63] : '=';
			out += i + 2 < size ? base64[v & 63] : '=';
		}

		return out;
	}

	std::string Text::fromBase64(const std::string& text)
	{
		static const std::array<signed char,256> value = []
		{
			std::array<signed char,256> v;
			v.fill(-1);
			for (int i = 0; i < 64; ++i) v[static_cast<unsigned char>(base64[i])] = static_cast<signed char>(i);
			v['='] = 0;
			return v;
		}();

		std::string out;
		out.reserve(text.size() / 4 * 3);
		std::uint32_t v = 0;
		int count = 0,fill = 0;

		for (const char c : text)
		{
			const int x = value[static_cast<unsigned char>(c)];

			if (x < 0) continue;

			v = v << 6 | static_cast<std::uint32_t>(x);
			fill = c == '=' ? fill + 1 : 0;

			if (++count == 4)
			{
				out += static_cast<char>(v >> 16 & 255);
				if (fill < 2) out += static_cast<char>(v >> 8 & 255);
				if (fill < 1) out += static_cast<char>(v & 255);
				v = 0;
				count = fill = 0;
			}
		}

		return out;
	}

	std::string Text::sha1(const std::string& data)
	{
		const auto turn = [](std::uint32_t x,int n) { return x << n | x >> (32 - n); };

		std::uint32_t h[5] = { 0x67452301,0xEFCDAB89,0x98BADCFE,0x10325476,0xC3D2E1F0 };
		std::string d = data;
		const std::uint64_t bits = static_cast<std::uint64_t>(data.size()) * 8;

		d += static_cast<char>(-128);	// 0x80
		while (d.size() % 64 != 56) d += '\0';
		for (int i = 56; i >= 0; i -= 8) d += static_cast<char>(bits >> i & 255);

		for (std::size_t block = 0; block < d.size(); block += 64)
		{
			std::uint32_t w[80];

			for (std::size_t i = 0; i < 16; ++i)
			{
				w[i] = 0;
				for (std::size_t k = 0; k < 4; ++k) w[i] = w[i] << 8 | static_cast<unsigned char>(d[block + i * 4 + k]);
			}

			for (int i = 16; i < 80; ++i) w[i] = turn(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16],1);

			std::uint32_t a = h[0],b = h[1],c = h[2],e = h[3],f = h[4];

			for (int i = 0; i < 80; ++i)
			{
				const std::uint32_t mixed = i < 20 ? ((b & c) | (~b & e)) + 0x5A827999 : i < 40 ? (b ^ c ^ e) + 0x6ED9EBA1
					: i < 60 ? ((b & c) | (b & e) | (c & e)) + 0x8F1BBCDC : (b ^ c ^ e) + 0xCA62C1D6;
				const std::uint32_t now = turn(a,5) + mixed + f + w[i];

				f = e;
				e = c;
				c = turn(b,30);
				b = a;
				a = now;
			}

			h[0] += a;
			h[1] += b;
			h[2] += c;
			h[3] += e;
			h[4] += f;
		}

		std::string out;

		for (const std::uint32_t x : h)
			for (int i = 28; i >= 0; i -= 4) out += "0123456789abcdef"[x >> i & 15];

		return out;
	}

	std::string Text::number(double value)
	{
		char buffer[64];
		const auto done = std::to_chars(buffer,buffer + sizeof(buffer),value,std::chars_format::general,17);

		return std::string(buffer,done.ptr);
	}

	double Text::toDouble(const char* text,char** end)
	{
		errno = 0;
#ifdef _WIN32
		static const _locale_t plain = _create_locale(LC_ALL,"C");
		return _strtod_l(text,end,plain);
#else
		static const locale_t plain = newlocale(LC_ALL_MASK,"C",static_cast<locale_t>(nullptr));
		return strtod_l(text,end,plain);
#endif
	}

	std::string Text::fileUri(const std::string& path)
	{
		if (!FilePath::isAbsolute(path)) throw std::runtime_error("The pathname \"" + path + "\" is not an absolute path");

		std::string out = "file://";

		for (std::size_t i = 0; i < path.size(); ++i)
		{
			char c = path[i];
#ifdef _WIN32
			if (c == '\\') c = '/';
			if (!i && c != '/') out += '/';
#endif
			if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c && std::strchr("0123456789!$&'()*+,-./:=@_~",c)))
				out += c;
			else
			{
				out += '%';
				out += "0123456789ABCDEF"[static_cast<unsigned char>(c) >> 4];
				out += "0123456789ABCDEF"[c & 15];
			}
		}

		return out;
	}

	std::string Text::pathOfUri(const std::string& uri)
	{
		const auto no = [&uri](const char* why) { return std::runtime_error("The URI \"" + uri + "\" " + why); };

		if (compareNoCase(uri.c_str(),"file:/",6)) throw no("is not an absolute URI using the \"file\" scheme");

		std::size_t i = 5;	// at the "/"

		if (uri.compare(i,2,"//") == 0)	// a computer's name, mostly empty, is passed over
		{
			i = uri.find('/',i + 2);

			if (i == std::string::npos) throw no("is invalid");
		}

		std::string out;

		for (; i < uri.size(); ++i)
		{
			char c = uri[i];

			if (c == '#') throw no("may not include a \"#\"");

			if (c == '%')
			{
				const int a = i + 1 < uri.size() ? hexDigit(uri[i + 1]) : -1;
				const int b = i + 2 < uri.size() ? hexDigit(uri[i + 2]) : -1;

				c = static_cast<char>(a * 16 + b);

				if (a < 0 || b < 0 || !c || c == '/') throw no("contains invalidly escaped characters");

				i += 2;
			}

			out += c;
		}
#ifdef _WIN32
		if (out.size() > 2 && lower(out[1]) >= 'a' && lower(out[1]) <= 'z' && (out[2] == ':' || out[2] == '|'))
		{
			out[2] = ':';
			out.erase(0,1);
		}

		for (char& c : out) if (c == '/') c = '\\';
#endif
		return out;
	}
}
