#pragma once
#include <cstdint>


struct TradeEvent
{
    uint16_t symbolID;     // dense ID (0..N-1), assigned by FeedReader as 'R' messages arrive
    uint32_t price;        // cents, same as OrderMsg::price
    uint16_t qty;
    char     msgType;      // 'A' / 'U' / 'E'
    uint8_t  shard;        // precomputed: symbolID % numShards, for Dispatcher to route on
    uint64_t timestampNs;  // stamped on receipt
};