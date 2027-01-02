// A bounded worker pool with cancelable, deadline-bounded calls and a timer. All threads are joined by shutdown().
#pragma once
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#include "Types.h"

namespace vid {

using SteadyClock = std::chrono::steady_clock;
using Deadline = SteadyClock::time_point;
inline Deadline after(double seconds) { return SteadyClock::now() + std::chrono::duration_cast<SteadyClock::duration>(std::chrono::duration<double>(seconds)); }

class CancelToken {
public:
    bool cancelled() const { return flag_.load(std::memory_order_acquire); }
    void cancel();
    // Runs at once when already cancelled. The callback must not block. Returns an id for removeCallback.
    int onCancel(std::function<void()> fn);
    void removeCallback(int id);

private:
    std::atomic<bool> flag_{false};
    std::mutex m_;
    std::map<int, std::function<void()>> fns_;
    int next_ = 0;
};
using Cancel = std::shared_ptr<CancelToken>;

class WorkPool {
public:
    explicit WorkPool(size_t threads = 4, size_t queueLimit = 64, size_t heavyLimit = 2);
    ~WorkPool();
    // heavy: full-size extraction, at most heavyLimit at a time. False when the queue is full or the pool is closing.
    bool submit(std::function<void()> job, bool heavy = false);
    // Runs fn on a worker and waits. Returns kTimeout / kCancelled early; a late fn result is discarded. Queue time counts.
    int32_t call(const Cancel& cancel, Deadline deadline, bool heavy, std::function<int32_t()> fn);
    uint64_t at(Deadline when, std::function<void()> fn);  // timer, runs on the timer thread
    void cancelTimer(uint64_t id);
    void shutdown();

private:
    struct Job { std::function<void()> fn; bool heavy; };
    void work();
    void time();
    std::mutex m_;
    std::condition_variable cv_, timerCv_;
    std::deque<Job> jobs_;
    std::multimap<Deadline, std::pair<uint64_t, std::function<void()>>> timers_;
    std::vector<std::thread> threads_;
    size_t queueLimit_, heavyLimit_, heavy_ = 0;
    uint64_t nextTimer_ = 0;
    bool stop_ = false;
};

}  // namespace vid
