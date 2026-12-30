// CowKit 1.00.05 (requested by Forrest Cowcat: "能翻qt的 这回全翻qt 不建议翻的 拿纯c++ 实现"): a lock for a few instructions at a time: who
// waits for it does not go to sleep in the system at first, which a thread that makes sound must not do. And a shared_ptr
// that one thread can replace while another takes it. Plain C++17, no Qt. First used in Forrest's Qt port of Ardour in
// place of boost's spinlock and atomic_shared_ptr; written natively.

#pragma once

#include <atomic>
#include <memory>
#include <mutex>

namespace cowkit::originals
{
	// in a loop that waits for another thread, n: the how manieth time. One pause of the processor, then a moment's sleep, in turn
	void spinWait(unsigned n);

	class SpinLock	// for std::lock_guard too
	{
	public:

		SpinLock() = default;
		SpinLock(const SpinLock&) = delete;
		SpinLock& operator=(const SpinLock&) = delete;

		void lock()
		{
			for (unsigned n = 0; !try_lock(); ++n)
				spinWait(n);
		}
		bool try_lock() { return !taken.test_and_set(std::memory_order_acquire); }
		void unlock() { taken.clear(std::memory_order_release); }

	private:

		std::atomic_flag taken = ATOMIC_FLAG_INIT;
	};

	template <class T>
	class AtomicSharedPtr	// std::atomic<std::shared_ptr> is C++20
	{
	public:

		std::shared_ptr<T> load() const
		{
			const std::lock_guard<SpinLock> l(lock);
			return value;
		}

		void store(std::shared_ptr<T> p)	// what was in it goes after the lock is free again
		{
			const std::lock_guard<SpinLock> l(lock);
			value.swap(p);
		}

	private:

		mutable SpinLock lock;
		std::shared_ptr<T> value;
	};
}
