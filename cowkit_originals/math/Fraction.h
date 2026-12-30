// CowKit 1.00.05 (requested by Forrest Cowcat: "能翻qt的 这回全翻qt 不建议翻的 拿纯c++ 实现"): a number kept as a fraction, always in lowest
// terms, the sign on top. Plain C++17, no Qt. First used in Forrest's Qt port of Ardour in place of boost::rational;
// written natively. The products of the terms must fit into the type, as for any whole numbers.

#pragma once

#include <numeric>
#include <stdexcept>

namespace cowkit::originals
{
	template <class Int = int>
	class Fraction
	{
	public:

		Fraction(Int whole = 0) : top(whole),bottom(1) {}
		Fraction(Int n,Int d) : top(n),bottom(d) { reduce(); }	// d 0: std::domain_error

		Int numerator() const { return top; }
		Int denominator() const { return bottom; }

		Fraction& operator+=(const Fraction& f) { return *this = *this + f; }
		Fraction& operator-=(const Fraction& f) { return *this = *this - f; }
		Fraction& operator*=(const Fraction& f) { return *this = *this * f; }
		Fraction& operator/=(const Fraction& f) { return *this = *this / f; }

		friend Fraction operator-(const Fraction& a) { Fraction f; f.top = -a.top; f.bottom = a.bottom; return f; }

		friend Fraction operator+(const Fraction& a,const Fraction& b)
		{
			const Int g = std::gcd(a.bottom,b.bottom);
			return Fraction(a.top * (b.bottom / g) + b.top * (a.bottom / g),a.bottom / g * b.bottom);
		}

		friend Fraction operator-(const Fraction& a,const Fraction& b) { return a + -b; }

		friend Fraction operator*(const Fraction& a,const Fraction& b)
		{
			const Int g = std::gcd(a.top,b.bottom);
			const Int h = std::gcd(b.top,a.bottom);
			return Fraction((a.top / nonZero(g)) * (b.top / nonZero(h)),(a.bottom / nonZero(h)) * (b.bottom / nonZero(g)));
		}

		friend Fraction operator/(const Fraction& a,const Fraction& b)
		{
			if (b.top == 0)
				throw std::domain_error("a fraction divided by zero");
			return a * Fraction(b.bottom,b.top);
		}

		friend bool operator==(const Fraction& a,const Fraction& b) { return a.top == b.top && a.bottom == b.bottom; }
		friend bool operator!=(const Fraction& a,const Fraction& b) { return !(a == b); }
		friend bool operator<(const Fraction& a,const Fraction& b)
		{
			const Int g = std::gcd(a.bottom,b.bottom);
			return a.top * (b.bottom / g) < b.top * (a.bottom / g);
		}
		friend bool operator>(const Fraction& a,const Fraction& b) { return b < a; }
		friend bool operator<=(const Fraction& a,const Fraction& b) { return !(b < a); }
		friend bool operator>=(const Fraction& a,const Fraction& b) { return !(a < b); }

	private:

		static Int nonZero(Int i) { return i == 0 ? 1 : i; }

		void reduce()
		{
			if (bottom == 0)
				throw std::domain_error("a fraction with nothing below the line");
			const Int g = std::gcd(top,bottom);
			top /= g;
			bottom /= g;
			if (bottom < 0)
			{
				top = -top;
				bottom = -bottom;
			}
		}

		Int top;
		Int bottom;
	};
}
