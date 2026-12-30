// CowKit 1.00.05 (requested by Forrest Cowcat: "能翻qt的 这回全翻qt 不建议翻的 拿纯c++ 实现"): JSON read into a tree in which every value is
// text, as it stood in the file: "5" and 5 are the same, and whoever asks says what they want it as. Members keep their
// order; the items of an array are members without a name. Plain C++17, no Qt. First used in Forrest's Qt port of Ardour in
// place of boost::property_tree; written natively.
//
//	JsonTree t = JsonTree::read(text);
//	int rate = t.get<int>("streams..sample_rate");		// the first stream's: an item has no name
//	bool on = t.get<bool>("params.enabled",false);

#pragma once

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace cowkit::originals
{
	class JsonTree
	{
	public:

		using Member = std::pair<std::string,JsonTree>;
		using iterator = std::vector<Member>::iterator;
		using const_iterator = std::vector<Member>::const_iterator;

		// what is wrong with the text, or with what was asked for
		class Error : public std::runtime_error { public: using std::runtime_error::runtime_error; };

		static JsonTree read(const std::string& text);	// Error: not JSON, or nested more than 1000 deep

		const std::string& data() const { return value; }	// {} and []: empty

		// the members
		bool empty() const { return members.empty(); }
		std::size_t size() const { return members.size(); }
		std::size_t count(const std::string& name) const;
		iterator begin() { return members.begin(); }
		iterator end() { return members.end(); }
		const_iterator begin() const { return members.begin(); }
		const_iterator end() const { return members.end(); }

		// "params.name": name in params; the first of that name. nullptr: there is none
		const JsonTree* find(const std::string& path) const;

		// T: std::string, bool, int, long, long long, double. Empty: not there, or not a T
		template <class T> std::optional<T> as() const;
		template <class T> std::optional<T> getOptional(const std::string& path) const
		{
			const JsonTree* const t = find(path);
			return t ? t->template as<T>() : std::nullopt;
		}

		template <class T> T get(const std::string& path) const	// Error: not there, or not a T
		{
			if (std::optional<T> t = getOptional<T>(path))
				return *std::move(t);
			throw Error("no such value: " + path);
		}

		template <class T> T get(const std::string& path,const T& otherwise) const
		{
			std::optional<T> t = getOptional<T>(path);
			return t ? *std::move(t) : otherwise;
		}

	private:

		friend class JsonReader;

		std::string value;
		std::vector<Member> members;
	};

	template <> std::optional<std::string> JsonTree::as<std::string>() const;
	template <> std::optional<bool> JsonTree::as<bool>() const;	// 0, 1, false, true
	template <> std::optional<int> JsonTree::as<int>() const;
	template <> std::optional<long> JsonTree::as<long>() const;
	template <> std::optional<long long> JsonTree::as<long long>() const;
	template <> std::optional<double> JsonTree::as<double>() const;
}
