// CowKit 1.00.06 (requested by Forrest Cowcat: "能翻qt的 这回全翻qt 不建议翻的 拿纯c++ 实现"): the loop of a thread that
// waits for something to happen - a socket or pipe has data, some time has passed, another thread wants something - and
// calls the function for it. Sleeps in between. Plain C++17, no Qt. First used in Forrest's Qt port of Ardour in place of
// GLib's main loop; written natively.
//
//	WaitLoop loop;
//	WaitLoop::Connection c = loop.every(100,[] { ...; return true; });	// false: that was the last time
//	loop.watch(fd,WaitLoop::Readable,[](int events) { ...; return true; });
//	loop.run();		// until quit()
//
// Everything may be called from any thread; the functions are called in the one that runs the loop. After disconnect() a
// function is not called any more, but if another thread disconnects it, it may just then be running.

#pragma once

#include <cstdint>
#include <functional>
#include <memory>

namespace cowkit::originals
{
	class WaitLoop
	{
	public:

		enum Event	// what happened to a socket or file, one or more
		{
			Readable = 1,
			Writable = 4,
			Failed = 8,
			HungUp = 16
		};

		using Descriptor = std::intptr_t;	// Windows: a SOCKET; else a file descriptor
		using Again = std::function<bool()>;	// true: call me again
		using OnEvents = std::function<bool(int)>;

	private:

		struct Source;
		struct Private;

	public:

		class Connection	// lets go of nothing by itself; may outlive the loop
		{
		public:

			Connection() = default;

			void disconnect();
			bool connected() const;

		private:

			friend class WaitLoop;
			explicit Connection(std::weak_ptr<Source> s) : source(std::move(s)) {}

			std::weak_ptr<Source> source;
		};

		WaitLoop();
		~WaitLoop();
		WaitLoop(const WaitLoop&) = delete;
		WaitLoop& operator=(const WaitLoop&) = delete;

		Connection every(unsigned milliseconds,Again f);	// first after that time, then again that long after each call
		Connection whenIdle(Again f);	// as soon as nothing else is due
		Connection watch(Descriptor d,int events,OnEvents f);	// Failed and HungUp are always reported
		Connection beforeWaiting(std::function<void()> f);	// each time round, before it goes to sleep

		void run();
		void quit();	// run() returns after the function it is in; nothing if it is not running
		bool isRunning() const;

		void step(bool wait);	// once round, without run(); wait: sleep until something is due

	private:

		Connection add(const std::shared_ptr<Source>& s);

		std::shared_ptr<Private> p;
	};
}
