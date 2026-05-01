#pragma once

#include "MarketDataEvent.hpp"

namespace atc {

    class EventStream {
    public:
        virtual ~EventStream() = default;

        virtual bool has_next() = 0;

        virtual const MarketDataEvent& peek() const = 0;

        virtual MarketDataEvent next() = 0;
    };

} // namespace atc
