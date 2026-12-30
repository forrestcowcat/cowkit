// CowKit 1.00.07 (requested by Forrest Cowcat): a counter that threads wait for: post() adds one, wait() takes one and
// sleeps until there is one (std::counting_semaphore is C++20). The system's own on Windows and Linux; a thread that makes
// sound may post(). No Qt. First used in Forrest's Qt port of Ardour in place of the pthreads semaphores; written natively.

#pragma once

#include <memory>

namespace cowkit::originals
{
	class Semaphore
	{
	public:

		explicit Semaphore(unsigned count = 0);
		~Semaphore();
		Semaphore(const Semaphore&) = delete;
		Semaphore& operator=(const Semaphore&) = delete;

		bool post();
		bool wait();
		bool tryWait();	// false: there is none, or wait() would have had to sleep

	private:

		struct Private;
		std::unique_ptr<Private> p;
	};
}
