#include "engine.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>

static std::uint64_t now_ns() {
    return (std::uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

struct Args {
    int workers = 4;
    int events = 20000;
    int prio_max = 9;
    int work_us_min = 50;
    int work_us_max = 400;
};

static Args parse(int argc, char** argv) {
    Args a;
    for (int i = 1; i < argc; i++) {
        std::string s = argv[i];
        if (s == "--help") {
            std::printf("Usage: event_engine [--workers N] [--events N] [--prio-max N] [--work-us-min N] [--work-us-max N]\n");
            std::exit(0);
        }
        if (s == "--workers" && i + 1 < argc) a.workers = std::atoi(argv[++i]);
        else if (s == "--events" && i + 1 < argc) a.events = std::atoi(argv[++i]);
        else if (s == "--prio-max" && i + 1 < argc) a.prio_max = std::atoi(argv[++i]);
        else if (s == "--work-us-min" && i + 1 < argc) a.work_us_min = std::atoi(argv[++i]);
        else if (s == "--work-us-max" && i + 1 < argc) a.work_us_max = std::atoi(argv[++i]);
    }
    if (a.workers <= 0) a.workers = 1;
    if (a.events < 0) a.events = 0;
    if (a.prio_max < 0) a.prio_max = 0;
    if (a.work_us_min < 0) a.work_us_min = 0;
    if (a.work_us_max < a.work_us_min) a.work_us_max = a.work_us_min;
    return a;
}

int main(int argc, char** argv) {
    Args args = parse(argc, argv);

    EventEngine engine(args.workers);
    engine.start();

    std::mt19937 rng(42);
    std::uniform_int_distribution<int> prio_dist(0, args.prio_max);
    std::uniform_int_distribution<int> work_dist(args.work_us_min, args.work_us_max);

    for (int i = 0; i < args.events; i++) {
        Event e;
        e.id = (std::uint64_t)i + 1;
        e.priority = prio_dist(rng);
        e.enqueue_ns = now_ns();
        e.work_us = (std::uint32_t)work_dist(rng);
        engine.submit(e);
    }

    // Wait until queue drains (simple: spin until processed matches)
    while (engine.metrics().processed < (std::uint64_t)args.events) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    engine.stop();

    Metrics m = engine.metrics();
    std::printf("processed=%llu\n", (unsigned long long)m.processed);
    std::printf("avg_latency_ms=%.3f\n", m.avg_latency_ms);
    std::printf("throughput_eps=%.0f\n", m.throughput_eps);

    return 0;
}
