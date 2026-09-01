#include "dispatcher.hpp"
#include <cstdio>

Dispatcher::Dispatcher(bool& running, SPSCQueue<TradeEvent, 4096>& ingressQueue, uint8_t numShards) :
    running_(running),
    ingressQueue_(ingressQueue),
    numShards_(numShards)
{
    shardQueues_.reserve(numShards_);
    for (uint8_t i = 0; i < numShards_; i++)
        shardQueues_.push_back(std::make_unique<SPSCQueue<TradeEvent, kShardQueueSize>>());
}

SPSCQueue<TradeEvent, Dispatcher::kShardQueueSize>& Dispatcher::getShardQueue(uint8_t shardID)
{
    return *shardQueues_.at(shardID);
}

void Dispatcher::run()
{
    while (running_)
    {
        TradeEvent event{};
        if (!ingressQueue_.pop(event))
            continue;

        if (!shardQueues_[event.shard]->push(event))
        {
            fprintf(stderr, "Dispatcher: shard %u queue full, dropping event (symbolID=%u)\n",
                    event.shard, event.symbolID);
            continue;
        }
    }
}