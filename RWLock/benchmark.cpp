#include <iostream>
#include <thread>
#include <vector>
#include <atomic>
#include <chrono>
#include <algorithm>
#include "RWLock.h"

constexpr int iterations = 10000;
constexpr int runs = 3;

struct Result {
    double avg = 0;
    double max = 0;
};

// Вычисление среднего и максимального времени ожидания
Result measure(const std::vector<long long>& waits) {
    Result r;
    long long sum = 0, mx = 0;
    for (auto w : waits) {
        sum += w;
        mx = std::max(mx, w);
    }
    r.avg = double(sum) / waits.size();
    r.max = double(mx);
    return r;
}

void bench(const char* name, Mode mode, int readers, int writers) {
    double total_ms_sum = 0;
    double r_avg_sum = 0, r_max_worst = 0;
    double w_avg_sum = 0, w_max_worst = 0;

    for (int run = 0; run < runs; ++run) {
        RWLock lock(mode);
        int value = 0;

        // Для каждого потока отдельный вектор с замерами времени ожидания
        std::vector<std::vector<long long>> readerWaits(readers), writerWaits(writers);

        auto reader_body = [&](int idx) {
            auto& local = readerWaits[idx];
            local.reserve(iterations);
            for (int i = 0; i < iterations; ++i) {
                // Измеряется только время захвата замка, критическая секция не входит
                auto before = std::chrono::high_resolution_clock::now();
                lock.AcquireShared();
                auto acquired = std::chrono::high_resolution_clock::now();
                local.push_back(std::chrono::duration_cast<std::chrono::microseconds>(acquired - before).count());
                (void)value;
                lock.ReleaseShared();
            }
            };

        auto writer_body = [&](int idx) {
            auto& local = writerWaits[idx];
            local.reserve(iterations);
            for (int i = 0; i < iterations; ++i) {
                auto before = std::chrono::high_resolution_clock::now();
                lock.AcquireExclusive();
                auto acquired = std::chrono::high_resolution_clock::now();
                local.push_back(std::chrono::duration_cast<std::chrono::microseconds>(acquired - before).count());
                ++value;
                lock.ReleaseExclusive();
            }
            };

        std::vector<std::thread> threads;
        for (int i = 0; i < readers; ++i) threads.emplace_back(reader_body, i);
        for (int i = 0; i < writers; ++i) threads.emplace_back(writer_body, i);

        auto start = std::chrono::high_resolution_clock::now();
        for (auto& t : threads) t.join();
        auto end = std::chrono::high_resolution_clock::now();

        double total_ms = std::chrono::duration<double, std::milli>(end - start).count();
        total_ms_sum += total_ms;

        // Объединение всех замеров в один вектор для подсчёта статистики
        std::vector<long long> allReaderWaits, allWriterWaits;
        for (auto& v : readerWaits) allReaderWaits.insert(allReaderWaits.end(), v.begin(), v.end());
        for (auto& v : writerWaits) allWriterWaits.insert(allWriterWaits.end(), v.begin(), v.end());

        Result rr = measure(allReaderWaits);
        Result rw = measure(allWriterWaits);

        // avg усредняем по прогонам, max берём худший из прогонов
        r_avg_sum += rr.avg;
        r_max_worst = std::max(r_max_worst, rr.max);
        w_avg_sum += rw.avg;
        w_max_worst = std::max(w_max_worst, rw.max);
    }

    double total_ms = total_ms_sum / runs;
    double r_avg = r_avg_sum / runs / 1000;
    double w_avg = w_avg_sum / runs / 1000;
    double r_max = r_max_worst / 1000;
    double w_max = w_max_worst / 1000;

    int ops = (readers + writers) * iterations;
    std::cout << name << " " << readers << "R" << writers << "W | "
        << total_ms << " ms, " << int(ops / total_ms * 1000) << " ops/s | "
        << "R avg " << r_avg << " ms, max " << r_max << " ms | "
        << "W avg " << w_avg << " ms, max " << w_max << " ms\n";
}

int main() {
    // Прогон всех трёх режимов при различном количестве потоков
    for (int readers : {4, 16}) {
        for (int writers : {2, 8}) {
            bench("ReaderPriority", Mode::ReaderPriority, readers, writers);
            bench("WriterPriority", Mode::WriterPriority, readers, writers);
            bench("Fair", Mode::Fair, readers, writers);
            std::cout << '\n';
        }
    }
    return 0;
}