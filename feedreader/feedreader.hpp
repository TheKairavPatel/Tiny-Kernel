#pragma once
#include <string>
#include <cstdint>
#include <unordered_map>
#include <array>
#include "../queue/queues.hpp"
#include "../feedserver/feedserver.hpp" // OrderMsg, StockDirectoryMsg
#include "../common/trade_event.hpp" // TradeEvent

// TradeEvent is the pipeline-internal representation FeedReader produces.
// Dispatcher/Aggregator consume this, not the raw OrderMsg wire struct.

class FeedReader
{
public:
    FeedReader(std::string serverIP, int serverPort, bool& running,
               SPSCQueue<TradeEvent, 4096>& ingressQueue, uint8_t numShards);

    void run(); // connect, then loop reading StockDirectory + OrderMsgs off the wire

private:
    static constexpr size_t kMaxSymbols = 6;

    // connection info
    int server_fd_;
    std::string serverIP_;
    int serverPort_;

    // control
    bool& running_;

    // where finished events go
    SPSCQueue<TradeEvent, 4096>& ingressQueue_;

    // number of Dispatcher shards 
    uint8_t numShards_;

    // tickerID -> our dense symbolID, populated as StockDirectoryMsg ('R') messages arrive 
    std::unordered_map<uint16_t, uint16_t> tickerToSymbolId_;

    std::array<std::string, kMaxSymbols> symbolNames_;

    bool connectToServer();                                   // opens server_fd_, connects to serverIP_:serverPort_
    void handleStockDirectory(char* data, uint16_t length);    // fills tickerToSymbolId_ / symbolNames_
    void handleOrderEvent(char* data, uint16_t length);        // resolves symbolID, converts to TradeEvent, pushes to ingressQueue_
    uint16_t readRawMsg(char* buffer, size_t bufferCap);       // reads one length-prefixed message off the socket
};