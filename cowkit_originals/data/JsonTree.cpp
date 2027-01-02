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

#include "JsonTree.h"

#include <locale>
#include <sstream>

namespace cowkit::originals
{
	class JsonReader
	{
	public:

		explicit JsonReader(const std::string& t) : text(t)
		{
			if (text.compare(0,3,"\xef\xbb\xbf") == 0)	// a byte order mark
				at = 3;
		}

		void whole(JsonTree& t)
		{
			element(t,0);
			skipSpace();
			if (at != text.size())
				wrong("garbage after data");
		}

	private:

		[[noreturn]] void wrong(const char* why) const
		{
			std::size_t line = 1;
			for (std::size_t i = 0; i < at && i < text.size(); ++i)
				line += text[i] == '\n';
			throw JsonTree::Error("line " + std::to_string(line) + ": " + why);
		}

		bool have(char c)
		{
			if (at >= text.size() || text[at] != c)
				return false;
			++at;
			return true;
		}

		bool haveDigit(std::string& to)
		{
			if (at >= text.size() || text[at] < '0' || text[at] > '9')
				return false;
			to += text[at++];
			return true;
		}

		void skipSpace()
		{
			while (have(' ') || have('\t') || have('\n') || have('\r')) {}
		}

		void element(JsonTree& t,int depth)
		{
			if (depth > 1000)
				wrong("nested too deep");
			skipSpace();
			if (have('{'))
				object(t,depth);
			else if (have('['))
				array(t,depth);
			else if (have('"'))
				string(t.value);
			else if (have('t'))
				word("rue"),t.value = "true";
			else if (have('f'))
				word("alse"),t.value = "false";
			else if (have('n'))
				word("ull"),t.value = "null";
			else
				number(t.value);
		}

		void word(const char* rest)
		{
			for (; *rest; ++rest)
			{
				if (!have(*rest))
					wrong("expected true, false or null");
			}
		}

		void object(JsonTree& t,int depth)
		{
			skipSpace();
			if (have('}'))
				return;
			do
			{
				skipSpace();
				if (!have('"'))
					wrong("expected key string");
				t.members.emplace_back();
				string(t.members.back().first);
				skipSpace();
				if (!have(':'))
					wrong("expected ':'");
				element(t.members.back().second,depth + 1);
				skipSpace();
			}
			while (have(','));
			if (!have('}'))
				wrong("expected '}' or ','");
		}

		void array(JsonTree& t,int depth)
		{
			skipSpace();
			if (have(']'))
				return;
			do
			{
				t.members.emplace_back();
				element(t.members.back().second,depth + 1);
				skipSpace();
			}
			while (have(','));
			if (!have(']'))
				wrong("expected ']' or ','");
		}

		void number(std::string& to)
		{
			const bool minus = have('-');
			if (minus)
				to += '-';
			if (have('0'))
				to += '0';
			else
			{
				if (!haveDigit(to))
					wrong(minus ? "expected digits after -" : "expected value");
				while (haveDigit(to)) {}
			}
			if (have('.'))
			{
				to += '.';
				digits(to,"need at least one digit after '.'");
			}
			if (at < text.size() && (text[at] == 'e' || text[at] == 'E'))
			{
				to += text[at++];
				if (at < text.size() && (text[at] == '+' || text[at] == '-'))
					to += text[at++];
				digits(to,"need at least one digit in exponent");
			}
		}

		void digits(std::string& to,const char* why)
		{
			if (!haveDigit(to))
				wrong(why);
			while (haveDigit(to)) {}
		}

		void string(std::string& to)	// after the first quote
		{
			for (;;)
			{
				if (at >= text.size())
					wrong("unterminated string");
				const unsigned char c = static_cast<unsigned char>(text[at]);
				if (c == '"')
				{
					++at;
					return;
				}
				if (c == '\\')
				{
					++at;
					escape(to);
					continue;
				}
				if (c < 0x20)
					wrong("control character in a string");
				// UTF-8: a first byte and the right number of others
				const int more = c < 0x80 ? 0 : c < 0xc0 ? -1 : c < 0xe0 ? 1 : c < 0xf0 ? 2 : c < 0xf8 ? 3 : -1;
				if (more < 0)
					wrong("invalid code sequence");
				to += text[at++];
				for (int i = 0; i < more; ++i)
				{
					if (at >= text.size() || (static_cast<unsigned char>(text[at]) & 0xc0) != 0x80)
						wrong("invalid code sequence");
					to += text[at++];
				}
			}
		}

		void escape(std::string& to)
		{
			const char c = at < text.size() ? text[at] : '\0';
			switch (c)
			{
				case '"': case '\\': case '/': to += c; break;
				case 'b': to += '\b'; break;
				case 'f': to += '\f'; break;
				case 'n': to += '\n'; break;
				case 'r': to += '\r'; break;
				case 't': to += '\t'; break;
				case 'u': ++at; character(to); return;
				default: wrong("invalid escape sequence");
			}
			++at;
		}

		unsigned fourDigits()
		{
			unsigned u = 0;
			for (int i = 0; i < 4; ++i,++at)
			{
				const char c = at < text.size() ? text[at] : '\0';
				unsigned d = 0;
				if (c >= '0' && c <= '9')
					d = static_cast<unsigned>(c - '0');
				else if (c >= 'a' && c <= 'f')
					d = static_cast<unsigned>(c - 'a' + 10);
				else if (c >= 'A' && c <= 'F')
					d = static_cast<unsigned>(c - 'A' + 10);
				else
					wrong("invalid escape sequence");
				u = u * 16 + d;
			}
			return u;
		}

		void character(std::string& to)	// after \u
		{
			unsigned u = fourDigits();
			if ((u & 0xfc00) == 0xdc00)
				wrong("invalid codepoint, stray low surrogate");
			if ((u & 0xfc00) == 0xd800)
			{
				if (!have('\\') || !have('u'))
					wrong("invalid codepoint, stray high surrogate");
				const unsigned low = fourDigits();
				if ((low & 0xfc00) != 0xdc00)
					wrong("expected low surrogate after high surrogate");
				u = 0x10000 + (((u & 0x3ff) << 10) | (low & 0x3ff));
			}
			const auto byte = [&to](unsigned b) { to += static_cast<char>(static_cast<unsigned char>(b)); };
			if (u < 0x80)
				byte(u);
			else if (u < 0x800)
				byte(0xc0 | (u >> 6)),byte(0x80 | (u & 0x3f));
			else if (u < 0x10000)
				byte(0xe0 | (u >> 12)),byte(0x80 | ((u >> 6) & 0x3f)),byte(0x80 | (u & 0x3f));
			else
				byte(0xf0 | (u >> 18)),byte(0x80 | ((u >> 12) & 0x3f)),byte(0x80 | ((u >> 6) & 0x3f)),byte(0x80 | (u & 0x3f));
		}

		const std::string& text;
		std::size_t at = 0;
	};
}

using namespace cowkit::originals;

namespace
{
	// spaces around it are allowed, anything else is not
	template <class T>
	bool readValue(const std::string& text,T& t,bool words = false)
	{
		std::istringstream s(text);
		s.imbue(std::locale::classic());	// a point, whatever the language
		if (words)
			s.setf(std::ios_base::boolalpha);
		s >> t;
		if (s.fail())
			return false;
		if (!s.eof())
			s >> std::ws;
		return s.eof();
	}

	template <class T>
	std::optional<T> number(const std::string& text)
	{
		T t{};
		return readValue(text,t) ? std::optional<T>(t) : std::nullopt;
	}
}

JsonTree JsonTree::read(const std::string& text)
{
	JsonTree t;
	JsonReader(text).whole(t);
	return t;
}

std::size_t JsonTree::count(const std::string& name) const
{
	std::size_t n = 0;
	for (const Member& m : members)
		n += m.first == name;
	return n;
}

const JsonTree* JsonTree::find(const std::string& path) const
{
	const JsonTree* t = this;
	for (std::size_t at = 0; at < path.size(); )
	{
		const std::size_t dot = path.find('.',at);
		const std::string name = path.substr(at,dot == std::string::npos ? dot : dot - at);
		at = dot == std::string::npos ? path.size() : dot + 1;

		const JsonTree* next = nullptr;
		for (const Member& m : t->members)
		{
			if (m.first == name)
			{
				next = &m.second;
				break;
			}
		}
		if (!next)
			return nullptr;
		t = next;
	}
	return t;
}

template <> std::optional<std::string> JsonTree::as<std::string>() const { return value; }
template <> std::optional<int> JsonTree::as<int>() const { return number<int>(value); }
template <> std::optional<long> JsonTree::as<long>() const { return number<long>(value); }
template <> std::optional<long long> JsonTree::as<long long>() const { return number<long long>(value); }
template <> std::optional<double> JsonTree::as<double>() const { return number<double>(value); }

template <> std::optional<bool> JsonTree::as<bool>() const
{
	bool b = false;
	return readValue(value,b) || readValue(value,b,true) ? std::optional<bool>(b) : std::nullopt;
}
