/**
 * @file semaphore.h
 * @brief Binary semaphore implementation using mutex and condition variable.
 * @author Konstantin A. Pankov, explorus@mail.ru
 * @copyright MIT License
 * @date 18/11/2026
 *
 * The MIT License
 *
 * Copyright(c) 2018-2026 Konstantin Pankov, explorus@mail.ru
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files(the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and / or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions :
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */
#ifndef _SEMAPHORE_H_
#define _SEMAPHORE_H_

#include <mutex>
#include <condition_variable>

 /**
  * @brief Binary semaphore implementation using mutex and condition variable.
  * @details The semaphore appeared in the C++20 standard and at the time of
  *          writing this code is still not implemented in the standard library in
  *          Visual Studio, so we need to have our own implementation, especially since
  *          it is quite simple.
  *
  *          This is a counting semaphore initialized to 1 (binary).
  *          It is non-copyable and non-movable due to std::mutex and std::condition_variable.
  */
class semaphore {
	size_t avail_{ 1 }; // binary semaphore
	std::mutex mutex_;
	std::condition_variable cv_;
public:
	/**
	 * @brief Acquire the semaphore (decrement counter, wait if zero).
	 * @details Blocks the calling thread until the semaphore is available.
	 */
	void acquire()
	{
		std::unique_lock<std::mutex> lock(mutex_);
		cv_.wait(lock, [this] { return avail_ > 0; });
		--avail_;
	}

	/**
	 * @brief Release the semaphore (increment counter, wake one waiter).
	 * @details Makes the semaphore available and wakes one waiting thread.
	 */
	void release() noexcept
	{
		{
			std::lock_guard<std::mutex> lock(mutex_);
			++avail_;
		}
		cv_.notify_one();
	}

	semaphore() = default;
	~semaphore() = default;
	semaphore(const semaphore&) = delete;
	semaphore& operator=(const semaphore&) = delete;
	semaphore(semaphore&&) = delete;
	semaphore& operator=(semaphore&&) = delete;
};

#endif
