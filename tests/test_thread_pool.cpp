#include <gtest/gtest.h>
#include "../include/thread_pool.hpp"
#include <atomic>
#include <chrono>

TEST(ThreadPoolTest, EnqueueTasks) {
    ThreadPool pool(4);
    std::atomic<int> counter{0};
    
    for (int i = 0; i < 100; ++i) {
        pool.enqueue([&counter] {
            counter++;
        });
    }
    
    // Give some time for threads to process tasks
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    EXPECT_EQ(counter.load(), 100);
}

TEST(ThreadPoolTest, ShutdownWhileWaiting) {
    ThreadPool pool(2);
    // Destructor of ThreadPool calls shutdown()
    // It should complete instantly without deadlocks
}
