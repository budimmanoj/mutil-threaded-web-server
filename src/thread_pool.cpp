#include "../include/thread_pool.hpp"

ThreadPool::ThreadPool(size_t threadCount) : stopping(false) {
    for (size_t i = 0; i < threadCount; ++i) {
        workers.emplace_back(&ThreadPool::workerLoop, this);
    }
}

ThreadPool::~ThreadPool() {
    shutdown();
}

void ThreadPool::enqueue(std::function<void()> task) {
    {
        std::lock_guard<std::mutex> lock(queueMutex);
        if (stopping) {
            return; // Do not accept new tasks if shutting down
        }
        tasks.push(std::move(task));
    }
    condition.notify_one();
}

void ThreadPool::shutdown() {
    if (stopping.exchange(true)) {
        return; // Already shutting down
    }
    
    // Wake up all threads so they can exit
    condition.notify_all();
    
    for (std::thread& worker : workers) {
        if (worker.joinable()) {
            worker.join();
        }
    }
}

void ThreadPool::workerLoop() {
    while (true) {
        std::function<void()> task;
        
        {
            std::unique_lock<std::mutex> lock(queueMutex);
            
            condition.wait(lock, [this] {
                return stopping || !tasks.empty();
            });
            
            // If shutting down and no more tasks, exit thread
            if (stopping && tasks.empty()) {
                return;
            }
            
            // Pop task
            task = std::move(tasks.front());
            tasks.pop();
        }
        
        // Execute task outside the lock
        task();
    }
}
