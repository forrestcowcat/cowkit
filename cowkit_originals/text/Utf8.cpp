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

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cwchar>
#include <langinfo.h>
#endif

#include "Utf8.h"

namespace cowkit::originals
{
	namespace
	{
		constexpr char32_t wrong = 0xFFFFFFFF;

		// the character at i, and i behind it; wrong: i stays
		char32_t next(const std::string& s,std::size_t& i)
		{
			const auto at = [&s](std::size_t k) { return static_cast<unsigned char>(s[k]); };
			const unsigned char a = at(i);

			if (a < 0x80)
			{
				++i;
				return a;
			}

			const int more = a >= 0xC2 && a < 0xE0 ? 1 : a >= 0xE0 && a < 0xF0 ? 2 : a >= 0xF0 && a < 0xF5 ? 3 : 0;

			if (!more || i + static_cast<std::size_t>(more) >= s.size()) return wrong;

			char32_t c = a & (0x3Fu >> more);

			for (int k = 1; k <= more; ++k)
			{
				const unsigned char b = at(i + static_cast<std::size_t>(k));

				if ((b & 0xC0) != 0x80) return wrong;

				c = (c << 6) | (b & 0x3Fu);
			}

			if ((more == 2 && c < 0x800) || (more == 3 && c < 0x10000) || c > 0x10FFFF || (c >= 0xD800 && c < 0xE000)) return wrong;

			i += static_cast<std::size_t>(more) + 1;

			return c;
		}

		std::size_t byteOf(const std::string& s,std::size_t character)	// where the character begins; s.size() behind the last
		{
			std::size_t i = 0;

			for (; i < s.size(); ++i)
			{
				if ((static_cast<unsigned char>(s[i]) & 0xC0) == 0x80) continue;
				if (!character--) break;
			}

			return i;
		}

		// Unicode CASE FOLDING (C + F), 15.1.0: from, to, every how many, plus
		struct Run { std::uint32_t from,to; std::uint8_t step; std::int32_t plus; };

		const Run runs[] = {
			{0x41,0x5A,1,32}, {0xB5,0xB5,1,775}, {0xC0,0xD6,1,32}, {0xD8,0xDE,1,32}, {0x100,0x12E,2,1}, {0x132,0x136,2,1},
			{0x139,0x147,2,1}, {0x14A,0x176,2,1}, {0x178,0x178,1,-121}, {0x179,0x17D,2,1}, {0x17F,0x17F,1,-268}, {0x181,0x181,1,210},
			{0x182,0x184,2,1}, {0x186,0x186,1,206}, {0x187,0x187,1,1}, {0x189,0x18A,1,205}, {0x18B,0x18B,1,1}, {0x18E,0x18E,1,79},
			{0x18F,0x18F,1,202}, {0x190,0x190,1,203}, {0x191,0x191,1,1}, {0x193,0x193,1,205}, {0x194,0x194,1,207}, {0x196,0x196,1,211},
			{0x197,0x197,1,209}, {0x198,0x198,1,1}, {0x19C,0x19C,1,211}, {0x19D,0x19D,1,213}, {0x19F,0x19F,1,214}, {0x1A0,0x1A4,2,1},
			{0x1A6,0x1A6,1,218}, {0x1A7,0x1A7,1,1}, {0x1A9,0x1A9,1,218}, {0x1AC,0x1AC,1,1}, {0x1AE,0x1AE,1,218}, {0x1AF,0x1AF,1,1},
			{0x1B1,0x1B2,1,217}, {0x1B3,0x1B5,2,1}, {0x1B7,0x1B7,1,219}, {0x1B8,0x1B8,1,1}, {0x1BC,0x1BC,1,1}, {0x1C4,0x1C4,1,2},
			{0x1C5,0x1C5,1,1}, {0x1C7,0x1C7,1,2}, {0x1C8,0x1C8,1,1}, {0x1CA,0x1CA,1,2}, {0x1CB,0x1DB,2,1}, {0x1DE,0x1EE,2,1},
			{0x1F1,0x1F1,1,2}, {0x1F2,0x1F4,2,1}, {0x1F6,0x1F6,1,-97}, {0x1F7,0x1F7,1,-56}, {0x1F8,0x21E,2,1}, {0x220,0x220,1,-130},
			{0x222,0x232,2,1}, {0x23A,0x23A,1,10795}, {0x23B,0x23B,1,1}, {0x23D,0x23D,1,-163}, {0x23E,0x23E,1,10792}, {0x241,0x241,1,1},
			{0x243,0x243,1,-195}, {0x244,0x244,1,69}, {0x245,0x245,1,71}, {0x246,0x24E,2,1}, {0x345,0x345,1,116}, {0x370,0x372,2,1},
			{0x376,0x376,1,1}, {0x37F,0x37F,1,116}, {0x386,0x386,1,38}, {0x388,0x38A,1,37}, {0x38C,0x38C,1,64}, {0x38E,0x38F,1,63},
			{0x391,0x3A1,1,32}, {0x3A3,0x3AB,1,32}, {0x3C2,0x3C2,1,1}, {0x3CF,0x3CF,1,8}, {0x3D0,0x3D0,1,-30}, {0x3D1,0x3D1,1,-25},
			{0x3D5,0x3D5,1,-15}, {0x3D6,0x3D6,1,-22}, {0x3D8,0x3EE,2,1}, {0x3F0,0x3F0,1,-54}, {0x3F1,0x3F1,1,-48}, {0x3F4,0x3F4,1,-60},
			{0x3F5,0x3F5,1,-64}, {0x3F7,0x3F7,1,1}, {0x3F9,0x3F9,1,-7}, {0x3FA,0x3FA,1,1}, {0x3FD,0x3FF,1,-130}, {0x400,0x40F,1,80},
			{0x410,0x42F,1,32}, {0x460,0x480,2,1}, {0x48A,0x4BE,2,1}, {0x4C0,0x4C0,1,15}, {0x4C1,0x4CD,2,1}, {0x4D0,0x52E,2,1},
			{0x531,0x556,1,48}, {0x10A0,0x10C5,1,7264}, {0x10C7,0x10C7,1,7264}, {0x10CD,0x10CD,1,7264}, {0x13F8,0x13FD,1,-8}, {0x1C80,0x1C80,1,-6222},
			{0x1C81,0x1C81,1,-6221}, {0x1C82,0x1C82,1,-6212}, {0x1C83,0x1C84,1,-6210}, {0x1C85,0x1C85,1,-6211}, {0x1C86,0x1C86,1,-6204}, {0x1C87,0x1C87,1,-6180},
			{0x1C88,0x1C88,1,35267}, {0x1C90,0x1CBA,1,-3008}, {0x1CBD,0x1CBF,1,-3008}, {0x1E00,0x1E94,2,1}, {0x1E9B,0x1E9B,1,-58}, {0x1EA0,0x1EFE,2,1},
			{0x1F08,0x1F0F,1,-8}, {0x1F18,0x1F1D,1,-8}, {0x1F28,0x1F2F,1,-8}, {0x1F38,0x1F3F,1,-8}, {0x1F48,0x1F4D,1,-8}, {0x1F59,0x1F5F,2,-8},
			{0x1F68,0x1F6F,1,-8}, {0x1FB8,0x1FB9,1,-8}, {0x1FBA,0x1FBB,1,-74}, {0x1FBE,0x1FBE,1,-7173}, {0x1FC8,0x1FCB,1,-86}, {0x1FD8,0x1FD9,1,-8},
			{0x1FDA,0x1FDB,1,-100}, {0x1FE8,0x1FE9,1,-8}, {0x1FEA,0x1FEB,1,-112}, {0x1FEC,0x1FEC,1,-7}, {0x1FF8,0x1FF9,1,-128}, {0x1FFA,0x1FFB,1,-126},
			{0x2126,0x2126,1,-7517}, {0x212A,0x212A,1,-8383}, {0x212B,0x212B,1,-8262}, {0x2132,0x2132,1,28}, {0x2160,0x216F,1,16}, {0x2183,0x2183,1,1},
			{0x24B6,0x24CF,1,26}, {0x2C00,0x2C2F,1,48}, {0x2C60,0x2C60,1,1}, {0x2C62,0x2C62,1,-10743}, {0x2C63,0x2C63,1,-3814}, {0x2C64,0x2C64,1,-10727},
			{0x2C67,0x2C6B,2,1}, {0x2C6D,0x2C6D,1,-10780}, {0x2C6E,0x2C6E,1,-10749}, {0x2C6F,0x2C6F,1,-10783}, {0x2C70,0x2C70,1,-10782}, {0x2C72,0x2C72,1,1},
			{0x2C75,0x2C75,1,1}, {0x2C7E,0x2C7F,1,-10815}, {0x2C80,0x2CE2,2,1}, {0x2CEB,0x2CED,2,1}, {0x2CF2,0x2CF2,1,1}, {0xA640,0xA66C,2,1},
			{0xA680,0xA69A,2,1}, {0xA722,0xA72E,2,1}, {0xA732,0xA76E,2,1}, {0xA779,0xA77B,2,1}, {0xA77D,0xA77D,1,-35332}, {0xA77E,0xA786,2,1},
			{0xA78B,0xA78B,1,1}, {0xA78D,0xA78D,1,-42280}, {0xA790,0xA792,2,1}, {0xA796,0xA7A8,2,1}, {0xA7AA,0xA7AA,1,-42308}, {0xA7AB,0xA7AB,1,-42319},
			{0xA7AC,0xA7AC,1,-42315}, {0xA7AD,0xA7AD,1,-42305}, {0xA7AE,0xA7AE,1,-42308}, {0xA7B0,0xA7B0,1,-42258}, {0xA7B1,0xA7B1,1,-42282}, {0xA7B2,0xA7B2,1,-42261},
			{0xA7B3,0xA7B3,1,928}, {0xA7B4,0xA7C2,2,1}, {0xA7C4,0xA7C4,1,-48}, {0xA7C5,0xA7C5,1,-42307}, {0xA7C6,0xA7C6,1,-35384}, {0xA7C7,0xA7C9,2,1},
			{0xA7D0,0xA7D0,1,1}, {0xA7D6,0xA7D8,2,1}, {0xA7F5,0xA7F5,1,1}, {0xAB70,0xABBF,1,-38864}, {0xFF21,0xFF3A,1,32}, {0x10400,0x10427,1,40},
			{0x104B0,0x104D3,1,40}, {0x10570,0x1057A,1,39}, {0x1057C,0x1058A,1,39}, {0x1058C,0x10592,1,39}, {0x10594,0x10595,1,39}, {0x10C80,0x10CB2,1,64},
			{0x118A0,0x118BF,1,32}, {0x16E40,0x16E5F,1,32}, {0x1E900,0x1E921,1,34},
		};

		// those that become more than one
		struct Many { std::uint32_t from; std::uint16_t to[3]; };

		const Many many[] = {
			{0xDF,{0x73,0x73}}, {0x130,{0x69,0x307}}, {0x149,{0x2BC,0x6E}}, {0x1F0,{0x6A,0x30C}}, {0x390,{0x3B9,0x308,0x301}}, {0x3B0,{0x3C5,0x308,0x301}},
			{0x587,{0x565,0x582}}, {0x1E96,{0x68,0x331}}, {0x1E97,{0x74,0x308}}, {0x1E98,{0x77,0x30A}}, {0x1E99,{0x79,0x30A}}, {0x1E9A,{0x61,0x2BE}},
			{0x1E9E,{0x73,0x73}}, {0x1F50,{0x3C5,0x313}}, {0x1F52,{0x3C5,0x313,0x300}}, {0x1F54,{0x3C5,0x313,0x301}}, {0x1F56,{0x3C5,0x313,0x342}}, {0x1F80,{0x1F00,0x3B9}},
			{0x1F81,{0x1F01,0x3B9}}, {0x1F82,{0x1F02,0x3B9}}, {0x1F83,{0x1F03,0x3B9}}, {0x1F84,{0x1F04,0x3B9}}, {0x1F85,{0x1F05,0x3B9}}, {0x1F86,{0x1F06,0x3B9}},
			{0x1F87,{0x1F07,0x3B9}}, {0x1F88,{0x1F00,0x3B9}}, {0x1F89,{0x1F01,0x3B9}}, {0x1F8A,{0x1F02,0x3B9}}, {0x1F8B,{0x1F03,0x3B9}}, {0x1F8C,{0x1F04,0x3B9}},
			{0x1F8D,{0x1F05,0x3B9}}, {0x1F8E,{0x1F06,0x3B9}}, {0x1F8F,{0x1F07,0x3B9}}, {0x1F90,{0x1F20,0x3B9}}, {0x1F91,{0x1F21,0x3B9}}, {0x1F92,{0x1F22,0x3B9}},
			{0x1F93,{0x1F23,0x3B9}}, {0x1F94,{0x1F24,0x3B9}}, {0x1F95,{0x1F25,0x3B9}}, {0x1F96,{0x1F26,0x3B9}}, {0x1F97,{0x1F27,0x3B9}}, {0x1F98,{0x1F20,0x3B9}},
			{0x1F99,{0x1F21,0x3B9}}, {0x1F9A,{0x1F22,0x3B9}}, {0x1F9B,{0x1F23,0x3B9}}, {0x1F9C,{0x1F24,0x3B9}}, {0x1F9D,{0x1F25,0x3B9}}, {0x1F9E,{0x1F26,0x3B9}},
			{0x1F9F,{0x1F27,0x3B9}}, {0x1FA0,{0x1F60,0x3B9}}, {0x1FA1,{0x1F61,0x3B9}}, {0x1FA2,{0x1F62,0x3B9}}, {0x1FA3,{0x1F63,0x3B9}}, {0x1FA4,{0x1F64,0x3B9}},
			{0x1FA5,{0x1F65,0x3B9}}, {0x1FA6,{0x1F66,0x3B9}}, {0x1FA7,{0x1F67,0x3B9}}, {0x1FA8,{0x1F60,0x3B9}}, {0x1FA9,{0x1F61,0x3B9}}, {0x1FAA,{0x1F62,0x3B9}},
			{0x1FAB,{0x1F63,0x3B9}}, {0x1FAC,{0x1F64,0x3B9}}, {0x1FAD,{0x1F65,0x3B9}}, {0x1FAE,{0x1F66,0x3B9}}, {0x1FAF,{0x1F67,0x3B9}}, {0x1FB2,{0x1F70,0x3B9}},
			{0x1FB3,{0x3B1,0x3B9}}, {0x1FB4,{0x3AC,0x3B9}}, {0x1FB6,{0x3B1,0x342}}, {0x1FB7,{0x3B1,0x342,0x3B9}}, {0x1FBC,{0x3B1,0x3B9}}, {0x1FC2,{0x1F74,0x3B9}},
			{0x1FC3,{0x3B7,0x3B9}}, {0x1FC4,{0x3AE,0x3B9}}, {0x1FC6,{0x3B7,0x342}}, {0x1FC7,{0x3B7,0x342,0x3B9}}, {0x1FCC,{0x3B7,0x3B9}}, {0x1FD2,{0x3B9,0x308,0x300}},
			{0x1FD3,{0x3B9,0x308,0x301}}, {0x1FD6,{0x3B9,0x342}}, {0x1FD7,{0x3B9,0x308,0x342}}, {0x1FE2,{0x3C5,0x308,0x300}}, {0x1FE3,{0x3C5,0x308,0x301}}, {0x1FE4,{0x3C1,0x313}},
			{0x1FE6,{0x3C5,0x342}}, {0x1FE7,{0x3C5,0x308,0x342}}, {0x1FF2,{0x1F7C,0x3B9}}, {0x1FF3,{0x3C9,0x3B9}}, {0x1FF4,{0x3CE,0x3B9}}, {0x1FF6,{0x3C9,0x342}},
			{0x1FF7,{0x3C9,0x342,0x3B9}}, {0x1FFC,{0x3C9,0x3B9}}, {0xFB00,{0x66,0x66}}, {0xFB01,{0x66,0x69}}, {0xFB02,{0x66,0x6C}}, {0xFB03,{0x66,0x66,0x69}},
			{0xFB04,{0x66,0x66,0x6C}}, {0xFB05,{0x73,0x74}}, {0xFB06,{0x73,0x74}}, {0xFB13,{0x574,0x576}}, {0xFB14,{0x574,0x565}}, {0xFB15,{0x574,0x56B}},
			{0xFB16,{0x57E,0x576}}, {0xFB17,{0x574,0x56D}},
		};
	}

	bool Utf8::isValid(const std::string& text,std::size_t* goodUntil)
	{
		std::size_t i = 0;

		while (i < text.size() && text[i] && next(text,i) != wrong) {}

		if (goodUntil) *goodUntil = i;

		return i == text.size();
	}

	std::size_t Utf8::length(const std::string& text)
	{
		return static_cast<std::size_t>(std::count_if(text.begin(),text.end(),[](char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; }));
	}

	std::string Utf8::part(const std::string& text,std::size_t from,std::size_t count)
	{
		const std::string rest = text.substr(byteOf(text,from));

		return count == std::string::npos ? rest : rest.substr(0,byteOf(rest,count));
	}

	std::u16string Utf8::toUtf16(const std::string& text)
	{
		std::u16string out;

		for (std::size_t i = 0; i < text.size();)
		{
			const char32_t c = next(text,i);

			if (c == wrong) return {};

			if (c < 0x10000)
				out += static_cast<char16_t>(c);
			else
			{
				out += static_cast<char16_t>(0xD800 + ((c - 0x10000) >> 10));
				out += static_cast<char16_t>(0xDC00 + ((c - 0x10000) & 0x3FF));
			}
		}

		return out;
	}

	std::string Utf8::fromUtf16(const std::u16string& text)
	{
		std::string out;

		for (std::size_t i = 0; i < text.size(); ++i)
		{
			char32_t c = text[i];

			if (c >= 0xD800 && c < 0xE000)
			{
				if (c >= 0xDC00 || i + 1 == text.size() || text[i + 1] < 0xDC00 || text[i + 1] > 0xDFFF) return {};

				c = 0x10000 + ((c - 0xD800) << 10) + (static_cast<char32_t>(text[++i]) - 0xDC00);
			}

			append(out,c);
		}

		return out;
	}

	std::string Utf8::fromUtf16(const char16_t* text)
	{
		return text ? fromUtf16(std::u16string(text)) : std::string();
	}

#ifdef _WIN32
	std::wstring Utf8::toWide(const std::string& text)
	{
		const std::u16string s = toUtf16(text);

		return std::wstring(s.begin(),s.end());
	}

	std::string Utf8::fromWide(const wchar_t* text)
	{
		return text ? fromUtf16(std::u16string(text,text + std::wcslen(text))) : std::string();
	}
#endif

	std::string Utf8::fromLatin1(const std::string& text)
	{
		std::string out;

		for (const char c : text) append(out,static_cast<unsigned char>(c));

		return out;
	}

	std::string Utf8::toLatin1(const std::string& text,char instead)
	{
		std::string out;

		for (std::size_t i = 0; i < text.size();)
		{
			const char32_t c = next(text,i);

			if (c == wrong) throw std::runtime_error("Invalid byte sequence in conversion input");

			out += c < 0x100 ? static_cast<char>(static_cast<unsigned char>(c)) : instead;
		}

		return out;
	}

#ifdef _WIN32
	std::string Utf8::fromLocal(const std::string& text)
	{
		if (text.empty()) return {};

		const int length = MultiByteToWideChar(CP_ACP,MB_ERR_INVALID_CHARS,text.data(),static_cast<int>(text.size()),nullptr,0);

		if (length <= 0) throw std::runtime_error("Invalid byte sequence in conversion input");

		std::wstring wide(static_cast<std::size_t>(length),L'\0');
		MultiByteToWideChar(CP_ACP,MB_ERR_INVALID_CHARS,text.data(),static_cast<int>(text.size()),wide.data(),length);

		return fromUtf16(std::u16string(wide.begin(),wide.end()));
	}

	std::string Utf8::toLocal(const std::string& text)
	{
		if (text.empty()) return {};

		const std::wstring wide = toWide(text);

		if (wide.empty()) throw std::runtime_error("Invalid byte sequence in conversion input");
		if (GetACP() == CP_UTF8) return text;

		BOOL lost = FALSE;
		const int length = WideCharToMultiByte(CP_ACP,WC_NO_BEST_FIT_CHARS,wide.data(),static_cast<int>(wide.size()),nullptr,0,nullptr,&lost);

		if (length <= 0 || lost) throw std::runtime_error("Cannot convert the text to the system's code page");

		std::string out(static_cast<std::size_t>(length),'\0');
		WideCharToMultiByte(CP_ACP,WC_NO_BEST_FIT_CHARS,wide.data(),static_cast<int>(wide.size()),out.data(),length,nullptr,nullptr);

		return out;
	}
#else
	std::string Utf8::fromLocal(const std::string& text)
	{
		if (!std::strcmp(nl_langinfo(CODESET),"UTF-8"))
		{
			if (!isValid(text)) throw std::runtime_error("Invalid byte sequence in conversion input");

			return text;
		}

		std::string out;
		std::mbstate_t state {};

		for (std::size_t i = 0; i < text.size();)
		{
			wchar_t c = 0;
			const std::size_t n = std::mbrtowc(&c,text.data() + i,text.size() - i,&state);

			if (n == static_cast<std::size_t>(-1) || n == static_cast<std::size_t>(-2)) throw std::runtime_error("Invalid byte sequence in conversion input");

			append(out,static_cast<char32_t>(c));
			i += n ? n : 1;
		}

		return out;
	}

	std::string Utf8::toLocal(const std::string& text)
	{
		if (!isValid(text)) throw std::runtime_error("Invalid byte sequence in conversion input");
		if (!std::strcmp(nl_langinfo(CODESET),"UTF-8")) return text;

		std::string out;
		std::mbstate_t state {};
		std::vector<char> bytes(MB_CUR_MAX);

		for (std::size_t i = 0; i < text.size();)
		{
			const std::size_t n = std::wcrtomb(bytes.data(),static_cast<wchar_t>(next(text,i)),&state);

			if (n == static_cast<std::size_t>(-1)) throw std::runtime_error("Cannot convert the text to the system's encoding");

			out.append(bytes.data(),n);
		}

		return out;
	}
#endif

	std::string Utf8::foldCase(const std::string& text)
	{
		std::string out;

		for (std::size_t i = 0; i < text.size();)
		{
			const char32_t c = next(text,i);

			if (c == wrong)
			{
				out += text[i++];
				continue;
			}

			const Many* m = std::lower_bound(std::begin(many),std::end(many),c,[](const Many& a,char32_t b) { return a.from < b; });

			if (m != std::end(many) && m->from == c)
			{
				for (const std::uint16_t to : m->to) if (to) append(out,to);
				continue;
			}

			const Run* r = std::lower_bound(std::begin(runs),std::end(runs),c,[](const Run& a,char32_t b) { return a.to < b; });

			append(out,r != std::end(runs) && r->from <= c && (c - r->from) % r->step == 0 ? static_cast<char32_t>(static_cast<std::int32_t>(c) + r->plus) : c);
		}

		return out;
	}

	void Utf8::append(std::string& text,char32_t c)
	{
		const auto add = [&text](char32_t byte) { text += static_cast<char>(static_cast<unsigned char>(byte)); };

		if (c < 0x80)
			add(c);
		else if (c < 0x800)
		{
			add(0xC0 | (c >> 6));
			add(0x80 | (c & 0x3F));
		}
		else if (c < 0x10000)
		{
			add(0xE0 | (c >> 12));
			add(0x80 | ((c >> 6) & 0x3F));
			add(0x80 | (c & 0x3F));
		}
		else
		{
			add(0xF0 | (c >> 18));
			add(0x80 | ((c >> 12) & 0x3F));
			add(0x80 | ((c >> 6) & 0x3F));
			add(0x80 | (c & 0x3F));
		}
	}
}
