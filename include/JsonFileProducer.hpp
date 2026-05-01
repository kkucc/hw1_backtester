#pragma once

#include "ConcurrentQueue.hpp"
#include "MarketDataEvent.hpp"
#include <nlohmann/json.hpp>
#include <date/date.h>
#include <fstream>
#include <string>
#include <memory>
#include <sstream>
#include <chrono>

namespace atc {

    class JsonFileProducer {
    private:
        std::string file_path_;
        std::shared_ptr<ConcurrentQueue<MarketDataEvent>> queue_;

        uint64_t parse_timestamp_safe(const nlohmann::json& ts_field) {
            if (ts_field.is_number()) return ts_field.get<uint64_t>();
            if (ts_field.is_string()) {
                std::string ts_str = ts_field.get<std::string>();
                std::stringstream ss{ts_str};
                std::chrono::time_point<std::chrono::system_clock, std::chrono::nanoseconds> tp;
                ss >> date::parse("%Y-%m-%dT%H:%M:%S", tp);
                if (ss.fail()) {
                    std::stringstream ss_z{ts_str.substr(0, ts_str.length() - 1)};
                    ss_z >> date::parse("%Y-%m-%dT%H:%M:%S", tp);
                }
                return tp.time_since_epoch().count();
            }
            return 0;
        }

    public:
        JsonFileProducer(std::string path, std::shared_ptr<ConcurrentQueue<MarketDataEvent>> q)
            : file_path_(std::move(path)), queue_(std::move(q)) {}

        void operator()() {
            std::ifstream file(file_path_);
            if (!file.is_open()) {
                std::cerr << "[Producer] Error opening file: " << file_path_ << "\n";
                queue_->set_finished();
                return;
            }

            std::string line;
            while (std::getline(file, line)) {
                if (line.empty()) continue;

                try {
                    auto j = nlohmann::json::parse(line);

                    char action = 'N';
                    if (j.contains("action") && !j["action"].is_null() && j["action"].is_string()) {
                        std::string a = j["action"].get<std::string>();
                        action = a.empty() ? 'N' : a[0];
                    }
                    if (action == 'N') continue;

                    uint64_t ts = 0;
                    if (j.contains("hd") && j["hd"].contains("ts_event") && !j["hd"]["ts_event"].is_null()) {
                        ts = parse_timestamp_safe(j["hd"]["ts_event"]);
                    } else if (j.contains("ts_recv") && !j["ts_recv"].is_null()) {
                        ts = parse_timestamp_safe(j["ts_recv"]);
                    } else if (j.contains("ts_event") && !j["ts_event"].is_null()) {
                        ts = parse_timestamp_safe(j["ts_event"]);
                    }

                    uint32_t inst_id = (j.contains("instrument_id") && j["instrument_id"].is_number()) ? j["instrument_id"].get<uint32_t>() : 0U;
                    uint64_t ord_id = (j.contains("order_id") && j["order_id"].is_number()) ? j["order_id"].get<uint64_t>() : 0ULL;

                    int64_t price = 9223372036854775807LL; // UNDEF_PRICE
                    if (j.contains("price") && !j["price"].is_null() && j["price"].is_number()) {
                        price = j["price"].is_number_float() ?
                                static_cast<int64_t>(j["price"].get<double>() * 1e9) :
                                j["price"].get<int64_t>();
                    }

                    uint32_t size = (j.contains("size") && !j["size"].is_null() && j["size"].is_number()) ? j["size"].get<uint32_t>() : 0U;

                    char side = 'N';
                    if (j.contains("side") && !j["side"].is_null() && j["side"].is_string()) {
                        std::string s = j["side"].get<std::string>();
                        side = s.empty() ? 'N' : s[0];
                    }

                    MarketDataEvent event(ts, inst_id, price, size, ord_id, action, side);
                    queue_->push(event);

                } catch (...) {
                    continue;
                }
            }

            queue_->set_finished();
        }
    };

} // namespace atc
