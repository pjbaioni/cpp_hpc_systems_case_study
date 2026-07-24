#include "student_accounts/thread_pool.hpp"

#include <stdexcept>

namespace student_accounts {

ThreadPool::ThreadPool(std::size_t worker_count)
{
    if (worker_count == 0) {
        throw std::invalid_argument("ThreadPool requires at least one worker");
    }

    workers_.reserve(worker_count);
    for (std::size_t i = 0; i < worker_count; ++i) {
        workers_.emplace_back([this] {
            worker_loop();
        });
    }
}

ThreadPool::~ThreadPool()
{
    wait();
    {
        const std::lock_guard lock(mutex_);
        stopping_ = true;
    }
    condition_.notify_all();
}

void ThreadPool::enqueue(std::function<void()> task)
{
    {
        const std::lock_guard lock(mutex_);
        if (stopping_) {
            throw std::runtime_error("cannot enqueue task after ThreadPool shutdown");
        }
        tasks_.push(std::move(task));
    }
    condition_.notify_one();
}

void ThreadPool::wait()
{
    std::unique_lock lock(mutex_);
    idle_.wait(lock, [this] {
        return tasks_.empty() && active_tasks_ == 0;
    });
}

void ThreadPool::worker_loop()
{
    while (true) {
        std::function<void()> task;
        {
            std::unique_lock lock(mutex_);
            condition_.wait(lock, [this] {
                return stopping_ || !tasks_.empty();
            });

            if (stopping_ && tasks_.empty()) {
                return;
            }

            task = std::move(tasks_.front());
            tasks_.pop();
            ++active_tasks_;
        }

        task();

        {
            const std::lock_guard lock(mutex_);
            --active_tasks_;
            if (tasks_.empty() && active_tasks_ == 0) {
                idle_.notify_all();
            }
        }
    }
}

} // namespace student_accounts
