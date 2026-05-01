#pragma once

#include "EventStream.hpp"
#include "FlatMerger.hpp"
#include <vector>
#include <memory>
#include <stdexcept>

namespace atc {

    class HierarchyMerger : public EventStream {
    private:
        std::unique_ptr<EventStream> root_merger_;

        std::unique_ptr<EventStream> build_tree(std::vector<std::unique_ptr<EventStream>>& streams) {
            if (streams.empty()) {
                throw std::invalid_argument("Cannot build HierarchyMerger with 0 streams");
            }
            if (streams.size() == 1) {
                return std::move(streams[0]);
            }

            std::vector<std::unique_ptr<EventStream>> next_level;

            for (size_t i = 0; i < streams.size(); i += 2) {
                std::vector<std::unique_ptr<EventStream>> pair;

                pair.push_back(std::move(streams[i]));
                if (i + 1 < streams.size()) {
                    pair.push_back(std::move(streams[i+1]));
                }

                next_level.push_back(std::make_unique<FlatMerger>(std::move(pair)));
            }

            return build_tree(next_level);
        }

    public:
        explicit HierarchyMerger(std::vector<std::unique_ptr<EventStream>> streams) {
            root_merger_ = build_tree(streams);
        }

        bool has_next() override {
            return root_merger_->has_next();
        }

        const MarketDataEvent& peek() const override {
            return root_merger_->peek();
        }

        MarketDataEvent next() override {
            return root_merger_->next();
        }
    };

} // namespace atc
