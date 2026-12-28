// CowKit 1.00.04 (requested by Forrest Cowcat: "能翻qt的 这回全翻qt 不建议翻的 拿纯c++ 实现"): a moment as the clock on the wall
// shows it, with its distance to UTC. Plain C++17, no Qt. First used in Forrest's Qt port of Ardour in place of
// Glib::DateTime; written natively.

#pragma once

#include <ctime>
#include <string>

namespace cowkit::originals
{
	class LocalTime
	{
	public:

		LocalTime() = default;	// 1970
		explicit LocalTime(std::time_t moment,int microseconds = 0);	// in this computer's time zone

		static LocalTime now();

		// "2026-12-27T15:23:00.123456-08", also with "Z", "-08:00", "-0800" or nothing (this computer's zone); false: it is none
		static bool fromIso8601(const std::string& text,LocalTime& time);

		std::time_t moment() const { return seconds; }
		int microseconds() const { return micro; }
		int secondsEastOfUtc() const { return offset; }

		// as strftime, and: %f six digits of the second, %z +hhmm, %:z +hh:mm, %:::z +hh or +hh:mm, whichever is enough
		std::string format(const std::string& how) const;

	private:

		std::time_t seconds = 0;
		int micro = 0;
		int offset = 0;
	};
}
