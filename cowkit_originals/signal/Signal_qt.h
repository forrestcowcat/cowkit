/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own parts. This one was first written for his Qt
 * port of Ardour (Hush Host); no Ardour code is used.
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

// CowKit 1.00.02 (requested by Forrest Cowcat: "名字照旧，只把里面换成 Qt 的信号"): a signal where Qt's own cannot be one.
// Use Qt's signals wherever they do. They need a QObject with Q_OBJECT, and they cannot be static, live in a template,
// or give an answer back to whoever emits. This one is an ordinary object: a member, static or global.
//
//     Signal<void (int)>                            Changed;
//     Signal<bool (QEvent*),SignalAnswer::FirstTrue> Event;
//
//     thing.Changed.connect(this,[this](int n) { update(n); });     // this: a QObject; nothing is called once it is gone
//     Changed(3);                                                   // emit
//
// The slots are called in the order they were connected, in the thread that emits, at once. A slot may connect,
// disconnect, delete its own object or the signal's. For the GUI's thread; not for use from several threads.
// Needs QtCore; written for Hush Host, header only.

#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

#include <QObject>
#include <QPointer>

namespace cowkit::originals
{
	// what a signal with an answer gives back when there are several slots
	enum class SignalAnswer
	{
		Last,		// the last slot's; without slots R()
		FirstTrue,	// true from the first slot that says so, the ones after it are not called; otherwise false
		FirstFalse	// false from the first slot that says so, the ones after it are not called; otherwise true
	};

	namespace signal_detail
	{
		struct SlotBase
		{
			bool connected = true;
			int blocked = 0;
			bool hasContext = false;
			QPointer<QObject> context;

			bool alive() const { return connected && (!hasContext || context); }
		};
	}

	// One connection; may be copied and kept, also when signal or slot are long gone. An empty one may be asked, too.
	class SignalConnection
	{
	public:

		SignalConnection() {}
		explicit SignalConnection(const std::shared_ptr<signal_detail::SlotBase>& s) : slot(s) {}

		void disconnect()
		{
			if (const std::shared_ptr<signal_detail::SlotBase> s = slot.lock())
				s->connected = false;

			slot.reset();
		}

		bool connected() const
		{
			const std::shared_ptr<signal_detail::SlotBase> s = slot.lock();
			return s && s->alive();
		}

		explicit operator bool() const { return connected(); }

		// not called while blocked
		void block(bool on = true)
		{
			if (const std::shared_ptr<signal_detail::SlotBase> s = slot.lock())
				s->blocked = on ? 1 : 0;
		}

		void unblock() { block(false); }

	private:

		std::weak_ptr<signal_detail::SlotBase> slot;
	};

	template<typename Signature,SignalAnswer answer = SignalAnswer::Last>
	class Signal;

	template<typename R,typename... A,SignalAnswer answer>
	class Signal<R (A...),answer>
	{
		static_assert(answer == SignalAnswer::Last || std::is_same_v<R,bool>,"FirstTrue and FirstFalse are for bool");

	public:

		using Function = std::function<R (A...)>;

		Signal() {}
		~Signal()
		{
			if (list)
				list->gone = true;	// it may be emitting just now
		}

		Signal(const Signal&) = delete;
		Signal& operator = (const Signal&) = delete;

		// context: the slot is not called any more when that object is gone (as QObject::connect)
		SignalConnection connect(const QObject* context,Function function)
		{
			if (!function || !context)
				return SignalConnection();

			return add(context,std::move(function));
		}

		// for a slot that is good for as long as the signal is
		SignalConnection connect(Function function)
		{
			if (!function)
				return SignalConnection();

			return add(nullptr,std::move(function));
		}

		R operator () (A... a) const
		{
			if constexpr (std::is_void_v<R>)
			{
				run([&](Slot& s) { s.function(a...); return true; });
			}
			else
			{
				R r = R();

				if constexpr (answer == SignalAnswer::FirstTrue)
				{
					run([&](Slot& s) { r = s.function(a...); return !r; });
				}
				else if constexpr (answer == SignalAnswer::FirstFalse)
				{
					r = true;
					run([&](Slot& s) { r = s.function(a...); return r; });
				}
				else
				{
					run([&](Slot& s) { r = s.function(a...); return true; });
				}

				return r;
			}
		}

		std::size_t size() const
		{
			std::size_t n = 0;

			if (list)
				for (const std::shared_ptr<Slot>& s : list->entries)
					n += s->alive() ? 1 : 0;

			return n;
		}

		bool empty() const { return size() == 0; }

		// no slot at all is called while blocked
		void block(bool on = true) { blocked = on; }
		void unblock() { blocked = false; }

	private:

		struct Slot : signal_detail::SlotBase
		{
			Function function;
		};

		struct List
		{
			std::vector<std::shared_ptr<Slot>> entries;	// (not "slots": Qt's keyword)
			int running = 0;
			bool gone = false;
		};

		SignalConnection add(const QObject* context,Function&& function)
		{
			if (!list)
				list = std::make_shared<List>();	// most signals never get a slot

			if (!list->running)
				sweep(*list);

			const std::shared_ptr<Slot> s = std::make_shared<Slot>();
			s->hasContext = context != nullptr;
			s->context = const_cast<QObject*>(context);
			s->function = std::move(function);
			list->entries.push_back(s);
			return SignalConnection(s);
		}

		static void sweep(List& l)
		{
			std::vector<std::shared_ptr<Slot>> keep;

			for (const std::shared_ptr<Slot>& s : l.entries)
				if (s->alive())
					keep.push_back(s);

			if (keep.size() != l.entries.size())
				l.entries.swap(keep);	// (the old ones go at the end of this function: a function's captures may do anything)
		}

		template<typename Call>
		void run(Call call) const
		{
			if (blocked || !list)
				return;

			struct Running	// also when a slot throws
			{
				explicit Running(const std::shared_ptr<List>& l) : list(l) { ++list->running; }
				~Running() { if (--list->running == 0) sweep(*list); }
				Running(const Running&) = delete;
				Running& operator = (const Running&) = delete;

				std::shared_ptr<List> list;	// a slot may delete the signal
			};

			const Running r(list);
			const std::size_t n = r.list->entries.size();	// those connected meanwhile: from the next time on

			for (std::size_t i = 0; i < n && !r.list->gone; ++i)
			{
				const std::shared_ptr<Slot> s = r.list->entries[i];

				if (s->alive() && !s->blocked && !call(*s))
					break;
			}
		}

		std::shared_ptr<List> list;
		bool blocked = false;
	};

	// For a class that is no QObject and receives signals: derive from it, and give signalContext() as the context,
	// to QObject::connect as well as to Signal::connect. When the object goes, its connections go. A copy of the object
	// does not take over the connections.
	class SignalReceiver
	{
	public:

		SignalReceiver() {}
		SignalReceiver(const SignalReceiver&) {}
		SignalReceiver& operator = (const SignalReceiver&) { return *this; }

		QObject* signalContext() const
		{
			if (!object)
				object.reset(new QObject);

			return object.get();
		}

		// all connections of this object, now
		void disconnectSignals() { object.reset(); }

		~SignalReceiver() {}	// not virtual: not to be deleted through this class

	private:

		mutable std::unique_ptr<QObject> object;
	};
}
