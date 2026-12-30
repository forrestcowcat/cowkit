// CowKit 1.00.05 (requested by Forrest Cowcat: "能翻qt的 这回全翻qt 不建议翻的 拿纯c++ 实现"): v * n / d of 64-bit whole numbers, with the
// product kept in full (128 bits). For compilers that have no 128-bit number (MSVC). Plain C++17, no Qt. First used in
// Forrest's Qt port of Ardour in place of boost::multiprecision; written natively.

#pragma once

#include <cstdint>
#include <limits>
#include <stdexcept>

namespace cowkit::originals
{
	class MulDiv
	{
	public:

		// v * n + add * (the sign of v * n), divided by d, the rest cut off (towards 0). add >= 0. What does not fit into
		// the result is the nearest number that does; d 0: std::overflow_error
		static std::int64_t calculate(std::int64_t v,std::int64_t n,std::int64_t d,std::uint64_t add = 0)
		{
			if (d == 0)
				throw std::overflow_error("division by zero");

			const bool minusProduct = (v < 0) != (n < 0) && v != 0 && n != 0;
			const bool minus = minusProduct != (d < 0);

			std::uint64_t high;
			std::uint64_t low;
			multiply(magnitude(v),magnitude(n),high,low);
			low += add;
			if (low < add)
				++high;

			const std::uint64_t divisor = magnitude(d);
			const std::uint64_t most = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) + (minus ? 1 : 0);
			const std::uint64_t q = high >= divisor ? most : divide(high,low,divisor);

			if (q >= most)
				return minus ? std::numeric_limits<std::int64_t>::min() : std::numeric_limits<std::int64_t>::max();
			return minus ? -static_cast<std::int64_t>(q) : static_cast<std::int64_t>(q);
		}

		static std::uint64_t magnitude(std::int64_t i) { return i < 0 ? 0 - static_cast<std::uint64_t>(i) : static_cast<std::uint64_t>(i); }

	private:

		static void multiply(std::uint64_t a,std::uint64_t b,std::uint64_t& high,std::uint64_t& low)
		{
			const std::uint64_t half = 0xffffffffu;
			const std::uint64_t ll = (a & half) * (b & half);
			const std::uint64_t lh = (a & half) * (b >> 32);
			const std::uint64_t hl = (a >> 32) * (b & half);
			const std::uint64_t hh = (a >> 32) * (b >> 32);
			const std::uint64_t middle = (ll >> 32) + (lh & half) + (hl & half);
			low = (middle << 32) | (ll & half);
			high = hh + (lh >> 32) + (hl >> 32) + (middle >> 32);
		}

		// high < divisor: the result fits. Long division with 32-bit digits (Knuth, volume 2, 4.3.1, algorithm D)
		static std::uint64_t divide(std::uint64_t high,std::uint64_t low,std::uint64_t divisor)
		{
			if (high == 0)
				return low / divisor;

			int shift = 0;
			while (!(divisor >> 63))
			{
				divisor <<= 1;
				++shift;
			}
			if (shift)
			{
				high = (high << shift) | (low >> (64 - shift));
				low <<= shift;
			}

			std::uint64_t rest = high;
			const std::uint64_t q1 = digit(rest,low >> 32,divisor);
			const std::uint64_t q0 = digit(rest,low & 0xffffffffu,divisor);
			return (q1 << 32) | q0;
		}

		static std::uint64_t digit(std::uint64_t& rest,std::uint64_t next,std::uint64_t divisor)
		{
			const std::uint64_t d1 = divisor >> 32;
			const std::uint64_t d0 = divisor & 0xffffffffu;
			std::uint64_t q = rest / d1;
			std::uint64_t r = rest % d1;
			while (q >> 32 || q * d0 > ((r << 32) | next))
			{
				--q;
				r += d1;
				if (r >> 32)
					break;
			}
			rest = ((rest << 32) | next) - q * divisor;	// the overflow cancels out
			return q;
		}
	};
}
