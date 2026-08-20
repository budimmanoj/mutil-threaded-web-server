# Architecture

## Current Implementation
The current web server uses a **thread-per-connection** model. 
1. **Socket Creation & Binding**: A POSIX TCP socket is created and bound to a specified port (default 8080).
2. **Listen & Accept Flow**: The server enters an infinite `while (true)` loop, calling `accept()`.
3. **Threading Model**: For each accepted connection, a new `std::thread` is spawned and detached (`std::thread(...).detach()`).
4. **Client Connection & Request Handling**: The worker thread reads up to 4095 bytes from the socket. It parses the request using `std::istringstream` to extract the HTTP method and path. 
5. **File Serving & Response Generation**: The requested path is mapped to the `public/` directory. The entire file is read into memory and returned with a basic `HTTP/1.1 200 OK` header, or a `404 Not Found` if the file doesn't exist.
6. **Error Handling**: Basic `perror` on socket creation/bind/listen. It lacks robust request validation and graceful error responses.
7. **Build System**: A simple `Makefile` compiles `src/main.cpp` and `src/server.cpp` into `bin/webserver`.

### Issues with Current Architecture:
- Spawning a new thread for every connection is inefficient and vulnerable to resource exhaustion.
- No keep-alive support; connections are closed immediately.
- The HTTP parser is fragile and can easily fail on malformed requests.
- No graceful shutdown; the server loop runs infinitely and cannot be safely stopped.
- Missing configuration options, robust logging, and a modern build system (CMake).

---

## Proposed Upgraded Architecture
The upgraded server will use a **High-Performance Thread Pool** with a **Thread-Safe Task Queue**.

```text
                    Client
                      |
                      v
                TCP Listening Socket
                      |
                      v
                   accept()
                      |
                      v
              Thread-Safe Task Queue
                      |
          +-----------+-----------+
          |           |           |
          v           v           v
       Worker 1    Worker 2    Worker N
          |           |           |
          +-----------+-----------+
                      |
                      v
               HTTP Request Parser
                      |
                      v
               Request Handler
                 /           \
                /             \
        Static File         Error
          Handler           Handler
                \             /
                 \           /
                      v
               HTTP Response
                      |
                      v
                    Client
```

### Key Components:
1. **Thread Pool**: A configurable number of worker threads created at startup that continuously wait for tasks on a thread-safe queue using `std::mutex` and `std::condition_variable`.
2. **Connection Queue**: The main thread accepts sockets and enqueues them. Worker threads dequeue sockets and process them.
3. **HTTP Parser & Response Generation**: Robust structures (`HttpRequest` and `HttpResponse`) to parse methods, headers, and generate compliant HTTP/1.1 responses (including `Content-Length`, `Content-Type`, and `Connection`).
4. **Keep-Alive**: Support for persistent connections with a timeout and max request limit.
5. **Graceful Shutdown**: Intercepting `SIGINT` to safely drain the queue, finish active requests, and join worker threads.
6. **Configuration & Logging**: Command-line arguments for port, threads, etc. Thread-safe logging for each request.
7. **Build System**: CMake replacing the Makefile, with support for GoogleTest.
