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

#include <chrono>
#include <cstdio>
#include <cstdlib>

#include "LocalTime.h"

namespace cowkit::originals
{
	namespace
	{
		// days since 1970-01-01, Gregorian
		long long daysOf(long long y,int m,int d)
		{
			y -= m <= 2;
			const long long era = (y >= 0 ? y : y - 399) / 400;
			const long long yoe = y - era * 400;
			const long long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
			const long long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;

			return era * 146097 + doe - 719468;
		}

		// The short forms that C99 brought, in the older ones: msvcrt.dll, which MinGW's programs use, does not
		// know them, and then writes nothing at all.
		const char* spelled(char what)
		{
			switch (what)
			{
				case 'F': return "%Y-%m-%d";
				case 'T': return "%H:%M:%S";
				case 'R': return "%H:%M";
				case 'D': return "%m/%d/%y";
				case 'h': return "%b";
				default: return nullptr;
			}
		}

		std::tm split(std::time_t t,bool local)
		{
			std::tm tm {};
#ifdef _WIN32
			if (local) localtime_s(&tm,&t); else gmtime_s(&tm,&t);
#else
			if (local) localtime_r(&t,&tm); else gmtime_r(&t,&tm);
#endif
			return tm;
		}

		long long asUtc(const std::tm& tm)
		{
			return daysOf(tm.tm_year + 1900LL,tm.tm_mon + 1,tm.tm_mday) * 86400 + tm.tm_hour * 3600 + tm.tm_min * 60 + tm.tm_sec;
		}

		bool digits(const std::string& s,std::size_t& i,int count,int& value)
		{
			value = 0;

			for (int k = 0; k < count; ++k,++i)
			{
				if (i >= s.size() || s[i] < '0' || s[i] > '9') return false;

				value = value * 10 + (s[i] - '0');
			}

			return true;
		}

		bool sign(const std::string& s,std::size_t& i,char c)
		{
			return i < s.size() && s[i] == c && ++i;
		}
	}

	LocalTime::LocalTime(std::time_t moment,int microseconds)
		: seconds(moment), micro(microseconds), offset(static_cast<int>(asUtc(split(moment,true)) - static_cast<long long>(moment)))
	{
	}

	LocalTime LocalTime::now()
	{
		const long long us = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

		return LocalTime(static_cast<std::time_t>(us / 1000000),static_cast<int>(us % 1000000));
	}

	bool LocalTime::fromIso8601(const std::string& text,LocalTime& time)
	{
		std::size_t i = 0;
		int year,month,day,hour,minute,second,micro = 0;

		if (!digits(text,i,4,year) || !sign(text,i,'-') || !digits(text,i,2,month) || !sign(text,i,'-') || !digits(text,i,2,day)) return false;
		if (!sign(text,i,'T') && !sign(text,i,' ')) return false;
		if (!digits(text,i,2,hour) || !sign(text,i,':') || !digits(text,i,2,minute) || !sign(text,i,':') || !digits(text,i,2,second)) return false;
		if (month < 1 || month > 12 || day < 1 || day > 31 || hour > 23 || minute > 59 || second > 59) return false;

		if (sign(text,i,'.') || sign(text,i,','))
		{
			int worth = 100000;
			const std::size_t from = i;

			for (; i < text.size() && text[i] >= '0' && text[i] <= '9'; ++i,worth /= 10) micro += (text[i] - '0') * worth;

			if (i == from) return false;
		}

		const long long clock = daysOf(year,month,day) * 86400 + hour * 3600 + minute * 60 + second;

		if (i == text.size())	// no zone: this computer's
		{
			std::tm tm {};
			tm.tm_year = year - 1900;
			tm.tm_mon = month - 1;
			tm.tm_mday = day;
			tm.tm_hour = hour;
			tm.tm_min = minute;
			tm.tm_sec = second;
			tm.tm_isdst = -1;
			time = LocalTime(std::mktime(&tm),micro);

			return true;
		}

		int offset = 0;

		if (!sign(text,i,'Z'))
		{
			const int way = text[i] == '-' ? -1 : 1;
			int h,m = 0;

			if ((!sign(text,i,'+') && !sign(text,i,'-')) || !digits(text,i,2,h)) return false;

			if (i < text.size())
			{
				sign(text,i,':');
				if (!digits(text,i,2,m)) return false;
			}

			offset = way * (h * 3600 + m * 60);
		}

		if (i != text.size()) return false;

		time.seconds = static_cast<std::time_t>(clock - offset);
		time.micro = micro;
		time.offset = offset;

		return true;
	}

	std::string LocalTime::format(const std::string& how) const
	{
		const std::tm tm = split(seconds + offset,false);
		std::string plain;

		for (std::size_t i = 0; i < how.size(); ++i)
		{
			if (how[i] != '%' || i + 1 == how.size())
			{
				plain += how[i];
				continue;
			}

			std::size_t colons = 0;

			while (i + 1 + colons < how.size() && how[i + 1 + colons] == ':') ++colons;

			const char what = i + 1 + colons < how.size() ? how[i + 1 + colons] : 0;

			if (what == 'z')
			{
				const int a = std::abs(offset);
				char buffer[32];

				if (colons == 3 && a % 3600 == 0)
					std::snprintf(buffer,sizeof(buffer),"%c%02d",offset < 0 ? '-' : '+',a / 3600);
				else
					std::snprintf(buffer,sizeof(buffer),colons ? "%c%02d:%02d" : "%c%02d%02d",offset < 0 ? '-' : '+',a / 3600,a / 60 % 60);

				plain += buffer;
				i += 1 + colons;
			}
			else if (what == 'f' && !colons)
			{
				char buffer[16];
				std::snprintf(buffer,sizeof(buffer),"%06d",micro);
				plain += buffer;
				++i;
			}
			else if (const char* longer = spelled(what); longer && !colons)
			{
				plain += longer;
				++i;
			}
			else
			{
				plain += how[i];
				plain += how[++i];
			}
		}

		if (plain.empty()) return {};

		std::string out(plain.size() * 4 + 64,'\0');

		for (;;)
		{
			const std::size_t n = std::strftime(out.data(),out.size(),plain.c_str(),&tm);

			if (n || out.size() > 65536)
			{
				out.resize(n);
				return out;
			}

			out.resize(out.size() * 2);
		}
	}
}
