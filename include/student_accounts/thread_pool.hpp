#pragma once

#include <condition_variable>
#include <cstddef>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

namespace student_accounts {

/**
 * @brief Minimal RAII thread pool for bounded parallel work.
 *
 * The destructor waits for queued work to finish and then lets std::jthread
 * join the workers automatically.
 */
class ThreadPool {
public:
    /**
     * @brief Start a fixed number of worker threads.
     */
    explicit ThreadPool(std::size_t worker_count);

    /**
     * @brief Wait for queued work to finish and stop the workers.
     */
    ~ThreadPool();

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;
    ThreadPool(ThreadPool&&) = delete;
    ThreadPool& operator=(ThreadPool&&) = delete;

    /**
     * @brief Queue one unit of work for execution by a worker.
     */
    void enqueue(std::function<void()> task);

    /**
     * @brief Block until all queued and active tasks have completed.
     */
    void wait();

private:
    void worker_loop();

    std::vector<std::jthread> workers_;
    std::queue<std::function<void()>> tasks_;
    std::mutex mutex_;
    std::condition_variable condition_;
    std::condition_variable idle_;
    std::size_t active_tasks_ = 0;
    bool stopping_ = false;
};

} // namespace student_accounts
