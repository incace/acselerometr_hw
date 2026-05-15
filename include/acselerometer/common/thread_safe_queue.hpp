#pragma once

#include <chrono>
#include <condition_variable>
#include <mutex>
#include <optional>
#include <queue>
#include <stdexcept>

namespace acselerometer {

template <typename T>
class ThreadSafeQueue {
public:
    ThreadSafeQueue()                                    = default;
    ~ThreadSafeQueue()                                   = default;

    ThreadSafeQueue(const ThreadSafeQueue&)              = delete;
    ThreadSafeQueue& operator=(const ThreadSafeQueue&)  = delete;
    ThreadSafeQueue(ThreadSafeQueue&&)                   = delete;
    ThreadSafeQueue& operator=(ThreadSafeQueue&&)        = delete;

    void push(T value) {
        {
            std::unique_lock lock{mutex_};
            if (shutdown_) throw std::runtime_error("ThreadSafeQueue: push on shut-down queue");
            queue_.push(std::move(value));
        }
        cv_.notify_one();
    }

    std::optional<T> pop() {
        std::unique_lock lock{mutex_};
        cv_.wait(lock, [this] { return !queue_.empty() || shutdown_; });
        if (queue_.empty()) return std::nullopt;
        T val = std::move(queue_.front());
        queue_.pop();
        return val;
    }

    std::optional<T> pop_for(std::chrono::milliseconds timeout) {
        std::unique_lock lock{mutex_};
        if (!cv_.wait_for(lock, timeout, [this] { return !queue_.empty() || shutdown_; })) {
            return std::nullopt;
        }
        if (queue_.empty()) return std::nullopt;
        T val = std::move(queue_.front());
        queue_.pop();
        return val;
    }

    void shutdown() {
        {
            std::unique_lock lock{mutex_};
            shutdown_ = true;
        }
        cv_.notify_all();
    }

    bool is_shutdown() const {
        std::unique_lock lock{mutex_};
        return shutdown_;
    }

    std::size_t size() const {
        std::unique_lock lock{mutex_};
        return queue_.size();
    }

private:
    mutable std::mutex      mutex_;
    std::condition_variable cv_;
    std::queue<T>           queue_;
    bool                    shutdown_{false};
};

}
