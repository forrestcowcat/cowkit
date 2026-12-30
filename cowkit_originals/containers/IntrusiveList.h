// CowKit 1.00.05 (requested by Forrest Cowcat: "能翻qt的 这回全翻qt 不建议翻的 拿纯c++ 实现"): a list whose links are inside its
// elements: nothing is allocated, an element can be in several lists at once, and an element knows its place. For lists
// that are changed while sound plays, and for one object kept in more than one order. Plain C++17, no Qt. First used in
// Forrest's Qt port of Ardour in place of boost::intrusive::list; written natively.
//
//	struct Note : public ListHook<> { ... };
//	IntrusiveList<Note> notes;
//
// in two lists:
//	struct ByTime; struct ByPitch;
//	struct Note : public ListHook<ByTime>, public ListHook<ByPitch> { ... };
//	IntrusiveList<Note, ListHook<ByTime>> byTime;
//
// The list does not own its elements: who made them deletes them, after taking them out.

#pragma once

#include <cassert>
#include <cstddef>
#include <iterator>
#include <type_traits>

namespace cowkit::originals
{
	namespace detail
	{
		struct ListLinks
		{
			ListLinks* before = nullptr;
			ListLinks* after = nullptr;
		};
	}

	template <class Tag = void>
	class ListHook : public detail::ListLinks
	{
	public:

		ListHook() = default;

		// a copy is an element of its own, in no list; what is assigned to stays where it is
		ListHook(const ListHook&) : detail::ListLinks() {}
		ListHook& operator=(const ListHook&) { return *this; }

		~ListHook() { assert(!isInList()); }	// taken out before it is deleted

		bool isInList() const { return after != nullptr; }
	};

	template <class T,class Hook = ListHook<>>
	class IntrusiveList
	{
		using Links = detail::ListLinks;

		template <bool isConst>
		class Iterator
		{
		public:

			using iterator_category = std::bidirectional_iterator_tag;
			using value_type = T;
			using difference_type = std::ptrdiff_t;
			using pointer = std::conditional_t<isConst,const T*,T*>;
			using reference = std::conditional_t<isConst,const T&,T&>;

			Iterator() = default;
			explicit Iterator(Links* l) : links(l) {}

			template <bool other,class = std::enable_if_t<isConst && !other>>
			Iterator(const Iterator<other>& i) : links(i.place()) {}

			reference operator*() const { return static_cast<reference>(static_cast<Hook&>(*links)); }
			pointer operator->() const { return &**this; }

			Iterator& operator++() { links = links->after; return *this; }
			Iterator operator++(int) { Iterator i(*this); links = links->after; return i; }
			Iterator& operator--() { links = links->before; return *this; }
			Iterator operator--(int) { Iterator i(*this); links = links->before; return i; }

			Links* place() const { return links; }

			friend bool operator==(const Iterator& a,const Iterator& b) { return a.links == b.links; }
			friend bool operator!=(const Iterator& a,const Iterator& b) { return a.links != b.links; }

		private:

			Links* links = nullptr;
		};

	public:

		using value_type = T;
		using reference = T&;
		using const_reference = const T&;
		using size_type = std::size_t;
		using difference_type = std::ptrdiff_t;
		using iterator = Iterator<false>;
		using const_iterator = Iterator<true>;

		IntrusiveList() { ends.before = ends.after = &ends; }
		~IntrusiveList() { clear(); }

		IntrusiveList(const IntrusiveList&) = delete;
		IntrusiveList& operator=(const IntrusiveList&) = delete;

		iterator begin() { return iterator(ends.after); }
		iterator end() { return iterator(&ends); }
		const_iterator begin() const { return const_iterator(ends.after); }
		const_iterator end() const { return const_iterator(const_cast<Links*>(&ends)); }

		bool empty() const { return count == 0; }
		size_type size() const { return count; }

		T& front() { return *begin(); }
		const T& front() const { return *begin(); }
		T& back() { return *--end(); }
		const T& back() const { return *--end(); }

		void push_back(T& t) { insert(end(),t); }
		void push_front(T& t) { insert(begin(),t); }
		void pop_front() { erase(begin()); }
		void pop_back() { erase(--end()); }

		iterator insert(const_iterator where,T& t)	// before where
		{
			Links* const l = &linksOf(t);
			assert(l->after == nullptr);	// in one list at a time with one hook
			put(where.place(),l);
			++count;
			return iterator(l);
		}

		iterator erase(const_iterator where)	// the one after it
		{
			Links* const l = where.place();
			assert(l != &ends);
			Links* const next = l->after;
			take(l);
			l->before = l->after = nullptr;
			--count;
			return iterator(next);
		}

		void clear()
		{
			for (Links* l = ends.after; l != &ends; )
			{
				Links* const next = l->after;
				l->before = l->after = nullptr;
				l = next;
			}
			ends.before = ends.after = &ends;
			count = 0;
		}

		void splice(const_iterator where,IntrusiveList& from,const_iterator one)	// one of from's moves here, before where
		{
			Links* const l = one.place();
			if (where.place() == l || where.place() == l->after)
				return;
			take(l);
			put(where.place(),l);
			--from.count;
			++count;
		}

		// where an element of the list is
		static iterator s_iterator_to(T& t) { return iterator(&linksOf(t)); }
		static const_iterator s_iterator_to(const T& t) { return const_iterator(&linksOf(const_cast<T&>(t))); }
		iterator iterator_to(T& t) { return s_iterator_to(t); }
		const_iterator iterator_to(const T& t) const { return s_iterator_to(t); }

	private:

		static Links& linksOf(T& t) { return static_cast<Hook&>(t); }

		static void put(Links* where,Links* l)
		{
			l->before = where->before;
			l->after = where;
			where->before->after = l;
			where->before = l;
		}

		static void take(Links* l)
		{
			l->before->after = l->after;
			l->after->before = l->before;
		}

		Links ends;
		size_type count = 0;
	};
}
