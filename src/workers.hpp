#pragma once
#include <atomic>
#include <condition_variable>
#include <exception>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

namespace lac {
// A small, bounded group for independent track tiles. The calling thread
// participates. Audio is always summed in score order on that thread.
class Workers {
    std::vector<std::thread> helpers;
    std::mutex lock;
    std::condition_variable ready, done;
    size_t sequence = 0, pending = 0, count = 0;
    bool stopping = false;
    std::atomic<size_t> cursor{0};
    std::exception_ptr error;
    std::function<void(size_t)> job;

    void consume() {
        try {
            for (;;) {
                auto i = cursor.fetch_add(1, std::memory_order_relaxed);
                if (i >= count)
                    break;
                job(i);
            }
        } catch (...) {
            std::lock_guard guard(lock);
            if (!error)
                error = std::current_exception();
        }
    }
    void worker() {
        size_t seen = 0;
        std::unique_lock guard(lock);
        for (;;) {
            ready.wait(guard, [&] { return stopping || sequence != seen; });
            if (stopping)
                return;
            seen = sequence;
            guard.unlock();
            consume();
            guard.lock();
            if (--pending == 0)
                done.notify_one();
        }
    }
    void stop() {
        {
            std::lock_guard guard(lock);
            stopping = true;
        }
        ready.notify_all();
        for (auto& thread : helpers)
            thread.join();
    }

  public:
    explicit Workers(int jobs) {
        try {
            for (int i = 1; i < jobs; ++i)
                helpers.emplace_back([this] { worker(); });
        } catch (...) {
            stop();
            throw;
        }
    }
    ~Workers() { stop(); }
    template <class F> void run(size_t n, F f) {
        if (helpers.empty()) {
            for (size_t i = 0; i < n; ++i)
                f(i);
            return;
        }
        {
            std::lock_guard guard(lock);
            job = f;
            count = n;
            cursor.store(0, std::memory_order_relaxed);
            pending = helpers.size();
            ++sequence;
        }
        ready.notify_all();
        consume();
        std::unique_lock guard(lock);
        done.wait(guard, [&] { return pending == 0; });
        if (error)
            std::rethrow_exception(error);
    }
};
} // namespace lac
