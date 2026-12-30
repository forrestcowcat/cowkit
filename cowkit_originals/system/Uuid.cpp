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

#include "Uuid.h"

#include <random>
#include <stdexcept>

using namespace cowkit::originals;

Uuid Uuid::random()
{
	std::random_device source;	// the system's
	Uuid u;
	for (std::size_t i = 0; i < 16; i += 4)
	{
		const std::uint32_t r = source();
		for (std::size_t j = 0; j < 4; ++j)
			u.data[i + j] = static_cast<std::uint8_t>(r >> (8 * j));
	}
	u.data[6] = static_cast<std::uint8_t>((u.data[6] & 0x0f) | 0x40);	// version 4
	u.data[8] = static_cast<std::uint8_t>((u.data[8] & 0x3f) | 0x80);	// RFC 4122's kind
	return u;
}

Uuid Uuid::fromText(const std::string& text)
{
	const auto wrong = [] { return std::runtime_error("invalid uuid string"); };

	std::size_t at = 0;
	const auto next = [&]() -> char
	{
		if (at >= text.size())
			throw wrong();
		return text[at++];
	};
	const auto hex = [&](char c) -> int
	{
		if (c >= '0' && c <= '9') return c - '0';
		if (c >= 'a' && c <= 'f') return c - 'a' + 10;
		if (c >= 'A' && c <= 'F') return c - 'A' + 10;
		throw wrong();
	};

	Uuid u;
	char c = next();
	const bool brace = c == '{';
	if (brace)
		c = next();

	bool dashes = false;
	for (std::size_t i = 0; i < 16; ++i)
	{
		if (i != 0)
		{
			c = next();
			if (i == 4)
			{
				dashes = c == '-';
				if (dashes)
					c = next();
			}
			else if (dashes && (i == 6 || i == 8 || i == 10))
			{
				if (c != '-')
					throw wrong();
				c = next();
			}
		}
		const int high = hex(c);
		u.data[i] = static_cast<std::uint8_t>(high * 16 + hex(next()));
	}

	if (brace && next() != '}')
		throw wrong();
	if (at != text.size())
		throw wrong();
	return u;
}

std::string Uuid::toText() const
{
	static const char digits[] = "0123456789abcdef";
	std::string s;
	s.reserve(36);
	for (std::size_t i = 0; i < 16; ++i)
	{
		if (i == 4 || i == 6 || i == 8 || i == 10)
			s += '-';
		s += digits[data[i] >> 4];
		s += digits[data[i] & 15];
	}
	return s;
}
