#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <thread>
#include <vector>

struct Event {
    std::uint64_t id;
    int priority; // higher is more important
    std::uint64_t enqueue_ns;
    std::uint32_t work_us;
};

struct Metrics {
    std::uint64_t processed = 0;
    double avg_latency_ms = 0.0;
    double throughput_eps = 0.0;
};

class EventEngine {
public:
    explicit EventEngine(int workers);
    ~EventEngine();

    EventEngine(const EventEngine&) = delete;
    EventEngine& operator=(const EventEngine&) = delete;

    void start();
    void stop();

    void submit(const Event& e);

    Metrics metrics() const;

private:
    struct EventCmp {
        bool operator()(const Event& a, const Event& b) const {
            if (a.priority != b.priority) return a.priority < b.priority; // max-heap
            return a.enqueue_ns > b.enqueue_ns; // older first
        }
    };

    void worker_loop(int worker_id);

    int workers_;
    mutable std::mutex mu_;
    std::condition_variable cv_;
    std::priority_queue<Event, std::vector<Event>, EventCmp> q_;

    std::vector<std::thread> threads_;
    std::atomic<bool> running_{false};
    std::atomic<bool> stopping_{false};

    // metrics
    std::atomic<std::uint64_t> processed_{0};
    std::atomic<std::uint64_t> latency_ns_sum_{0};
    std::uint64_t start_ns_ = 0;
    std::uint64_t stop_ns_ = 0;
};
