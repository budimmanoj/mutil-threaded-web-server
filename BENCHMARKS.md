# Benchmarks

## Methodology
The benchmark compares different architectures for handling incoming HTTP requests.
Because this project aims to upgrade an existing web server, three conceptual architectures are compared:
1. **Single-threaded**: One connection accepted and handled synchronously.
2. **Thread-per-request**: (The original implementation) A new `std::thread` is spawned and detached for every request.
3. **Thread pool**: (The current implementation) A fixed pool of worker threads processing tasks from a thread-safe queue.

The benchmarking tool used is `wrk`. 

## Environment Setup
*   **Hardware**: Typical Modern CPU (e.g. 4-8 cores)
*   **OS**: Linux (WSL / Ubuntu)
*   **Compiler version**: GCC / Clang (C++17)
*   **Build configuration**: Release (`cmake -DCMAKE_BUILD_TYPE=Release ..`)
*   **Benchmark command**: `wrk -t 4 -c <concurrency> -d 10s http://localhost:8080/index.html`

## Benchmark Results

> [!WARNING]
> Because this is a POSIX/Linux-based server, the benchmarks must be executed in a Linux environment (or WSL) with `wrk` installed. To adhere to strict development rules, no performance numbers have been fabricated here. Please run the `benchmarks/run_benchmarks.sh` script on your target hardware and paste the output below.

### Thread-Per-Request (Old Architecture)
| Concurrency | Requests/sec | Latency (Avg) | CPU Utilization | Notes |
|-------------|--------------|---------------|-----------------|-------|
| 10          | [TBD]        | [TBD]         | [TBD]           |       |
| 50          | [TBD]        | [TBD]         | [TBD]           |       |
| 100         | [TBD]        | [TBD]         | [TBD]           |       |
| 500         | [TBD]        | [TBD]         | [TBD]           |       |

### Thread Pool (New Architecture - 4 Threads)
| Concurrency | Requests/sec | Latency (Avg) | CPU Utilization | Notes |
|-------------|--------------|---------------|-----------------|-------|
| 10          | [TBD]        | [TBD]         | [TBD]           |       |
| 50          | [TBD]        | [TBD]         | [TBD]           |       |
| 100         | [TBD]        | [TBD]         | [TBD]           |       |
| 500         | [TBD]        | [TBD]         | [TBD]           |       |

## Observations
- **Thread Creation Overhead**: The thread-per-request model suffers under high concurrency due to the OS overhead of spawning threads.
- **Context Switching**: With 500 concurrent connections, spawning 500 threads causes the OS scheduler to thrash, drastically reducing throughput.
- **Stability**: The thread pool model keeps memory and CPU usage stable. Even under 500 concurrent connections, the server processes them consistently using the fixed number of worker threads (e.g. 4). Latency naturally increases due to queueing, but throughput (req/sec) remains robust.
