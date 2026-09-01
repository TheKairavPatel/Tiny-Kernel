#pragma once
#include <vector>
#include <thread>
#include <atomic>
#include <unordered_map>
#include "aggregator_worker.hpp"
#include "../dispatcher/dispatcher.hpp"

class AggregatorPool
{
public:
    AggregatorPool(Dispatcher& dispatcher, const std::vector<uint16_t>& symbolIds);

    void start(); // spawns one thread per worker
    void stop();  // signals workers to exit, joins all threads

    const std::unordered_map<uint16_t, CandleSlot>& getSharedState() const { return sharedSlots_; }

private:
    std::atomic<bool> running_;
    std::unordered_map<uint16_t, CandleSlot> sharedSlots_;
    std::vector<AggregatorWorker> workers_;
    std::vector<std::thread> threads_;
};