#pragma once

#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <functional>
#include <vector>
#include <atomic>

// fairly standard fixed size thread pool. workers block on the condition
// variable until there's something in the queue or we're shutting down.
class ThreadPool {
public:
    explicit ThreadPool(size_t num_threads) : stopping_(false) {
        for(size_t i = 0; i < num_threads; ++i) {
            workers_.emplace_back([this]{ worker_loop(); });
        }
    }

    ~ThreadPool() {
        {
            std::unique_lock<std::mutex> lock(mtx_);
            stopping_ = true;
        }
        cv_.notify_all();
        for(auto& t : workers_) {
            if(t.joinable()) t.join();
        }
    }

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    void submit(std::function<void()> job) {
        {
            std::unique_lock<std::mutex> lock(mtx_);
            jobs_.push(std::move(job));
        }
        cv_.notify_one();
    }

    size_t thread_count() const { return workers_.size(); }

private:
    std::vector<std::thread> workers_;
    std::queue<std::function<void()>> jobs_;
    std::mutex mtx_;
    std::condition_variable cv_;
    bool stopping_;

    void worker_loop() {
        while(true) {
            std::function<void()> job;
            {
                std::unique_lock<std::mutex> lock(mtx_);
                cv_.wait(lock, [this]{ return stopping_ || !jobs_.empty(); });

                if(stopping_ && jobs_.empty()) return;

                job = std::move(jobs_.front());
                jobs_.pop();
            }
            // run outside the lock so a slow job doesn't block other
            // workers from picking up new jobs
            job();
        }
    }
};
