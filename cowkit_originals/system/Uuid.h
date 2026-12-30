// CowKit 1.00.05 (requested by Forrest Cowcat: "能翻qt的 这回全翻qt 不建议翻的 拿纯c++ 实现"): a random identifier (UUID, version 4) and its
// text, "0194cbd2-7c5e-4f0a-9d3e-2b1f6a8c4e70". Plain C++17, no Qt. First used in Forrest's Qt port of Ardour in place of
// boost::uuid; written natively.

#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace cowkit::originals
{
	class Uuid
	{
	public:

		Uuid() = default;	// all 0: none

		static Uuid random();

		// 32 hex digits, with or without the four dashes, with or without { }; else std::runtime_error
		static Uuid fromText(const std::string& text);
		std::string toText() const;	// small letters, with dashes

		bool isNone() const { return data == std::array<std::uint8_t,16>{}; }

		friend bool operator==(const Uuid& a,const Uuid& b) { return a.data == b.data; }
		friend bool operator!=(const Uuid& a,const Uuid& b) { return a.data != b.data; }
		friend bool operator<(const Uuid& a,const Uuid& b) { return a.data < b.data; }

		std::array<std::uint8_t,16> data{};
	};
}
