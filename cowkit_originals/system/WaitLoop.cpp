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

#include "WaitLoop.h"

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <mutex>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#ifdef _MSC_VER
#pragma comment(lib,"ws2_32.lib")
#endif
#else
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>
#endif

using namespace cowkit::originals;

using Clock = std::chrono::steady_clock;

namespace
{
#ifdef _WIN32
	using Poll = WSAPOLLFD;
	const short pollIn = POLLRDNORM;
	const short pollOut = POLLWRNORM;
#else
	using Poll = struct pollfd;
	const short pollIn = POLLIN;
	const short pollOut = POLLOUT;
#endif

	// what wakes the loop when it sleeps: a byte in a pipe, on Windows (where one cannot wait for a pipe and a socket at
	// once) a datagram to itself
	class Bell
	{
	public:

#ifdef _WIN32
		Bell()
		{
			WSADATA data;
			WSAStartup(MAKEWORD(2,2),&data);
			to = socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
			own.sin_family = AF_INET;
			own.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
			own.sin_port = 0;
			int size = sizeof(own);
			u_long on = 1;
			ok = to != INVALID_SOCKET && bind(to,reinterpret_cast<const sockaddr*>(&own),sizeof(own)) == 0
				&& getsockname(to,reinterpret_cast<sockaddr*>(&own),&size) == 0 && ioctlsocket(to,FIONBIO,&on) == 0;
		}

		~Bell()
		{
			if (to != INVALID_SOCKET)
				closesocket(to);
			WSACleanup();
		}

		void ring()
		{
			const char c = 0;
			sendto(to,&c,1,0,reinterpret_cast<const sockaddr*>(&own),sizeof(own));
		}

		void hush()
		{
			char c[16];
			while (recv(to,c,sizeof(c),0) > 0) {}
		}

		SOCKET waitFor() const { return to; }

	private:

		SOCKET to = INVALID_SOCKET;
		sockaddr_in own{};

	public:

#else
		Bell()
		{
			ok = pipe(ends) == 0;
			if (ok)
			{
				for (int e : ends)
				{
					fcntl(e,F_SETFL,O_NONBLOCK);
					fcntl(e,F_SETFD,FD_CLOEXEC);
				}
			}
		}

		~Bell()
		{
			if (ok)
			{
				close(ends[0]);
				close(ends[1]);
			}
		}

		void ring()
		{
			const char c = 0;
			if (write(ends[1],&c,1) != 1) {}	// full: it rings already
		}

		void hush()
		{
			char c[64];
			while (read(ends[0],c,sizeof(c)) > 0) {}
		}

		int waitFor() const { return ends[0]; }

	private:

		int ends[2] = { -1,-1 };

	public:

#endif
		Bell(const Bell&) = delete;
		Bell& operator=(const Bell&) = delete;

		bool ok = false;	// false: the loop looks round every 10 ms instead
	};
}

struct WaitLoop::Source
{
	enum Kind { Time,Idle,Watch,Before };

	Source(Kind k,std::weak_ptr<Private> l) : kind(k),loop(std::move(l)) {}

	const Kind kind;
	const std::weak_ptr<Private> loop;
	std::atomic<bool> alive{ true };
	bool busy = false;	// being called; only the loop's thread

	std::chrono::milliseconds interval{ 0 };
	Clock::time_point due;

	Descriptor descriptor = -1;
	int events = 0;

	Again again;
	OnEvents onEvents;
	std::function<void()> before;
};

struct WaitLoop::Private
{
	std::mutex lock;
	std::vector<std::shared_ptr<Source>> sources;	// lock
	std::atomic<bool> running{ false };
	std::atomic<bool> stop{ false };
	Bell bell;

	void wake() { bell.ring(); }

	std::vector<std::shared_ptr<Source>> living()
	{
		const std::lock_guard<std::mutex> l(lock);
		sources.erase(std::remove_if(sources.begin(),sources.end(),[](const std::shared_ptr<Source>& s) { return !s->alive; }),sources.end());
		return sources;
	}
};

void WaitLoop::Connection::disconnect()
{
	if (const std::shared_ptr<Source> s = source.lock())
	{
		if (s->alive.exchange(false))
		{
			// out of the list at once: nobody waits for a descriptor that is about to be closed
			if (const std::shared_ptr<Private> l = s->loop.lock())
			{
				{
					const std::lock_guard<std::mutex> g(l->lock);
					l->sources.erase(std::remove(l->sources.begin(),l->sources.end(),s),l->sources.end());
				}
				if (s->kind == Source::Watch)
					l->wake();
			}
		}
	}
	source.reset();
}

bool WaitLoop::Connection::connected() const
{
	const std::shared_ptr<Source> s = source.lock();
	return s && s->alive;
}

WaitLoop::WaitLoop() : p(std::make_shared<Private>()) {}

WaitLoop::~WaitLoop()
{
	std::vector<std::shared_ptr<Source>> s;
	{
		const std::lock_guard<std::mutex> l(p->lock);
		s.swap(p->sources);
	}
	for (const std::shared_ptr<Source>& i : s)
		i->alive = false;
}

WaitLoop::Connection WaitLoop::every(unsigned milliseconds,Again f)
{
	const auto s = std::make_shared<Source>(Source::Time,p);
	s->interval = std::chrono::milliseconds(milliseconds);
	s->due = Clock::now() + s->interval;
	s->again = std::move(f);
	return add(s);
}

WaitLoop::Connection WaitLoop::whenIdle(Again f)
{
	const auto s = std::make_shared<Source>(Source::Idle,p);
	s->again = std::move(f);
	return add(s);
}

WaitLoop::Connection WaitLoop::watch(Descriptor d,int events,OnEvents f)
{
	const auto s = std::make_shared<Source>(Source::Watch,p);
	s->descriptor = d;
	s->events = events;
	s->onEvents = std::move(f);
	return add(s);
}

WaitLoop::Connection WaitLoop::beforeWaiting(std::function<void()> f)
{
	const auto s = std::make_shared<Source>(Source::Before,p);
	s->before = std::move(f);
	return add(s);
}

WaitLoop::Connection WaitLoop::add(const std::shared_ptr<Source>& s)
{
	{
		const std::lock_guard<std::mutex> l(p->lock);
		p->sources.push_back(s);
	}
	p->wake();
	return Connection(s);
}

void WaitLoop::run()
{
	const std::shared_ptr<Private> keep(p);
	keep->stop = false;
	keep->running = true;
	while (!keep->stop)
		step(true);
	keep->running = false;
}

void WaitLoop::quit()
{
	p->stop = true;
	p->wake();
}

bool WaitLoop::isRunning() const { return p->running && !p->stop; }

void WaitLoop::step(bool wait)
{
	const std::shared_ptr<Private> l(p);

	for (const std::shared_ptr<Source>& s : l->living())
	{
		if (s->kind == Source::Before && s->alive)
			s->before();
	}

	const std::vector<std::shared_ptr<Source>> sources = l->living();
	std::vector<Poll> polls(1);
	std::vector<std::shared_ptr<Source>> watched;
	bool idle = false;
	int timeout = wait && !l->stop ? -1 : 0;

	const Clock::time_point before = Clock::now();
	for (const std::shared_ptr<Source>& s : sources)
	{
		if (s->busy)	// a loop inside one of its own functions does not call that one again
			continue;
		if (s->kind == Source::Idle)
			idle = true;
		else if (s->kind == Source::Time && timeout != 0)
		{
			const auto left = std::chrono::ceil<std::chrono::milliseconds>(s->due - before).count();
			const int ms = static_cast<int>(std::clamp<long long>(left,0,60000));
			timeout = timeout < 0 ? ms : std::min(timeout,ms);
		}
		else if (s->kind == Source::Watch)
		{
			Poll f{};
			f.fd = static_cast<decltype(f.fd)>(s->descriptor);
			f.events = static_cast<short>((s->events & Readable ? pollIn : 0) | (s->events & Writable ? pollOut : 0));
			polls.push_back(f);
			watched.push_back(s);
		}
	}
	if (idle)
		timeout = 0;
	if (!l->bell.ok && timeout != 0)
		timeout = timeout < 0 ? 10 : std::min(timeout,10);

	polls[0].fd = l->bell.waitFor();
	polls[0].events = pollIn;
	Poll* const first = l->bell.ok ? polls.data() : polls.data() + 1;
	const std::size_t count = polls.size() - (l->bell.ok ? 0 : 1);

#ifdef _WIN32
	int found = 0;
	if (count > 0)
		found = WSAPoll(first,static_cast<ULONG>(count),timeout);
	else if (timeout > 0)
		Sleep(static_cast<DWORD>(timeout));
	if (found == SOCKET_ERROR)
		Sleep(1);
#else
	const int found = poll(first,static_cast<nfds_t>(count),timeout);
#endif

	if (found > 0 && polls[0].revents)
		l->bell.hush();

	bool any = false;

	// a function: may disconnect itself, others, or end the loop
	const auto done = [](Source& s,bool again)
	{
		s.busy = false;
		if (!again)
			s.alive = false;
	};

	for (std::size_t i = 0; found > 0 && i < watched.size() && !l->stop; ++i)
	{
		const short r = polls[i + 1].revents;
		if (!r)
			continue;
		Source& s = *watched[i];
		const int events = (r & (pollIn | POLLPRI) ? Readable : 0) | (r & pollOut ? Writable : 0) | (r & (POLLERR | POLLNVAL) ? Failed : 0)
			| (r & POLLHUP ? HungUp : 0);
		if (s.alive && !s.busy)
		{
			any = true;
			s.busy = true;
			done(s,s.onEvents(events));
		}
	}

	const Clock::time_point now = Clock::now();
	for (const std::shared_ptr<Source>& s : sources)
	{
		if (l->stop)
			return;
		if (s->kind == Source::Time && s->alive && !s->busy && s->due <= now)
		{
			any = true;
			s->due = now + s->interval;
			s->busy = true;
			done(*s,s->again());
		}
	}

	if (any)
		return;

	for (const std::shared_ptr<Source>& s : sources)
	{
		if (l->stop)
			return;
		if (s->kind == Source::Idle && s->alive && !s->busy)
		{
			s->busy = true;
			done(*s,s->again());
		}
	}
}
