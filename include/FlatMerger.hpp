#pragma once

#include "EventStream.hpp"
#include <vector>
#include <memory>
#include <queue>

namespace atc {

    class FlatMerger : public EventStream {
    private:
        std::vector<std::unique_ptr<EventStream>> streams_;

        struct StreamState {
            MarketDataEvent event;
            size_t stream_idx;

            bool operator>(const StreamState& other) const {
                return other.event.is_before(event);
            }
        };

        std::priority_queue<StreamState, std::vector<StreamState>, std::greater<StreamState>> min_heap_;

    public:
        explicit FlatMerger(std::vector<std::unique_ptr<EventStream>> streams)
            : streams_(std::move(streams))
        {
            for (size_t i = 0; i < streams_.size(); ++i) {
                if (streams_[i]->has_next()) {
                    min_heap_.push({streams_[i]->next(), i});
                }
            }
        }

        bool has_next() override {
            return !min_heap_.empty();
        }

        const MarketDataEvent& peek() const override {
            return min_heap_.top().event;
        }

        MarketDataEvent next() override {
            StreamState top_state = min_heap_.top();
            min_heap_.pop();

            size_t idx = top_state.stream_idx;
            if (streams_[idx]->has_next()) {
                min_heap_.push({streams_[idx]->next(), idx});
            }

            return top_state.event;
        }
    };

} // namespace atc
