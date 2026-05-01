#pragma once

#include <cstdint>
#include <iostream>

namespace atc {

    class MarketDataEvent {
    private:
        uint64_t timestamp_;
        uint32_t instrument_id_;
        int64_t price_;
        uint32_t size_;
        uint64_t order_id_;
        char action_;
        char side_;

    public:
        MarketDataEvent(uint64_t ts, uint32_t inst_id, int64_t px, uint32_t sz,
                        uint64_t ord_id, char act, char sd)
            : timestamp_(ts), instrument_id_(inst_id), price_(px),
              size_(sz), order_id_(ord_id), action_(act), side_(sd) {}

        MarketDataEvent() : MarketDataEvent(0, 0, 0, 0, 0, 'N', 'N') {}

        bool is_before(const MarketDataEvent& other) const {
            return timestamp_ < other.timestamp_;
        }

        uint64_t timestamp() const { return timestamp_; }

        void print_to(std::ostream& os) const {
            os << "MarketDataEvent { ts: " << timestamp_
               << ", inst_id: " << instrument_id_
               << ", order_id: " << order_id_
               << ", action: " << action_
               << ", side: " << side_
               << ", price: " << price_
               << ", size: " << size_ << " }";
        }

        friend std::ostream& operator<<(std::ostream& os, const MarketDataEvent& event) {
            event.print_to(os);
            return os;
        }
    };

} // namespace atc
