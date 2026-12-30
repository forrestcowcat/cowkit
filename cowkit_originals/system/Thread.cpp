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

#include "Thread.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <set>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <process.h>
#else
#include <climits>
#include <dlfcn.h>
#include <pthread.h>
#include <sched.h>
#endif

using namespace cowkit::originals;

namespace
{
	std::string& threadName()
	{
		static thread_local std::string n;
		return n;
	}

#if defined(_WIN32)
	int windowsPriority(int p)	// only these exist outside REALTIME_PRIORITY_CLASS
	{
		if (p <= -15) return THREAD_PRIORITY_IDLE;
		if (p < -2) return THREAD_PRIORITY_LOWEST;
		if (p >= 15) return THREAD_PRIORITY_TIME_CRITICAL;
		return p > 2 ? THREAD_PRIORITY_HIGHEST : p;
	}
#elif defined(__GLIBC__)
	// Linux puts the thread_local variables of all libraries on the stack too: a small stack may be full before the thread has
	// begun. How much that is only glibc knows (this function is what Java and others ask)
	std::size_t stackForThreadLocals()
	{
		static const std::size_t extra = []() -> std::size_t
		{
			using MinStack = std::size_t (*)(const pthread_attr_t*);
			const MinStack f = reinterpret_cast<MinStack>(dlsym(RTLD_DEFAULT,"__pthread_get_minstack"));
			if (!f)
				return 0;
			pthread_attr_t a;
			pthread_attr_init(&a);
			const std::size_t all = f(&a), usual = std::size_t(PTHREAD_STACK_MIN);
			pthread_attr_destroy(&a);
			return all > usual ? all - usual : 0;
		}();
		return extra;
	}
#else
	std::size_t stackForThreadLocals() { return 0; }
#endif
}

struct Thread::State
{
	std::function<void()> f;
	std::string name;
	Id id;
	std::atomic<bool> known{false};	// id has been set
	std::atomic<bool> stop{false};
	bool watched = false;

#if defined(_WIN32)
	HANDLE handle = nullptr;
#else
	pthread_t handle{};
#endif

	void forget()
	{
		Watched& w = watchedOnes();
		const std::lock_guard<std::mutex> l(w.m);
		w.all.erase(this);
		w.less.notify_all();
	}

	static State*& current()
	{
		static thread_local State* s = nullptr;
		return s;
	}

	// those that endOthers() waits for. Never deleted: a thread may outlive the program's global objects
	struct Watched
	{
		std::mutex m;
		std::condition_variable less;
		std::set<State*> all;
	};
	static Watched& watchedOnes()
	{
		static Watched* const w = new Watched;
		return *w;
	}

	void run()
	{
		current() = this;
		id = std::this_thread::get_id();
		known.store(true,std::memory_order_release);
		if (!name.empty())
			setName(name);
		f();
		f = nullptr;	// what it holds goes in the thread that used it
		current() = nullptr;
		if (watched)
			forget();
	}

#if defined(_WIN32)
	static unsigned __stdcall main(void* arg)
#else
	static void* main(void* arg)
#endif
	{
		{
			const std::unique_ptr<std::shared_ptr<State>> own(static_cast<std::shared_ptr<State>*>(arg));
			(*own)->run();
		}
		return 0;
	}
};

Thread::~Thread() { detach(); }
Thread::Thread(Thread&& o) noexcept : state(std::move(o.state)) {}
Thread& Thread::operator=(Thread&& o) noexcept
{
	if (this != &o)
	{
		detach();
		state = std::move(o.state);
	}
	return *this;
}

bool Thread::start(std::function<void()> f,const Options& options)
{
	detach();

	const std::shared_ptr<State> s = std::make_shared<State>();
	s->f = std::move(f);
	s->name = options.name;
	s->watched = options.watched;
	if (s->watched)		// from now on, not only when it runs
	{
		const std::lock_guard<std::mutex> l(State::watchedOnes().m);
		State::watchedOnes().all.insert(s.get());
	}
	std::unique_ptr<std::shared_ptr<State>> arg(new std::shared_ptr<State>(s));

	// the thread itself may ask this object who it is as soon as it runs
	state = s;

#if defined(_WIN32)
	// asleep at first: its priority is right from its first instruction on
	const uintptr_t h = _beginthreadex(nullptr,unsigned(options.stackSize),&State::main,arg.get(),CREATE_SUSPENDED,nullptr);
	if (!h)
	{
		if (s->watched)
			s->forget();
		state.reset();
		return false;
	}
	s->handle = reinterpret_cast<HANDLE>(h);
	if (options.realtimePriority)
		SetThreadPriority(s->handle,windowsPriority(*options.realtimePriority));
	arg.release();
	ResumeThread(s->handle);
#else
	pthread_attr_t a;
	pthread_attr_init(&a);
	if (options.stackSize)
		pthread_attr_setstacksize(&a,options.stackSize + stackForThreadLocals());
	if (options.realtimePriority)
	{
		sched_param q{};
		q.sched_priority = *options.realtimePriority;
		pthread_attr_setschedpolicy(&a,options.roundRobin ? SCHED_RR : SCHED_FIFO);
		pthread_attr_setschedparam(&a,&q);
		pthread_attr_setscope(&a,PTHREAD_SCOPE_SYSTEM);
		pthread_attr_setinheritsched(&a,PTHREAD_EXPLICIT_SCHED);
	}
	const int e = pthread_create(&s->handle,&a,&State::main,arg.get());
	pthread_attr_destroy(&a);
	if (e)
	{
		if (s->watched)
			s->forget();
		state.reset();
		return false;
	}
	arg.release();
#endif
	return true;
}

bool Thread::join()
{
	if (!state || isCaller())
		return false;
#if defined(_WIN32)
	const bool ok = WaitForSingleObject(state->handle,INFINITE) == WAIT_OBJECT_0;
	CloseHandle(state->handle);
#else
	const bool ok = pthread_join(state->handle,nullptr) == 0;
#endif
	state.reset();
	return ok;
}

bool Thread::detach()
{
	if (!state)
		return false;
#if defined(_WIN32)
	CloseHandle(state->handle);
#else
	pthread_detach(state->handle);
#endif
	state.reset();
	return true;
}

Thread::Id Thread::id() const
{
	if (!state)
		return Id();
	while (!state->known.load(std::memory_order_acquire))	// it has not begun yet
		std::this_thread::yield();
	return state->id;
}

std::uintptr_t Thread::nativeHandle() const { return state ? std::uintptr_t(state->handle) : 0; }

void Thread::requestStop()
{
	if (state)
		state->stop = true;
}

bool Thread::stopRequested()
{
	const State* const s = State::current();
	return s && s->stop;
}

bool Thread::endOthers(unsigned milliseconds)
{
	State* const me = State::current();
	State::Watched& w = State::watchedOnes();
	std::unique_lock<std::mutex> l(w.m);
	for (State* s : w.all)
		if (s != me)
			s->stop = true;
	return w.less.wait_for(l,std::chrono::milliseconds(milliseconds),[&] { return w.all.size() == w.all.count(me); });
}

std::vector<std::string> Thread::watchedNames()
{
	State::Watched& w = State::watchedOnes();
	const std::lock_guard<std::mutex> l(w.m);
	std::vector<std::string> names;
	for (const State* s : w.all)
		names.push_back(s->name);
	return names;
}

bool Thread::isCaller() const
{
	return state && state->known.load(std::memory_order_acquire) && state->id == std::this_thread::get_id();
}

#if defined(_WIN32)

int Thread::lowestRealtimePriority() { return THREAD_PRIORITY_IDLE; }
int Thread::highestRealtimePriority() { return THREAD_PRIORITY_TIME_CRITICAL; }
bool Thread::setRealtimePriority(int p) { return SetThreadPriority(GetCurrentThread(),windowsPriority(p)) != 0; }

void Thread::setName(const std::string& n)
{
	threadName() = n;

	// Windows 10 1607 and later; older ones have no names
	using SetDescription = HRESULT (WINAPI*)(HANDLE,PCWSTR);
	static const SetDescription f = []
	{
		const HMODULE k = GetModuleHandleW(L"kernel32.dll");
		return k ? reinterpret_cast<SetDescription>(reinterpret_cast<void*>(GetProcAddress(k,"SetThreadDescription"))) : nullptr;
	}();
	if (!f)
		return;
	const int size = MultiByteToWideChar(CP_UTF8,0,n.c_str(),-1,nullptr,0);
	if (size <= 0)
		return;
	std::wstring w(std::size_t(size),L'\0');
	MultiByteToWideChar(CP_UTF8,0,n.c_str(),-1,&w[0],size);
	f(GetCurrentThread(),w.c_str());
}

#else

int Thread::lowestRealtimePriority() { return sched_get_priority_min(SCHED_FIFO); }
int Thread::highestRealtimePriority() { return sched_get_priority_max(SCHED_FIFO); }
bool Thread::setRealtimePriority(int p)
{
	sched_param q{};
	q.sched_priority = p;
	return pthread_setschedparam(pthread_self(),SCHED_FIFO,&q) == 0;
}

void Thread::setName(const std::string& n)
{
	threadName() = n;
#if defined(__APPLE__)
	pthread_setname_np(n.c_str());
#elif defined(__linux__)
	pthread_setname_np(pthread_self(),n.substr(0,15).c_str());
#endif
}

#endif

const std::string& Thread::name() { return threadName(); }
