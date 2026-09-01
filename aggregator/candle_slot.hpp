#pragma once
#include <atomic>
#include "../common/candle.hpp"

struct CandleSlot {
    std::atomic<uint64_t> seq{0};
    Candle data{};
};

inline void publishCandle(CandleSlot& slot, const Candle& newCandle) {
    uint64_t s = slot.seq.load(std::memory_order_relaxed);
    slot.seq.store(s + 1, std::memory_order_release); // odd = writing
    slot.data = newCandle;
    slot.seq.store(s + 2, std::memory_order_release);  // even = stable
}

inline Candle readCandle(const CandleSlot& slot) {
    Candle result;
    uint64_t s1, s2;
    do {
        s1 = slot.seq.load(std::memory_order_acquire);
        if (s1 & 1) continue;
        result = slot.data;
        s2 = slot.seq.load(std::memory_order_acquire);
    } while (s1 != s2);
    return result;
}