#include "MarketDataEvent.hpp"
#include "ConcurrentQueue.hpp"
#include "QueueStream.hpp"
#include "JsonFileProducer.hpp"
#include "FlatMerger.hpp"
#include "HierarchyMerger.hpp"

#include <iostream>
#include <vector>
#include <thread>
#include <filesystem>
#include <chrono>
#include <string>

namespace fs = std::filesystem;

void processMarketDataEvent(const atc::MarketDataEvent& event) {
}

int main(int argc, char* argv[]) {
    if (argc < 2 || argc > 3) {
        std::cerr << "Usage: " << argv[0] << " <path_to_folder> [flat|tree]\n";
        return 1;
    }

    std::string folder_path = argv[1];
    std::string mode = (argc == 3) ? argv[2] : "flat";

    std::vector<std::string> file_paths;
    for (const auto& entry : fs::directory_iterator(folder_path)) {
        if (entry.path().extension() == ".json" || entry.path().extension() == ".ndjson") {
            file_paths.push_back(entry.path().string());
        }
    }

    if (file_paths.empty()) {
        std::cerr << "No json/ndjson files found in " << folder_path << "\n";
        return 1;
    }

    std::cout << "Found " << file_paths.size() << " files. Strategy: " << mode << ". Starting threads...\n";

    std::vector<std::unique_ptr<atc::EventStream>> queue_streams;
    std::vector<std::thread> producer_threads;

    for (const auto& path : file_paths) {
        auto queue = std::make_shared<atc::ConcurrentQueue<atc::MarketDataEvent>>(20000);
        atc::JsonFileProducer producer(path, queue);
        producer_threads.emplace_back(std::thread(producer));
        queue_streams.push_back(std::make_unique<atc::QueueStream>(queue));
    }

    std::unique_ptr<atc::EventStream> merger;
    if (mode == "tree") {
        merger = std::make_unique<atc::HierarchyMerger>(std::move(queue_streams));
    } else {
        merger = std::make_unique<atc::FlatMerger>(std::move(queue_streams));
    }

    uint64_t total_messages = 0;
    auto start_time = std::chrono::high_resolution_clock::now();

    std::cout << "[Dispatcher] Started merging data...\n";

    while (merger->has_next()) {
        atc::MarketDataEvent event = merger->next();
        processMarketDataEvent(event);
        total_messages++;
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> diff = end_time - start_time;

    for (auto& t : producer_threads) {
        if (t.joinable()) t.join();
    }

    double seconds = diff.count();
    double throughput = total_messages / seconds;

    std::cout << "\n------ HARD TASK BENCHMARK: " << (mode == "tree" ? "HIERARCHY MERGER" : "FLAT MERGER") << " ------\n";
    std::cout << "Files merged:     " << file_paths.size() << "\n";
    std::cout << "Total messages:   " << total_messages << "\n";
    std::cout << "Wall-clock time:  " << seconds << " seconds\n";
    std::cout << "Throughput:       " << static_cast<uint64_t>(throughput) << " msg/sec\n";
    std::cout << "--- ---\n";

    return 0;
}
