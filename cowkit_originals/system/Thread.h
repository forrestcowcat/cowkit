// CowKit 1.00.07 (requested by Forrest Cowcat: "能翻qt的 这回全翻qt 不建议翻的 拿纯c++ 实现"): std::thread, with what it cannot do and a program
// that makes sound needs: the size of the stack, a real-time priority from the start, a name that debuggers show. Plain
// C++17 and the system's own calls, no Qt, no pthreads on Windows. First used in Forrest's Qt port of Ardour in place of
// pthreads; written natively.
//
//	Thread t;
//	Thread::Options o;
//	o.name = "Audio"; o.stackSize = 512 * 1024; o.realtimePriority = Thread::highestRealtimePriority() - 20;
//	if (!t.start([] { ... },o)) ...		// the system did not allow it (Linux: no right to real-time priority)
//	t.join();
//
// Unlike std::thread, one that is still running when its Thread goes away, or is started anew, goes on by itself.

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace cowkit::originals
{
	class Thread
	{
	public:

		using Id = std::thread::id;	// Id(): no thread. The calling one: std::this_thread::get_id()

		struct Options
		{
			std::string name;			// Linux shows the first 15 bytes
			std::size_t stackSize = 0;		// bytes for the thread's own work; 0: the system's usual size
			std::optional<int> realtimePriority;	// on the system's own scale, see below; none: an ordinary thread
			bool watched = false;			// endOthers() waits for it, see below
			bool roundRobin = false;		// Linux and macOS: threads of the same real-time priority take turns (SCHED_RR)
		};

		Thread() = default;
		~Thread();
		Thread(Thread&&) noexcept;
		Thread& operator=(Thread&&) noexcept;

		// false: there is no such thread, and f is not called
		bool start(std::function<void()> f,const Options& options);
		bool start(std::function<void()> f) { return start(std::move(f),Options()); }

		bool joinable() const { return bool(state); }	// started, and neither join() nor detach() yet
		bool join();		// waits until it has ended. false: nothing to wait for
		bool detach();		// it goes on by itself

		Id   id() const;	// Id() if not joinable()
		bool isCaller() const;	// is this thread the one that asks? Never waits

		// for what only the system knows how to do: a HANDLE (Windows) or pthread_t; 0 if not joinable()
		std::uintptr_t nativeHandle() const;

		// real-time priorities: Linux and macOS 1 to 99 or so (SCHED_FIFO), Windows -15 (idle) to 15 (time critical), where 0 is
		// an ordinary one, 1 above normal, 2 highest, and what lies between is rounded to one of these
		static int  lowestRealtimePriority();
		static int  highestRealtimePriority();

		// Ending. A C++ thread cannot be stopped from outside (pthread_cancel(), TerminateThread(): what it had locked stays locked,
		// what it had half done stays half done). It is asked, and looks from time to time whether it has been
		void requestStop();
		static bool stopRequested();	// has somebody asked the calling thread?

		// before the program ends: asks all threads that were started as watched, except the calling one, to stop, and waits for
		// them. false: after that time some still run. What they use must then not go away: leave with std::_Exit()
		// (for programs. Not in a plug-in: its program is the host's, which would end with all that is open in it. A plug-in
		// joins its own threads, however long they take: the DLL must not go while they run)
		static bool endOthers(unsigned milliseconds);
		static std::vector<std::string> watchedNames();	// of those that run now

		// for the calling thread
		static bool setRealtimePriority(int);
		static void setName(const std::string&);
		static const std::string& name();	// as set by setName() or by start(); else empty

	private:

		struct State;
		std::shared_ptr<State> state;
	};
}
