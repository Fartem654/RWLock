#include <iostream>
#include <thread>
#include <vector>
#include <cassert>
#include <atomic>
#include <chrono>
#include "RWLock.h"

std::atomic<int> activeReaders{ 0 };
std::atomic<int> activeWriters{ 0 };
std::atomic<bool> violation{ false };
std::atomic<bool> simReading{ false };

void busyWait(int n) {
    volatile int sink = 0;
    for (int i = 0; i < n; ++i) sink += i;
}

void reader_body(RWLock& lock, int iters) {
    for (int i = 0; i < iters; ++i) {
        lock.AcquireShared();
        // внутри критической секции писателей быть не должно
        if (activeWriters.load() > 0) violation = true;
        activeReaders.fetch_add(1, std::memory_order_relaxed);
        if (activeReaders.load(std::memory_order_relaxed) > 1) simReading = true;

        busyWait(10000);

        activeReaders.fetch_sub(1, std::memory_order_relaxed);
        lock.ReleaseShared();
    }
}

void writer_body(RWLock& lock, int iters) {
    for (int i = 0; i < iters; ++i) {
        lock.AcquireExclusive();
        // внутри ни читателей, ни других писателей
        if (activeWriters.load() > 0) violation = true;
        if (activeReaders.load() > 0) violation = true;
        activeWriters.fetch_add(1);

        busyWait(10000);

        activeWriters.fetch_sub(1);
        lock.ReleaseExclusive();
    }
}

int main() {
    for (Mode m : {Mode::ReaderPriority, Mode::WriterPriority, Mode::Fair}) {
        std::cout << "Mode " << static_cast<int>(m) << '\n';

        violation = false;
        simReading = false;

        RWLock lock(m);
        std::vector<std::thread> threads;
        for (int i = 0; i < 4; ++i) threads.emplace_back(reader_body, std::ref(lock), 1000);
        for (int i = 0; i < 2; ++i) threads.emplace_back(writer_body, std::ref(lock), 1000);

        auto start = std::chrono::high_resolution_clock::now();
        for (auto& t : threads) t.join();
        auto end = std::chrono::high_resolution_clock::now();

        std::cout << "Time: " << std::chrono::duration<double, std::milli>(end - start).count() << " ms\n";
        if (violation) { std::cout << "FAIL\n"; return 1; }
        std::cout << "PASS, simultaneous reading: " << simReading.load() << "\n\n";
    }
    return 0;
}
