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

/* CowKit 1.00.00: from Hush Host (9.10.0.188 - 191). See LatencyProbe_qt.h.
 *
 * How it works:
 * - the GUI thread: a 20 ms QTimer writes the time into `beat`. It can only
 *   do that while the event loop runs - so an old `beat` means the GUI thread
 *   is busy in one piece of work (or waits for something).
 * - the watcher thread looks at `beat` every 20 ms. Older than the limit: a
 *   stall begins - one line, and on Windows the GUI thread's stack; while it
 *   goes on, the stack again after 1 s, 2 s, 4 s, 8 s ... (at most 6 per
 *   stall); when `beat` moves again: how long it lasted.
 * - Windows, the stack: the GUI thread is held (SuspendThread), its return
 *   addresses are read while it is held, it is let go, then the names are
 *   looked up. A third thread lets it go after 2 s should the reading block
 *   (the GUI thread may have been stopped inside a lock the reading needs),
 *   so the probe can never freeze the program.
 * - Linux (glibc), the stack: the GUI thread gets a signal and writes its
 *   return addresses down itself (backtrace ()).
 * - elsewhere (macOS): the times only.
 */

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
#include <thread>

#include <QCoreApplication>
#include <QString>
#include <QTimer>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <dbghelp.h>
#ifdef _MSC_VER
#pragma comment (lib, "dbghelp.lib")
#endif
#elif defined(__GLIBC__)
#include <csignal>
#include <cxxabi.h>
#include <execinfo.h>
#include <pthread.h>
#endif

#include "LatencyProbe_qt.h"

namespace cowkit::originals {

namespace {

typedef std::chrono::steady_clock Clock;

int64_t
now_ms ()
{
	return std::chrono::duration_cast<std::chrono::milliseconds> (Clock::now ().time_since_epoch ()).count ();
}

/* everything the three threads share. Made once and never deleted: the
 * watcher may still look at it while the process ends */
struct State {
	std::atomic<int64_t> beat;       /* now_ms () of the GUI thread's last timer tick */
	std::atomic<bool>    quit;
	std::atomic<bool>    watcher_gone;
	int64_t              started;
	int                  limit_ms;
	std::mutex           out_lock;
	std::ofstream        file;
	bool                 to_stderr;
	/* the summary: written by the watcher, read by stop () after it is gone */
	int                  stalls;
	int64_t              total_ms;
	int64_t              longest_ms;
#ifdef _WIN32
	HANDLE               gui_thread;
	volatile LONG        held_since;   /* GetTickCount () | 1 while the GUI thread is held, else 0 */
#elif defined(__GLIBC__)
	pthread_t            gui_thread;
	int                  bt_signal;
#endif
	State ()
		: beat (0), quit (false), watcher_gone (false), started (0), limit_ms (200), to_stderr (false)
		, stalls (0), total_ms (0), longest_ms (0)
#ifdef _WIN32
		, gui_thread (NULL), held_since (0)
#endif
	{}
};

State* state = 0;

void
write (std::string const& text)
{
	std::lock_guard<std::mutex> lm (state->out_lock);
	if (state->to_stderr) {
		std::cerr << text << std::flush;
	} else if (state->file.is_open ()) {
		state->file << text << std::flush;
	}
}

std::string
seconds (int64_t ms)
{
	char buf[32];
	snprintf (buf, sizeof (buf), "%.3f", static_cast<double> (ms) / 1000.0);
	return buf;
}

#if defined(_WIN32) && (defined(_M_X64) || defined(__x86_64__))

DWORD WINAPI
guard_thread (LPVOID)
{
	State* s = state;
	while (!s->quit) {
		Sleep (200);
		const LONG since = s->held_since;
		if (since != 0 && GetTickCount () - static_cast<DWORD> (since) > 2000) {
			if (InterlockedCompareExchange (&s->held_since, 0, since) == since) {
				ResumeThread (s->gui_thread);
			}
		}
	}
	return 0;
}

/* BUG 188.3 (port): the symbols were loaded when the first stall was found.
 * That takes seconds on Windows (the program's .pdb), so the first stall was
 * written long after it was over, with the stack of some later moment - and
 * widgets_test LP1, which stops the probe a second after its stall, read a
 * log without it ("lasted 0 ms; none (0)", Forrest Cowcat's Windows run of
 * 188). Now they are loaded before the watching starts, and the .pdb of the
 * program is read once by looking up a function of its own. */
void
prepare_symbols ()
{
	HANDLE process = GetCurrentProcess ();
	SymSetOptions (SymGetOptions () | SYMOPT_LOAD_LINES | SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS);
	SymInitialize (process, NULL, TRUE); /* PBD::stacktrace may have done it: then this one fails, harmless */
	SymRefreshModuleList (process);

	ULONG64 buffer[(sizeof (SYMBOL_INFO) + 256 + sizeof (ULONG64) - 1) / sizeof (ULONG64)];
	memset (buffer, 0, sizeof (buffer));
	SYMBOL_INFO* sym = reinterpret_cast<SYMBOL_INFO*> (buffer);
	sym->SizeOfStruct = sizeof (SYMBOL_INFO);
	sym->MaxNameLen   = 255;
	DWORD64 displacement = 0;
	const DWORD64 here = reinterpret_cast<DWORD64> (reinterpret_cast<void*> (&guard_thread));
	SymFromAddr (process, here, &displacement, sym);
	IMAGEHLP_LINE64 line;
	memset (&line, 0, sizeof (line));
	line.SizeOfStruct = sizeof (line);
	DWORD line_displacement = 0;
	SymGetLineFromAddr64 (process, here, &line_displacement, &line);
}

/* the GUI thread's stack as text */
std::string
gui_stack ()
{
	State* s = state;
	HANDLE process = GetCurrentProcess ();

	DWORD64 pc[48];
	int n = 0;
	CONTEXT ctx;
	memset (&ctx, 0, sizeof (ctx));
	ctx.ContextFlags = CONTEXT_FULL;
	if (SuspendThread (s->gui_thread) == static_cast<DWORD> (-1)) {
		return "  (the GUI thread could not be held)\n";
	}
	const LONG mark = static_cast<LONG> (GetTickCount () | 1);
	InterlockedExchange (&s->held_since, mark);
	if (GetThreadContext (s->gui_thread, &ctx)) {
		STACKFRAME64 f;
		memset (&f, 0, sizeof (f));
		f.AddrPC.Offset    = ctx.Rip;
		f.AddrPC.Mode      = AddrModeFlat;
		f.AddrFrame.Offset = ctx.Rbp;
		f.AddrFrame.Mode   = AddrModeFlat;
		f.AddrStack.Offset = ctx.Rsp;
		f.AddrStack.Mode   = AddrModeFlat;
		while (n < 48 && StackWalk64 (IMAGE_FILE_MACHINE_AMD64, process, s->gui_thread, &f, &ctx, NULL, SymFunctionTableAccess64, SymGetModuleBase64, NULL)
		       && f.AddrPC.Offset != 0) {
			pc[n++] = f.AddrPC.Offset;
		}
	}
	if (InterlockedCompareExchange (&s->held_since, 0, mark) == mark) {
		ResumeThread (s->gui_thread);
	} /* else the guard let it go already */

	std::ostringstream out;
	for (int i = 0; i < n; ++i) {
		ULONG64 buffer[(sizeof (SYMBOL_INFO) + 256 + sizeof (ULONG64) - 1) / sizeof (ULONG64)];
		memset (buffer, 0, sizeof (buffer));
		SYMBOL_INFO* sym = reinterpret_cast<SYMBOL_INFO*> (buffer);
		sym->SizeOfStruct = sizeof (SYMBOL_INFO);
		sym->MaxNameLen   = 255;
		DWORD64 displacement = 0;
		char addr[32];
		snprintf (addr, sizeof (addr), "0x%016llx", static_cast<unsigned long long> (pc[i]));
		out << "  " << i << ": " << (SymFromAddr (process, pc[i], &displacement, sym) ? sym->Name : addr);
		IMAGEHLP_LINE64 line;
		memset (&line, 0, sizeof (line));
		line.SizeOfStruct = sizeof (line);
		DWORD line_displacement = 0;
		if (SymGetLineFromAddr64 (process, pc[i], &line_displacement, &line) && line.FileName) {
			out << "  " << line.FileName << ":" << line.LineNumber;
		}
		out << "\n";
	}
	if (n == 0) {
		out << "  (no stack read)\n";
	}
	return out.str ();
}

#elif defined(__GLIBC__)

void
prepare_symbols ()
{
}

/* Linux (glibc): the GUI thread is sent a signal and writes its own return
 * addresses down in the handler; the names are looked up here. Functions
 * that are not exported show as "program(+0x1234)": addr2line -f -C -e
 * program 0x1234 names them. */
void*            bt_addr[48];
std::atomic<int> bt_count (-1);

void
bt_handler (int)
{
	bt_count = backtrace (bt_addr, 48);
}

std::string
gui_stack ()
{
	State* s = state;
	bt_count = -1;
	if (pthread_kill (s->gui_thread, s->bt_signal) != 0) {
		return std::string ();
	}
	for (int i = 0; i < 100 && bt_count < 0; ++i) {
		std::this_thread::sleep_for (std::chrono::milliseconds (5));
	}
	const int n = bt_count;
	if (n <= 0) {
		return "  (no stack read)\n";
	}
	std::ostringstream out;
	char** names = backtrace_symbols (bt_addr, n);
	for (int i = 2; i < n; ++i) { /* 0, 1: the handler and the signal's frame */
		std::string line = names ? names[i] : "?";
		/* "lib.so(_ZN3Foo3barEv+0x12) [0x...]": the mangled name made readable */
		const size_t open = line.find ('(');
		const size_t plus = line.find ('+', open == std::string::npos ? 0 : open);
		if (open != std::string::npos && plus != std::string::npos && plus > open + 1) {
			int status = 1;
			char* nice = abi::__cxa_demangle (line.substr (open + 1, plus - open - 1).c_str (), 0, 0, &status);
			if (status == 0 && nice) {
				line = line.substr (0, open + 1) + nice + line.substr (plus);
			}
			free (nice);
		}
		out << "  " << (i - 2) << ": " << line << "\n";
	}
	free (names);
	return out.str ();
}

#else

void
prepare_symbols ()
{
}

std::string
gui_stack ()
{
	return std::string (); /* the times only */
}

#endif

void
watcher ()
{
	State* s = state;
	bool    in_stall = false;
	int64_t stall_beat = 0;   /* the beat the GUI thread stopped at */
	int64_t next_stack = 0;   /* stall length at which the next stack is taken */
	int     stacks = 0;

	{
		const int64_t t0 = now_ms ();
		prepare_symbols ();
		s->beat = now_ms (); /* what the GUI thread did meanwhile is not looked at */
		write ("LATENCY PROBE ready (" + std::to_string (now_ms () - t0) + " ms to get ready)\n");
	}

	while (!s->quit) {
		std::this_thread::sleep_for (std::chrono::milliseconds (20));
		const int64_t beat = s->beat;
		const int64_t t = now_ms ();
		const int64_t quiet = t - beat;

		if (!in_stall) {
			if (quiet > s->limit_ms) {
				in_stall = true;
				stall_beat = beat;
				stacks = 1;
				next_stack = 1000;
				/* the line at once, the stack when its names are there (BUG 188.3) */
				write ("STALL  at " + seconds (beat - s->started) + " s: the GUI thread has not answered for " + std::to_string (quiet) + " ms\n");
				write (gui_stack ());
			}
			continue;
		}

		if (beat != stall_beat) {
			/* it answers again */
			const int64_t lasted = beat - stall_beat;
			write ("       ... lasted " + std::to_string (lasted) + " ms\n");
			++s->stalls;
			s->total_ms += lasted;
			if (lasted > s->longest_ms) {
				s->longest_ms = lasted;
			}
			in_stall = false;
			continue;
		}

		if (quiet >= next_stack && stacks < 6) {
			++stacks;
			next_stack *= 2;
			write ("       ... still not answering after " + std::to_string (quiet) + " ms\n");
			write (gui_stack ());
		}
	}
	s->watcher_gone = true;
}

void
stop_at_exit ()
{
	LatencyProbe::stop ();
}

} /* namespace */

void
LatencyProbe::startFromEnvironment (const char* logVariable, const char* limitVariable)
{
	const QString log = qEnvironmentVariable (logVariable);
	if (log.isEmpty ()) {
		return;
	}
	int limit = 200;
	if (qEnvironmentVariableIsSet (limitVariable)) {
		limit = qEnvironmentVariableIntValue (limitVariable);
	}
	start (log.toStdString (), limit);
}

void
LatencyProbe::start (std::string const& logfile, int limit_ms)
{
	if (state || !QCoreApplication::instance ()) {
		return; /* runs already (a stopped probe is not started again), or too early */
	}
	state = new State;
	state->limit_ms = limit_ms < 50 ? 50 : limit_ms;
	state->to_stderr = (logfile == "stderr");
	if (!state->to_stderr) {
		/* 1.00.00: the path is UTF-8, also on Windows (a Chinese folder) */
		state->file.open (std::filesystem::path (QString::fromStdString (logfile).toStdU16String ()), std::ios::out | std::ios::app);
		if (!state->file.is_open ()) {
			std::cerr << "LatencyProbe: cannot write " << logfile << " - writing to stderr" << std::endl;
			state->to_stderr = true;
		}
	}
	state->started = now_ms ();
	state->beat = state->started;

#if defined(_WIN32) && (defined(_M_X64) || defined(__x86_64__))
	if (!DuplicateHandle (GetCurrentProcess (), GetCurrentThread (), GetCurrentProcess (), &state->gui_thread,
	                      THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, 0)) {
		state->gui_thread = NULL;
	}
	if (state->gui_thread) {
		HANDLE g = CreateThread (NULL, 0, guard_thread, NULL, 0, NULL);
		if (g) {
			CloseHandle (g);
		}
	}
#endif

#if !defined(_WIN32) && defined(__GLIBC__)
	state->gui_thread = pthread_self ();
	state->bt_signal = SIGRTMIN + 7;
	{
		void* warm[2];
		backtrace (warm, 2); /* loads what backtrace () needs now, not in the handler */
		struct sigaction sa;
		memset (&sa, 0, sizeof (sa));
		sa.sa_handler = bt_handler;
		sa.sa_flags = SA_RESTART;
		sigemptyset (&sa.sa_mask);
		sigaction (state->bt_signal, &sa, 0);
	}
#endif

	write ("LATENCY PROBE on: a stall is the GUI thread not answering for more than " + std::to_string (state->limit_ms) + " ms\n");

	QTimer* timer = new QTimer (QCoreApplication::instance ());
	timer->setTimerType (Qt::PreciseTimer);
	timer->setInterval (20);
	QObject::connect (timer, &QTimer::timeout, [] () { state->beat = now_ms (); });
	timer->start ();

	QObject::connect (QCoreApplication::instance (), &QCoreApplication::aboutToQuit, [] () { LatencyProbe::stop (); });
	atexit (stop_at_exit);

	std::thread (watcher).detach ();
}

void
LatencyProbe::stop ()
{
	if (!state || state->quit.exchange (true)) {
		return;
	}
	/* the watcher sleeps 20 ms at a time; longer only while it gets ready or
	 * looks up the names of a stack - up to 30 s are given for that (188.3) */
	for (int i = 0; i < 3000 && !state->watcher_gone; ++i) {
		std::this_thread::sleep_for (std::chrono::milliseconds (10));
	}
	const int64_t ran = now_ms () - state->started;
	write ("LATENCY SUMMARY: " + std::to_string (state->stalls) + " stall(s) in " + seconds (ran) + " s, together "
	       + std::to_string (state->total_ms) + " ms, the longest " + std::to_string (state->longest_ms) + " ms (limit "
	       + std::to_string (state->limit_ms) + " ms)\n");
}

void
LatencyProbe::note (std::string const& what)
{
	if (!state || state->quit) {
		return;
	}
	write ("NOTE   at " + seconds (now_ms () - state->started) + " s: " + what + "\n");
}

} /* namespace cowkit::originals */
