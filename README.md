# Multithreaded Event Processing Engine (C++)

An event-driven engine where events are queued, prioritized, and processed concurrently by a worker thread pool.

## What it demonstrates

- Priority event queue design
- Thread pool + worker coordination
- Synchronization (mutex + condition variable)
- Throughput and latency metrics
- Graceful shutdown

## Build & Run

```bash
cmake -S . -B build
cmake --build build -j

# Example: 4 workers, 20000 events, priorities 0..9
./build/event_engine --workers 4 --events 20000 --prio-max 9
```

## Notes

- This is a simulator: event handlers do synthetic work (sleep/busy loop) to model processing time.
- Metrics include average latency and events/sec.
