
#pragma once
#include <cstdint>

struct Candle {
    uint16_t symbolID = 0;
    uint32_t open  = 0;
    uint32_t high  = 0;
    uint32_t low   = 0;
    uint32_t close = 0;
    uint64_t volume = 0;
};