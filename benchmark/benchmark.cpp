#include "kv_store.hpp"

#include <chrono>
#include <thread>
#include <vector>
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <random>

using clk = std::chrono::steady_clock;

// runs num_threads workers each doing ops_per_thread SETs followed by
// ops_per_thread GETs against the same store, and reports throughput
// plus rough latency numbers off a sample of the calls.
struct BenchResult {
    double ops_per_sec;
    double avg_latency_us;
    double p99_latency_us;
};

BenchResult run_bench(int num_threads, int ops_per_thread) {
    KVStore store;
    std::vector<std::thread> threads;
    std::vector<std::vector<double>> latencies_per_thread(num_threads);

    auto start = clk::now();

    for(int t = 0; t < num_threads; ++t) {
        threads.emplace_back([&, t]{
            std::mt19937 rng(t);
            std::vector<double>& latencies = latencies_per_thread[t];
            latencies.reserve(ops_per_thread * 2);

            for(int i = 0; i < ops_per_thread; ++i) {
                std::string key = "key" + std::to_string(i % 10000);
                std::string value = "value" + std::to_string(i);

                auto op_start = clk::now();
                store.set(key, value);
                auto op_end = clk::now();
                latencies.push_back(std::chrono::duration<double, std::micro>(op_end - op_start).count());
            }

            for(int i = 0; i < ops_per_thread; ++i) {
                std::string key = "key" + std::to_string(i % 10000);
                std::string out;

                auto op_start = clk::now();
                store.get(key, out);
                auto op_end = clk::now();
                latencies.push_back(std::chrono::duration<double, std::micro>(op_end - op_start).count());
            }
        });
    }
    for(auto& th : threads) th.join();

    auto end = clk::now();
    double seconds = std::chrono::duration<double>(end - start).count();
    long total_ops = static_cast<long>(num_threads) * ops_per_thread * 2;

    std::vector<double> all_latencies;
    for(auto& v : latencies_per_thread) {
        all_latencies.insert(all_latencies.end(), v.begin(), v.end());
    }
    std::sort(all_latencies.begin(), all_latencies.end());

    double sum = 0;
    for(double v : all_latencies) sum += v;
    double avg = all_latencies.empty() ? 0 : sum / all_latencies.size();
    double p99 = all_latencies.empty() ? 0 : all_latencies[static_cast<size_t>(all_latencies.size() * 0.99)];

    return { total_ops / seconds, avg, p99 };
}

int main(int argc, char** argv) {
    int ops_per_thread = 250000; // per thread, both SET and GET run this many times
    if(argc > 1) ops_per_thread = std::atoi(argv[1]);

    std::cout << "MiniKV Benchmark\n";
    std::cout << "-------------------------\n";
    std::cout << "ops per thread (set + get each): " << ops_per_thread << "\n\n";

    std::vector<int> thread_counts = { 1, 2, 4, 8 };

    std::cout << std::left << std::setw(10) << "threads"
              << std::setw(18) << "ops/sec"
              << std::setw(16) << "avg lat (us)"
              << "p99 lat (us)\n";

    for(int n : thread_counts) {
        BenchResult r = run_bench(n, ops_per_thread);
        std::cout << std::left << std::setw(10) << n
                  << std::setw(18) << std::fixed << std::setprecision(0) << r.ops_per_sec
                  << std::setw(16) << std::setprecision(2) << r.avg_latency_us
                  << r.p99_latency_us << "\n";
    }

    return 0;
}
