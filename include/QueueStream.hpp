#pragma once

#include "EventStream.hpp"
#include "ConcurrentQueue.hpp"
#include <memory>

namespace atc {

    class QueueStream : public EventStream {
    private:
        std::shared_ptr<ConcurrentQueue<MarketDataEvent>> queue_;
        std::optional<MarketDataEvent> next_event_;
        bool eof_reached_ = false;

        void fetch_next() {
            if (!next_event_ && !eof_reached_) {
                next_event_ = queue_->pop();
                if (!next_event_) {
                    eof_reached_ = true;
                }
            }
        }

    public:
        explicit QueueStream(std::shared_ptr<ConcurrentQueue<MarketDataEvent>> queue)
            : queue_(std::move(queue)) {}

        bool has_next() override {
            fetch_next();
            return !eof_reached_;
        }

        const MarketDataEvent& peek() const override {
            return *next_event_;
        }

        MarketDataEvent next() override {
            fetch_next();
            MarketDataEvent event = std::move(*next_event_);
            next_event_.reset();
            return event;
        }
    };

} // namespace atc
