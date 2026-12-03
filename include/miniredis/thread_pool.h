#pragma once

/// @file
/// @brief Fixed-size thread pool.

#include <condition_variable>
#include <cstddef>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

namespace miniredis {

/// @brief Fixed-size pool of worker threads running queued tasks in FIFO order.
///
/// Tasks must not throw.
class ThreadPool {
public:
    /// @brief Starts the workers.
    /// @param threads Number of worker threads.
    /// @throws std::system_error if a thread cannot be started.
    explicit ThreadPool(std::size_t threads);

    /// Runs all queued tasks, then joins the workers.
    ~ThreadPool();

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    /// @brief Queues a task.
    /// @param task Function to run on a worker thread.
    void submit(std::function<void()> task);

private:
    /// Runs queued tasks until the pool stops and the queue is empty.
    void workerLoop();

    /// Tells the workers to stop and waits for them.
    void joinAll();

    /// Worker threads.
    std::vector<std::thread> workers_;

    /// Guards tasks_ and stopping_.
    std::mutex mutex_;

    /// Signals new tasks and shutdown.
    std::condition_variable wakeup_;

    /// Tasks waiting for a worker.
    std::queue<std::function<void()>> tasks_;

    /// Set when the workers should finish.
    bool stopping_ = false;
};

}  // namespace miniredis
