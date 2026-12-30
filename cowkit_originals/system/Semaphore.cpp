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

#include "Semaphore.h"

#include <system_error>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#elif defined(__APPLE__)
#include <condition_variable>	// macOS has no semaphores without a name
#include <mutex>
#else
#include <cerrno>
#include <semaphore.h>
#endif

using namespace cowkit::originals;

#if defined(_WIN32)

struct Semaphore::Private { HANDLE h; };

Semaphore::Semaphore(unsigned count) : p(new Private{CreateSemaphoreW(nullptr,LONG(count),0x7FFFFFFF,nullptr)})
{
	if (!p->h)
		throw std::system_error(int(GetLastError()),std::system_category(),"Semaphore");
}
Semaphore::~Semaphore() { CloseHandle(p->h); }
bool Semaphore::post() { return ReleaseSemaphore(p->h,1,nullptr) != 0; }
bool Semaphore::wait() { return WaitForSingleObject(p->h,INFINITE) == WAIT_OBJECT_0; }
bool Semaphore::tryWait() { return WaitForSingleObject(p->h,0) == WAIT_OBJECT_0; }

#elif defined(__APPLE__)

struct Semaphore::Private
{
	std::mutex m;
	std::condition_variable c;
	unsigned n;
	explicit Private(unsigned count) : n(count) {}
};

Semaphore::Semaphore(unsigned count) : p(new Private(count)) {}
Semaphore::~Semaphore() = default;
bool Semaphore::post()
{
	const std::lock_guard<std::mutex> l(p->m);
	++p->n;
	p->c.notify_one();
	return true;
}
bool Semaphore::wait()
{
	std::unique_lock<std::mutex> l(p->m);
	p->c.wait(l,[this] { return p->n > 0; });
	--p->n;
	return true;
}
bool Semaphore::tryWait()
{
	std::unique_lock<std::mutex> l(p->m,std::try_to_lock);
	if (!l || !p->n)
		return false;
	--p->n;
	return true;
}

#else

struct Semaphore::Private { sem_t s; };

Semaphore::Semaphore(unsigned count) : p(new Private)
{
	if (sem_init(&p->s,0,count))
		throw std::system_error(errno,std::generic_category(),"Semaphore");
}
Semaphore::~Semaphore() { sem_destroy(&p->s); }
bool Semaphore::post() { return sem_post(&p->s) == 0; }
bool Semaphore::wait()
{
	while (sem_wait(&p->s))
		if (errno != EINTR)	// a signal: go on waiting
			return false;
	return true;
}
bool Semaphore::tryWait() { return sem_trywait(&p->s) == 0; }

#endif
