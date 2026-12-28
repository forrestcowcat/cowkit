/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * YOURS (cowkit_winapi), requested by Forrest Cowcat. Source-level Win32 subset.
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
// Threads and events (W8, CowKit 0.38.08).  One lock for all of them: a program has a handful, and waiting for several
// at once is simple this way.
#include "../core/state.h"
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <cwchar>
#include <mutex>
#include <system_error>
#include <thread>
#include <utility>
using namespace yours;
namespace {
struct Object {
    bool thread{}, manual{true}, signalled{};
    DWORD code{259}; // STILL_ACTIVE
    // A mutex belongs to a thread, which may take it several times (CowKit 0.39.11; before: an event.  Found by Copilot)
    bool mutex{}, abandoned{};
    DWORD owner{};
    int depth{};
    bool free(DWORD me) const { return mutex ? !owner || owner == me : signalled; }
};
struct Kernel {
    std::mutex lock;
    std::condition_variable changed;
    std::map<HANDLE, std::shared_ptr<Object>> open;
    uintptr_t serial{0xa00000};
};
// Never destroyed: a thread that is still at work when the program ends may come by
Kernel &kernel() {
    static auto k = new Kernel;
    return *k;
}
// What a thread still has when it ends is free again, and the next one is told
struct Holdings {
    std::vector<std::shared_ptr<Object>> all;
    ~Holdings() {
        if (all.empty())
            return;
        auto &k = kernel();
        std::lock_guard<std::mutex> hold(k.lock);
        for (auto &o : all) {
            o->owner = 0;
            o->depth = 0;
            o->abandoned = true;
        }
        k.changed.notify_all();
    }
};
thread_local Holdings holdings;
// With the lock held: the object lets this thread through.  True: a mutex whose owner ended without a word
bool pass(const std::shared_ptr<Object> &o, DWORD me) {
    if (o->mutex) {
        if (!o->owner)
            holdings.all.push_back(o);
        o->owner = me;
        ++o->depth;
        return std::exchange(o->abandoned, false);
    }
    if (!o->manual)
        o->signalled = false;
    return false;
}
// Events and mutexes share their names, within this program.  Never destroyed, as the kernel
std::map<std::wstring, std::weak_ptr<Object>> &names() {
    static auto n = new std::map<std::wstring, std::weak_ptr<Object>>;
    return *n;
}
HANDLE keep(Kernel &k, std::shared_ptr<Object> o) {
    auto h = HANDLE(k.serial += 4);
    k.open[h] = std::move(o);
    return h;
}
BOOL signal(HANDLE h, bool on) {
    auto &k = kernel();
    std::lock_guard<std::mutex> hold(k.lock);
    auto i = k.open.find(h);
    if (i == k.open.end() || i->second->thread || i->second->mutex) {
        error = ERROR_INVALID_HANDLE;
        return FALSE;
    }
    i->second->signalled = on;
    if (on)
        k.changed.notify_all();
    return TRUE;
}
} // namespace
HANDLE CreateEventW(SECURITY_ATTRIBUTES *, BOOL manual, BOOL on, LPCWSTR name) {
    if (name)
        missing("events shared by name between programs");
    auto &k = kernel();
    std::lock_guard<std::mutex> hold(k.lock);
    error = 0;
    if (name)
        if (auto there = names()[name].lock()) {
            if (there->mutex) {
                error = ERROR_INVALID_HANDLE;
                return nullptr;
            }
            error = ERROR_ALREADY_EXISTS;
            return keep(k, there);
        }
    auto o = std::make_shared<Object>();
    o->manual = manual;
    o->signalled = on;
    if (name)
        names()[name] = o;
    return keep(k, o);
}
BOOL SetEvent(HANDLE h) { return signal(h, true); }
BOOL ResetEvent(HANDLE h) { return signal(h, false); }
// By name within this program; between programs: NOT PORTED YET, each one is told it is the first
HANDLE CreateMutexW(SECURITY_ATTRIBUTES *, BOOL owned, LPCWSTR name) {
    auto &k = kernel();
    const auto me = GetCurrentThreadId();
    std::lock_guard<std::mutex> hold(k.lock);
    error = 0;
    if (name)
        if (auto there = names()[name].lock()) { // owned does not count then
            if (!there->mutex) {
                error = ERROR_INVALID_HANDLE;
                return nullptr;
            }
            error = ERROR_ALREADY_EXISTS;
            return keep(k, there);
        }
    auto o = std::make_shared<Object>();
    o->mutex = true;
    if (owned)
        pass(o, me);
    if (name)
        names()[name] = o;
    return keep(k, o);
}
BOOL ReleaseMutex(HANDLE h) {
    auto &k = kernel();
    std::lock_guard<std::mutex> hold(k.lock);
    auto i = k.open.find(h);
    if (i == k.open.end() || !i->second->mutex) {
        error = ERROR_INVALID_HANDLE;
        return FALSE;
    }
    auto o = i->second;
    if (o->owner != GetCurrentThreadId()) {
        error = ERROR_NOT_OWNER;
        return FALSE;
    }
    if (!--o->depth) {
        o->owner = 0;
        auto &mine = holdings.all;
        mine.erase(std::remove(mine.begin(), mine.end(), o), mine.end());
        k.changed.notify_all();
    }
    return TRUE;
}
HANDLE CreateThread(SECURITY_ATTRIBUTES *, SIZE_T, LPTHREAD_START_ROUTINE f, LPVOID p, DWORD flags, LPDWORD id) {
    if (!f || flags) {
        if (flags)
            missing("CreateThread flags");
        return nullptr;
    }
    auto &k = kernel();
    auto o = std::make_shared<Object>();
    o->thread = true;
    std::unique_lock<std::mutex> hold(k.lock);
    DWORD number = 0;
    try {
        std::thread([&k, o, f, p, &number] {
            {
                std::lock_guard<std::mutex> h(k.lock);
                number = GetCurrentThreadId();
                k.changed.notify_all();
            }
            auto r = f(p);
            std::lock_guard<std::mutex> h(k.lock);
            o->code = r;
            o->signalled = true;
            k.changed.notify_all();
        }).detach();
    } catch (const std::system_error &) {
        return nullptr;
    }
    k.changed.wait(hold, [&] { return number != 0; });
    if (id)
        *id = number;
    return keep(k, o);
}
BOOL GetExitCodeThread(HANDLE h, LPDWORD code) {
    auto &k = kernel();
    std::lock_guard<std::mutex> hold(k.lock);
    auto i = k.open.find(h);
    if (i == k.open.end() || !i->second->thread || !code)
        return FALSE;
    *code = i->second->code;
    return TRUE;
}
BOOL QueueUserWorkItem(LPTHREAD_START_ROUTINE f, LPVOID p, ULONG) {
    auto h = CreateThread(nullptr, 0, f, p, 0, nullptr);
    return h && CloseHandle(h);
}
DWORD WaitForMultipleObjects(DWORD n, const HANDLE *h, BOOL all, DWORD ms) {
    if (!h || !n || n > MAXIMUM_WAIT_OBJECTS) {
        error = ERROR_INVALID_PARAMETER;
        return WAIT_FAILED;
    }
    auto &k = kernel();
    std::unique_lock<std::mutex> hold(k.lock);
    std::vector<std::shared_ptr<Object>> o;
    for (DWORD i = 0; i < n; ++i) {
        auto at = k.open.find(h[i]);
        if (at == k.open.end()) {
            error = ERROR_INVALID_HANDLE;
            return WAIT_FAILED;
        }
        if (all && std::find(o.begin(), o.end(), at->second) != o.end()) { // one twice: Windows will not wait for that
            error = ERROR_INVALID_PARAMETER;
            return WAIT_FAILED;
        }
        o.push_back(at->second); // it stays while we wait, whoever closes it
    }
    size_t first = 0;
    const auto me = GetCurrentThreadId();
    auto ready = [&] {
        size_t on = 0;
        for (size_t i = o.size(); i--;)
            if (o[i]->free(me)) {
                ++on;
                first = i;
            }
        return all ? on == o.size() : on > 0;
    };
    if (ms == INFINITE)
        k.changed.wait(hold, ready);
    else if (!k.changed.wait_for(hold, std::chrono::milliseconds(ms), ready))
        return WAIT_TIMEOUT;
    bool abandoned = false;
    for (size_t i = 0; i < o.size(); ++i) // an automatic event lets one through, a mutex is ours now
        if (all || i == first)
            abandoned = pass(o[i], me) || abandoned;
    return (abandoned ? WAIT_ABANDONED : WAIT_OBJECT_0) + (all ? 0 : DWORD(first));
}
DWORD WaitForSingleObject(HANDLE h, DWORD ms) { return WaitForMultipleObjects(1, &h, FALSE, ms); }
BOOL CloseHandle(HANDLE h) {
    if (closeFile(h))
        return TRUE;
    auto &k = kernel();
    std::lock_guard<std::mutex> hold(k.lock);
    if (k.open.erase(h))
        return TRUE;
    error = ERROR_INVALID_HANDLE;
    return FALSE;
}
DWORD GetEnvironmentVariableA(LPCSTR name, LPSTR to, DWORD room) {
    auto v = name ? std::getenv(name) : nullptr;
    if (!v) {
        error = ERROR_ENVVAR_NOT_FOUND;
        return 0;
    }
    auto n = DWORD(std::char_traits<char>::length(v));
    if (!to || room <= n)
        return n + 1;
    std::copy(v, v + n + 1, to);
    return n;
}
DWORD GetEnvironmentVariableW(LPCWSTR name, LPWSTR to, DWORD room) {
    char u[512];
    if (!name || !WideCharToMultiByte(CP_UTF8, 0, name, -1, u, sizeof u, nullptr, nullptr))
        return 0;
    auto v = std::getenv(u);
    if (!v) {
        error = ERROR_ENVVAR_NOT_FOUND;
        return 0;
    }
    auto n = DWORD(MultiByteToWideChar(CP_UTF8, 0, v, -1, nullptr, 0));
    if (room < n)
        return n;
    MultiByteToWideChar(CP_UTF8, 0, v, -1, to, int(room));
    return n - 1;
}
// ---- named pipes
static BOOL noPipes() {
    missing("named pipes");
    error = ERROR_NOT_SUPPORTED;
    return FALSE;
}
HANDLE CreateNamedPipeW(LPCWSTR, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, SECURITY_ATTRIBUTES *) {
    noPipes();
    return INVALID_HANDLE_VALUE;
}
BOOL ConnectNamedPipe(HANDLE, LPOVERLAPPED) { return noPipes(); }
BOOL DisconnectNamedPipe(HANDLE) { return noPipes(); }
BOOL SetNamedPipeHandleState(HANDLE, LPDWORD, LPDWORD, LPDWORD) { return noPipes(); }
BOOL GetOverlappedResult(HANDLE, LPOVERLAPPED, LPDWORD, BOOL) { return noPipes(); }
BOOL CancelIo(HANDLE) { return noPipes(); }
// ---- CowKit 0.39.10
BOOL SetEnvironmentVariableW(LPCWSTR name, LPCWSTR value) {
    auto utf = [](LPCWSTR s) {
        std::string u(size_t(WideCharToMultiByte(CP_UTF8, 0, s, -1, nullptr, 0, nullptr, nullptr)), 0);
        WideCharToMultiByte(CP_UTF8, 0, s, -1, &u[0], int(u.size()), nullptr, nullptr);
        u.resize(u.size() - 1);
        return u;
    };
    if (!name || !*name || std::wcschr(name, L'=')) {
        error = ERROR_INVALID_PARAMETER;
        return FALSE;
    }
    return !(value ? ::setenv(utf(name).c_str(), utf(value).c_str(), 1) : ::unsetenv(utf(name).c_str()));
}
// A thread of its own for each wait, not one of a pool.  What it needs belongs to it and to whoever ends it, not to handles
namespace {
struct Waiting {
    std::mutex lock;
    std::condition_variable changed;
    HANDLE stop{}, tell{}; // tell: the program's event, set when nothing runs any more
    bool over{}, running{}, ended{};
};
std::mutex waitLock;
std::map<HANDLE, std::shared_ptr<Waiting>> &waits() {
    static auto w = new std::map<HANDLE, std::shared_ptr<Waiting>>;
    return *w;
}
}
BOOL RegisterWaitForSingleObject(HANDLE *out, HANDLE what, WAITORTIMERCALLBACK f, LPVOID p, ULONG ms, ULONG how) {
    if (!out || !what || !f) {
        error = ERROR_INVALID_PARAMETER;
        return FALSE;
    }
    auto w = std::make_shared<Waiting>();
    w->stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    try {
        std::thread([=] {
            const HANDLE both[]{w->stop, what};
            for (;;) {
                const auto r = WaitForMultipleObjects(2, both, FALSE, ms);
                if (r != WAIT_OBJECT_0 + 1 && r != WAIT_TIMEOUT)
                    break; // told to stop, or the object is closed
                {
                    std::lock_guard<std::mutex> hold(w->lock);
                    if (w->over)
                        break;
                    w->running = true;
                }
                f(p, r == WAIT_TIMEOUT);
                {
                    std::lock_guard<std::mutex> hold(w->lock);
                    w->running = false;
                }
                if (how & WT_EXECUTEONLYONCE)
                    break;
            }
            CloseHandle(w->stop); // nobody but this thread waits for it
            std::lock_guard<std::mutex> hold(w->lock);
            w->ended = true;
            if (w->tell)
                SetEvent(w->tell);
            w->changed.notify_all();
        }).detach();
    } catch (const std::system_error &) {
        CloseHandle(w->stop);
        return FALSE;
    }
    static uintptr_t serial = 0xe00000;
    std::lock_guard<std::mutex> hold(waitLock);
    *out = HANDLE(++serial);
    waits()[*out] = w;
    return TRUE;
}
// done: INVALID_HANDLE_VALUE waits here until a callback that runs has come back; an event is set when it has (0.39.11;
// before: at once.  Found by Copilot); nullptr: no waiting, FALSE and ERROR_IO_PENDING while one runs
BOOL UnregisterWaitEx(HANDLE h, HANDLE done) {
    std::shared_ptr<Waiting> w;
    {
        std::lock_guard<std::mutex> hold(waitLock);
        auto i = waits().find(h);
        if (i == waits().end()) {
            error = ERROR_INVALID_HANDLE;
            return FALSE;
        }
        w = i->second;
        waits().erase(i);
    }
    std::unique_lock<std::mutex> hold(w->lock);
    w->over = true;
    if (w->ended) {
        if (done && done != INVALID_HANDLE_VALUE)
            SetEvent(done);
        return TRUE;
    }
    SetEvent(w->stop);
    if (done == INVALID_HANDLE_VALUE)
        w->changed.wait(hold, [&] { return w->ended; });
    else {
        w->tell = done;
        if (w->running) {
            error = ERROR_IO_PENDING;
            return FALSE;
        }
    }
    return TRUE;
}
BOOL UnregisterWait(HANDLE h) { return UnregisterWaitEx(h, nullptr); }
