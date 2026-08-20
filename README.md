# High-Performance Multithreaded HTTP Server

A robust, high-performance C++ multithreaded web server that serves static files using **POSIX sockets** and **C++ threads**.

This repository was significantly upgraded from a basic thread-per-connection architecture to a **Thread Pool** model with a thread-safe task queue.

---

## Features

- **TCP Socket Server:** Native POSIX implementation using `socket`, `bind`, `listen`, `accept`, and `poll`.
- **HTTP/1.1 Parsing:** Robust `HttpRequest` parser and `HttpResponse` serializer.
- **Thread Pool:** Fixed number of worker threads to avoid resource exhaustion and context-switching overhead.
- **Thread-Safe Task Queue:** Connection dispatching using `std::mutex` and `std::condition_variable`.
- **Keep-Alive Support:** Reuses TCP connections for multiple HTTP requests with timeouts to maximize throughput.
- **Static File Serving:** Configurable document root with safety checks preventing directory traversal (`../`).
- **Graceful Shutdown:** Intercepts `SIGINT` (Ctrl+C) to stop accepting connections, drain active tasks, and gracefully exit.
- **Logging:** Thread-safe basic request logging for access tracking and performance analysis.
- **Benchmarking:** Tools provided to measure concurrency capabilities via `wrk`.

---

## Architecture

The server employs a producer-consumer architecture.
1. The **main thread** accepts incoming connections and pushes the client sockets into a synchronized task queue.
2. The **worker threads** (pre-allocated at startup) wait on the queue and dequeue sockets to process.
3. For each connection, the thread parses the HTTP request, handles keep-alive persistence, reads required static files, and sends a standard `HTTP/1.1` response back.
4. When `SIGINT` is received, the main thread safely stops the `accept` loop and wakes up workers to join and terminate safely.

For more details, see [ARCHITECTURE.md](./ARCHITECTURE.md).

---

## Build Instructions

### Prerequisites
- Linux / macOS (or WSL on Windows)
- `g++` or `clang++` (C++17)
- `CMake` (3.14+)

### Build Steps

```bash
mkdir build
cd build
cmake ..
make
```

---

## Usage

```bash
./http_server --port 8080 --root ../public --threads 4
```

Example output:
```text
[2026-08-19 12:00:00] [INFO] Server running on http://localhost:8080
[2026-08-19 12:00:10] 127.0.0.1 GET /index.html 200 450B 1.2ms
```

---

## Testing

The project uses GoogleTest to verify the HTTP Parser and Thread Pool functionality.
From the `build/` directory, run:

```bash
ctest --output-on-failure
# Or run the binary directly:
./server_tests
```

---

## Benchmarking

A benchmarking script is provided to compare different concurrency levels using `wrk`.

```bash
cd benchmarks
./run_benchmarks.sh
```

Please run this on your target machine and update [BENCHMARKS.md](./BENCHMARKS.md) with your real hardware metrics.

---

## Design Decisions

- **Why a Thread Pool?** Creating a `std::thread` per request is highly inefficient due to OS-level thread creation overhead and memory constraints. A thread pool solves this by pre-allocating threads and recycling them for incoming work.
- **Why Condition Variables?** Used to make worker threads sleep efficiently (without busy-waiting) when there is no work in the task queue, and to quickly wake them when tasks arrive or during shutdown.
- **How Graceful Shutdown Works?** The main thread traps `SIGINT`, sets an atomic `isRunning` flag to false, and breaks out of a `poll`-driven accept loop. It then signals the condition variable to awaken all sleeping threads so they can exit.
- **How Keep-Alive Works?** Worker threads use `SO_RCVTIMEO` to read requests in a loop up to a max request limit (e.g., 100). If the connection sends `Connection: close` or the timeout expires, the socket is cleanly closed.
- **Malformed Requests:** Parsed safely without crashing. Incomplete or invalid methods/headers return an immediate HTTP 400 Bad Request. Directory traversal attempts (`../`) return HTTP 403 Forbidden.
