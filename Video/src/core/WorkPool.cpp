#include "WorkPool.h"

namespace vid {

void CancelToken::cancel() {
    std::map<int, std::function<void()>> fns;
    {
        std::lock_guard<std::mutex> l(m_);
        if (flag_.exchange(true)) return;
        fns.swap(fns_);
    }
    for (auto& [id, f] : fns) f();
}

int CancelToken::onCancel(std::function<void()> fn) {
    {
        std::lock_guard<std::mutex> l(m_);
        if (!flag_) { fns_[++next_] = std::move(fn); return next_; }
    }
    fn();
    return 0;
}

void CancelToken::removeCallback(int id) {
    std::function<void()> dead;
    std::lock_guard<std::mutex> l(m_);
    auto it = fns_.find(id);
    if (it != fns_.end()) { dead = std::move(it->second); fns_.erase(it); }
}

WorkPool::WorkPool(size_t threads, size_t queueLimit, size_t heavyLimit) : queueLimit_(queueLimit), heavyLimit_(heavyLimit) {
    try {
        for (size_t i = 0; i < threads; ++i) threads_.emplace_back([this] { work(); });
        threads_.emplace_back([this] { time(); });
    } catch (...) {
        shutdown();
        throw;
    }
}

WorkPool::~WorkPool() { shutdown(); }

void WorkPool::shutdown() {
    std::vector<std::thread> threads;
    {
        std::lock_guard<std::mutex> l(m_);
        stop_ = true;
        jobs_.clear();
        timers_.clear();
        threads.swap(threads_);
    }
    cv_.notify_all();
    timerCv_.notify_all();
    for (auto& t : threads) if (t.joinable()) t.join();
}

bool WorkPool::submit(std::function<void()> job, bool heavy) {
    {
        std::lock_guard<std::mutex> l(m_);
        if (stop_ || jobs_.size() >= queueLimit_) return false;
        jobs_.push_back({std::move(job), heavy});
    }
    cv_.notify_one();
    return true;
}

void WorkPool::work() {
    std::unique_lock<std::mutex> l(m_);
    for (;;) {
        auto next = jobs_.end();
        for (auto it = jobs_.begin(); it != jobs_.end(); ++it)
            if (!it->heavy || heavy_ < heavyLimit_) { next = it; break; }
        if (stop_) return;
        if (next == jobs_.end()) { cv_.wait(l); continue; }
        Job job = std::move(*next);
        jobs_.erase(next);
        if (job.heavy) ++heavy_;
        l.unlock();
        try { job.fn(); } catch (...) {}  // a job reports its own failures; nothing may escape the thread
        job.fn = nullptr;
        l.lock();
        if (job.heavy) { --heavy_; cv_.notify_one(); }
    }
}

int32_t WorkPool::call(const Cancel& cancel, Deadline deadline, bool heavy, std::function<int32_t()> fn) {
    struct Shared { std::mutex m; std::condition_variable cv; bool done = false; int32_t result = kBackend; };
    auto s = std::make_shared<Shared>();
    if (cancel->cancelled()) return kCancelled;
    bool queued = submit([s, cancel, fn = std::move(fn)] {
        int32_t r = kCancelled;
        if (!cancel->cancelled()) {
            try { r = fn(); } catch (const std::bad_alloc&) { r = kResourceLimit; } catch (...) { r = kBackend; }
        }
        std::lock_guard<std::mutex> l(s->m);
        s->done = true;
        s->result = r;
        s->cv.notify_all();
    }, heavy);
    if (!queued) return kResourceLimit;
    int id = cancel->onCancel([s] { std::lock_guard<std::mutex> l(s->m); s->cv.notify_all(); });
    int32_t result;
    {
        std::unique_lock<std::mutex> l(s->m);
        bool finished = s->cv.wait_until(l, deadline, [&] { return s->done || cancel->cancelled(); });
        result = cancel->cancelled() ? kCancelled : !finished ? kTimeout : s->result;
    }
    cancel->removeCallback(id);
    return result;
}

uint64_t WorkPool::at(Deadline when, std::function<void()> fn) {
    uint64_t id;
    {
        std::lock_guard<std::mutex> l(m_);
        if (stop_) return 0;
        id = ++nextTimer_;
        timers_.insert({when, {id, std::move(fn)}});
    }
    timerCv_.notify_all();
    return id;
}

void WorkPool::cancelTimer(uint64_t id) {
    std::lock_guard<std::mutex> l(m_);
    for (auto it = timers_.begin(); it != timers_.end(); ++it)
        if (it->second.first == id) { timers_.erase(it); return; }
}

void WorkPool::time() {
    std::unique_lock<std::mutex> l(m_);
    while (!stop_) {
        if (timers_.empty()) { timerCv_.wait(l); continue; }
        auto when = timers_.begin()->first;
        if (SteadyClock::now() < when) { timerCv_.wait_until(l, when); continue; }
        auto fn = std::move(timers_.begin()->second.second);
        timers_.erase(timers_.begin());
        l.unlock();
        try { fn(); } catch (...) {}
        fn = nullptr;
        l.lock();
    }
}

}  // namespace vid
