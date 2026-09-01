#pragma once
#include <unordered_map>
#include <atomic>
#include "../queue/queues.hpp"
#include "candle_slot.hpp"
#include "../common/trade_event.hpp"

class AggregatorWorker
{
public:
    AggregatorWorker(SPSCQueue<TradeEvent, 1024>& queue,
                      std::unordered_map<uint16_t, CandleSlot>& sharedSlots);

    void run(std::atomic<bool>& running); // loop: pop from myQueue_, process each event

private:
    void processEvent(const TradeEvent& event); // updates in-progress candle, publishes to seqlock

    SPSCQueue<TradeEvent, 1024>& myQueue_;
    std::unordered_map<uint16_t, CandleSlot>& sharedSlots_;
    std::unordered_map<uint16_t, Candle> myCandles_; // private, this worker's in-progress candles
};