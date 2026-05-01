#pragma once

#include <queue>
#include <mutex>
#include <condition_variable>
#include <optional>

namespace atc {

    template <typename T>
    class ConcurrentQueue {
    private:
        std::queue<T> queue_;
        std::mutex mutex_;
        std::condition_variable cv_push_;
        std::condition_variable cv_pop_;

        bool finished_ = false;
        const size_t max_size_;

    public:
        explicit ConcurrentQueue(size_t max_size = 10000) : max_size_(max_size) {}

        void push(T item) {
            std::unique_lock<std::mutex> lock(mutex_);
            cv_push_.wait(lock, [this]() { return queue_.size() < max_size_; });

            queue_.push(std::move(item));

            cv_pop_.notify_one();
        }

        std::optional<T> pop() {
            std::unique_lock<std::mutex> lock(mutex_);
            cv_pop_.wait(lock,[this]() { return !queue_.empty() || finished_; });

            if (queue_.empty() && finished_) {
                return std::nullopt;
            }

            T item = std::move(queue_.front());
            queue_.pop();

            cv_push_.notify_one();

            return item;
        }

        void set_finished() {
            std::unique_lock<std::mutex> lock(mutex_);
            finished_ = true;
            cv_pop_.notify_all();
        }
    };

} // namespace atc
