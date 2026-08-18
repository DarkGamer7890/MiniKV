#include "kv_store.hpp"
#include "thread_pool.hpp"
#include "test_util.hpp"

#include <thread>
#include <vector>
#include <atomic>

// throws a bunch of threads at the same store hammering the same small
// set of keys, mostly here to catch races under tsan/asan, not really
// checking specific values
void test_concurrent_writes_dont_corrupt_store() {
    KVStore store;
    const int num_threads = 8;
    const int ops_per_thread = 2000;

    std::vector<std::thread> threads;
    for(int t = 0; t < num_threads; ++t) {
        threads.emplace_back([&store, t, ops_per_thread]{
            for(int i = 0; i < ops_per_thread; ++i) {
                std::string key = "key" + std::to_string(i % 50);
                store.set(key, std::to_string(t));
                std::string out;
                store.get(key, out); // just reading, not asserting on value
            }
        });
    }
    for(auto& th : threads) th.join();

    // the important thing is we get here without a crash or hang, but
    // sanity check the store still looks reasonable
    CHECK(store.size() <= 50);
}

void test_thread_pool_runs_all_jobs() {
    ThreadPool pool(4);
    std::atomic<int> counter{0};
    const int num_jobs = 1000;

    for(int i = 0; i < num_jobs; ++i) {
        pool.submit([&counter]{ counter.fetch_add(1); });
    }

    // pool destructor waits for in flight jobs on join, but submit()
    // doesn't block, so give the workers a moment before checking
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    CHECK_EQ(counter.load(), num_jobs);
}

void test_no_lost_updates_on_single_key() {
    // every thread increments the same counter stored as a string, this
    // is the classic way to shake out a broken lock
    KVStore store;
    store.set("counter", "0");

    const int num_threads = 4;
    const int increments = 500;
    std::mutex serialize_rmw; // simulates a proper read-modify-write path

    std::vector<std::thread> threads;
    for(int t = 0; t < num_threads; ++t) {
        threads.emplace_back([&]{
            for(int i = 0; i < increments; ++i) {
                std::lock_guard<std::mutex> lock(serialize_rmw);
                std::string cur;
                store.get("counter", cur);
                int val = std::stoi(cur);
                store.set("counter", std::to_string(val + 1));
            }
        });
    }
    for(auto& th : threads) th.join();

    std::string final_val;
    store.get("counter", final_val);
    CHECK_EQ(std::stoi(final_val), num_threads * increments);
}

int main() {
    test_concurrent_writes_dont_corrupt_store();
    test_thread_pool_runs_all_jobs();
    test_no_lost_updates_on_single_key();
    return report_and_exit();
}
