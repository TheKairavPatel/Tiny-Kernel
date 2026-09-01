#pragma once
#include <cstdint>
#include <vector>
#include <memory>
#include "../queue/queues.hpp"
#include "../common/trade_event.hpp"

class Dispatcher
{
public:
    static constexpr size_t kShardQueueSize = 1024;

    Dispatcher(bool& running, SPSCQueue<TradeEvent, 4096>& ingressQueue, uint8_t numShards);

    void run(); // pop from ingressQueue_, push into shardQueues_[event.shard]

    // Aggregator workers call this once at startup to get a reference to
    // their own shard queue
    SPSCQueue<TradeEvent, kShardQueueSize>& getShardQueue(uint8_t shardID);

    uint8_t numShards() const { return numShards_; }

private:
    bool& running_;
    SPSCQueue<TradeEvent, 4096>& ingressQueue_;
    uint8_t numShards_;

    // one heap-allocated queue per shard; unique_ptr avoids requiring
    // SPSCQueue to be move-constructible, and avoids one giant contiguous
    // allocation for all shards
    std::vector<std::unique_ptr<SPSCQueue<TradeEvent, kShardQueueSize>>> shardQueues_;
};