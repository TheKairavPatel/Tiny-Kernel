#include "aggregator_pool.hpp"

AggregatorPool::AggregatorPool(Dispatcher& dispatcher, const std::vector<uint16_t>& symbolIds)
    : running_(false)
{
    for (uint16_t id : symbolIds)
        sharedSlots_[id]; // default-construct each slot

    for (uint8_t i = 0; i < dispatcher.numShards(); ++i)
    {
        workers_.emplace_back(dispatcher.getShardQueue(i), sharedSlots_); // need emplace due to non-copyable SPSCQueue
    }
}

void AggregatorPool::start()
{
    running_ = true;
    for (auto& worker : workers_)
    {
        threads_.emplace_back([&worker, this]() { worker.run(running_); });
    }
}

void AggregatorPool::stop()
{
    running_ = false;
    for (auto& t : threads_)
    {
        if (t.joinable())
            t.join();
    }
}