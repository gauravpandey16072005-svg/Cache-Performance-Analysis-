#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <numeric>
#include <random>
#include <thread>
#include <vector>

using namespace std;
using namespace std::chrono;

// ------------------------------------------------------------
// Cache access benchmarks
// ------------------------------------------------------------

volatile uint64_t sink = 0;

// Sequential access
double sequential_access(const vector<int>& data) {
    uint64_t sum = 0;

    auto start = steady_clock::now();

    for (size_t i = 0; i < data.size(); ++i)
        sum += data[i];

    auto end = steady_clock::now();

    sink = sum;

    return duration<double, milli>(end - start).count();
}

// Strided access
double strided_access(const vector<int>& data, size_t stride) {
    uint64_t sum = 0;

    auto start = steady_clock::now();

    for (size_t i = 0; i < data.size(); i += stride)
        sum += data[i];

    auto end = steady_clock::now();

    sink = sum;

    return duration<double, milli>(end - start).count();
}

// Random access
double random_access(const vector<int>& data,
                     const vector<size_t>& indices) {
    uint64_t sum = 0;

    auto start = steady_clock::now();

    for (size_t index : indices)
        sum += data[index];

    auto end = steady_clock::now();

    sink = sum;

    return duration<double, milli>(end - start).count();
}

// ------------------------------------------------------------
// False sharing benchmark
// ------------------------------------------------------------

struct UnpaddedCounters {
    atomic<uint64_t> a{0};
    atomic<uint64_t> b{0};
};

// Align each counter to a separate 64-byte cache line.
struct alignas(64) PaddedCounter {
    atomic<uint64_t> value{0};
};

struct PaddedCounters {
    PaddedCounter a;
    PaddedCounter b;
};

constexpr size_t ITERATIONS = 20'000'000;

double false_sharing_test() {
    UnpaddedCounters counters;

    auto start = steady_clock::now();

    thread t1([&]() {
        for (size_t i = 0; i < ITERATIONS; ++i)
            counters.a.fetch_add(1, memory_order_relaxed);
    });

    thread t2([&]() {
        for (size_t i = 0; i < ITERATIONS; ++i)
            counters.b.fetch_add(1, memory_order_relaxed);
    });

    t1.join();
    t2.join();

    auto end = steady_clock::now();

    return duration<double, milli>(end - start).count();
}

double padded_test() {
    PaddedCounters counters;

    auto start = steady_clock::now();

    thread t1([&]() {
        for (size_t i = 0; i < ITERATIONS; ++i)
            counters.a.value.fetch_add(1, memory_order_relaxed);
    });

    thread t2([&]() {
        for (size_t i = 0; i < ITERATIONS; ++i)
            counters.b.value.fetch_add(1, memory_order_relaxed);
    });

    t1.join();
    t2.join();

    auto end = steady_clock::now();

    return duration<double, milli>(end - start).count();
}

// ------------------------------------------------------------
// Main
// ------------------------------------------------------------

int main() {

    cout << "========================================\n";
    cout << "       CACHE PERFORMANCE ANALYSIS\n";
    cout << "========================================\n\n";

    vector<size_t> working_sets = {
        4 * 1024,
        16 * 1024,
        64 * 1024,
        256 * 1024,
        1 * 1024 * 1024,
        4 * 1024 * 1024,
        16 * 1024 * 1024
    };

    ofstream csv("cache_results.csv");

    csv << "WorkingSetKB,SequentialMS,Stride4MS,RandomMS\n";

    mt19937 rng(42);

    cout << "Working Set | Sequential | Stride-4 | Random\n";
    cout << "---------------------------------------------\n";

    for (size_t bytes : working_sets) {

        size_t elements = bytes / sizeof(int);

        vector<int> data(elements);

        iota(data.begin(), data.end(), 1);

        // Generate random indices OUTSIDE the timed section.
        vector<size_t> indices(elements);

        iota(indices.begin(), indices.end(), 0);
        shuffle(indices.begin(), indices.end(), rng);

        // Warm-up
        sequential_access(data);

        double sequential = sequential_access(data);
        double stride4 = strided_access(data, 4);
        double random = random_access(data, indices);

        double kb = bytes / 1024.0;

        cout << kb << " KB\t | "
             << sequential << " ms\t | "
             << stride4 << " ms\t | "
             << random << " ms\n";

        csv << kb << ","
            << sequential << ","
            << stride4 << ","
            << random << "\n";
    }

    csv.close();

    cout << "\n========================================\n";
    cout << "          FALSE SHARING TEST\n";
    cout << "========================================\n";

    double unpadded = false_sharing_test();
    double padded = padded_test();

    cout << "Without padding : " << unpadded << " ms\n";
    cout << "With alignas(64): " << padded << " ms\n";

    cout << "Improvement      : "
         << unpadded / padded
         << "x\n";

    cout << "\nResults saved to cache_results.csv\n";

    return 0;
}
