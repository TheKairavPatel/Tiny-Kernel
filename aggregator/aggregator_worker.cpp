#include "aggregator_worker.hpp"
#include <algorithm>

AggregatorWorker::AggregatorWorker(SPSCQueue<TradeEvent, 1024>& queue,
                                    std::unordered_map<uint16_t, CandleSlot>& sharedSlots)
    : myQueue_(queue), sharedSlots_(sharedSlots)
{
}

void AggregatorWorker::run(std::atomic<bool>& running)
{
    while (running.load(std::memory_order_relaxed))
    {
        TradeEvent event;
        if (myQueue_.pop(event))
        {
            processEvent(event);
        }
    }
}

void AggregatorWorker::processEvent(const TradeEvent& event)
{
    if (event.msgType != 'E') // Future implentation can build order book
        return; // only executed orders move candles ignore 'A'/'U'

    Candle& c = myCandles_[event.symbolID];

    if (c.volume == 0)
    {
        c.open = event.price;
        c.high = event.price;
        c.low  = event.price;
    }
    else
    {
        c.high = std::max(c.high, event.price);
        c.low  = std::min(c.low, event.price);
    }

    c.close = event.price;
    c.volume += event.qty;
    c.symbolID = event.symbolID;

    publishCandle(sharedSlots_.at(event.symbolID), c);
}