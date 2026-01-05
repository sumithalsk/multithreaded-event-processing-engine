#include "engine.h"

#include <chrono>

static std::uint64_t now_ns() {
    return (std::uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

static void do_work_us(std::uint32_t us) {
    if (us == 0) return;
    // sleep is fine for a simulator
    std::this_thread::sleep_for(std::chrono::microseconds(us));
}

EventEngine::EventEngine(int workers) : workers_(workers) {
    if (workers_ <= 0) workers_ = 1;
}

EventEngine::~EventEngine() {
    stop();
}

void EventEngine::start() {
    bool expected = false;
    if (!running_.compare_exchange_strong(expected, true)) return;

    stopping_.store(false);
    start_ns_ = now_ns();

    threads_.clear();
    threads_.reserve((std::size_t)workers_);
    for (int i = 0; i < workers_; i++) {
        threads_.emplace_back(&EventEngine::worker_loop, this, i);
    }
}

void EventEngine::stop() {
    if (!running_.load()) return;

    stopping_.store(true);
    {
        std::lock_guard<std::mutex> lk(mu_);
        cv_.notify_all();
    }

    for (auto& t : threads_) {
        if (t.joinable()) t.join();
    }
    threads_.clear();

    stop_ns_ = now_ns();
    running_.store(false);
}

void EventEngine::submit(const Event& e) {
    {
        std::lock_guard<std::mutex> lk(mu_);
        q_.push(e);
    }
    cv_.notify_one();
}

void EventEngine::worker_loop(int /*worker_id*/) {
    while (true) {
        Event e{};
        {
            std::unique_lock<std::mutex> lk(mu_);
            cv_.wait(lk, [&]() { return stopping_.load() || !q_.empty(); });

            if (stopping_.load() && q_.empty()) {
                return;
            }

            e = q_.top();
            q_.pop();
        }

        // process outside lock
        const std::uint64_t start = now_ns();
        do_work_us(e.work_us);
        const std::uint64_t end = now_ns();

        // latency from enqueue to end of processing
        const std::uint64_t latency = (end >= e.enqueue_ns) ? (end - e.enqueue_ns) : 0;
        processed_.fetch_add(1);
        latency_ns_sum_.fetch_add(latency);

        (void)start;
    }
}

Metrics EventEngine::metrics() const {
    Metrics m;
    m.processed = processed_.load();
    const std::uint64_t sum = latency_ns_sum_.load();
    m.avg_latency_ms = (m.processed == 0) ? 0.0 : ((double)sum / (double)m.processed) / 1e6;

    const std::uint64_t end_ns = stop_ns_ ? stop_ns_ : now_ns();
    const double secs = (end_ns > start_ns_) ? ((double)(end_ns - start_ns_) / 1e9) : 1e-9;
    m.throughput_eps = (double)m.processed / secs;
    return m;
}
