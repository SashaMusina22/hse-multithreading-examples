#pragma once

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <utility>

template <class T>
class BufferedChannel {
private:
    int capacity_;
    std::deque<T> queue_;
    bool closed_ = false;

    std::mutex mutex_;
    std::condition_variable not_full_;
    std::condition_variable not_empty_;

public:
    explicit BufferedChannel(int size) : capacity_(size) {
        if (capacity_ <= 0) { 
            throw std::invalid_argument("BufferedChannel capacity must be > 0");
        }
    }

    void Send(const T& value) {
        std::unique_lock<std::mutex> lock(mutex_);

        not_full_.wait(lock, [this]() {
            return closed_ || static_cast<int>(queue_.size()) < capacity_; 
        });

        if (closed_) {
            throw std::runtime_error("send on closed channel");
        }

        queue_.push_back(value);
        not_empty_.notify_one();
    }

    std::optional<T> Recv() {
        std::unique_lock<std::mutex> lock(mutex_);

        not_empty_.wait(lock, [this]() {
            return closed_ || !queue_.empty();
        });

        if (queue_.empty()) { 
            return std::nullopt;
        }

        T value = std::move(queue_.front());
        queue_.pop_front();

        not_full_.notify_one();
        return value;
    }

    void Close() {
        std::lock_guard<std::mutex> lock(mutex_);
        closed_ = true;
        not_full_.notify_all();
        not_empty_.notify_all();
    }
};