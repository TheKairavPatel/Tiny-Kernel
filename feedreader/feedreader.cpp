#include "feedreader.hpp"
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <cstring>
#include <cstdio>
#include <chrono>
#include <algorithm>
#include "../common/trade_event.hpp"

FeedReader::FeedReader(std::string serverIP, int serverPort, bool& running,
                        SPSCQueue<TradeEvent, 4096>& ingressQueue, uint8_t numShards) :
    serverIP_(serverIP),
    serverPort_(serverPort),
    running_(running),
    ingressQueue_(ingressQueue),
    numShards_(numShards),
    server_fd_(-1)
    {}

bool FeedReader::connectToServer()
{
    server_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd_ < 0) {
        perror("socket failed");
        return false;
    }

    sockaddr_in serv_addr {};
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(serverPort_);
    if (inet_pton(AF_INET, serverIP_.c_str(), &serv_addr.sin_addr) <= 0) {
        perror("inet_pton failed");
        return false;
    }
    if (connect(server_fd_, (sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("connect failed");
        return false;
    }

    return true;
}

uint16_t FeedReader::readRawMsg(char* buffer, size_t bufferCap)
{
    // Phase 1: read the 2-byte length prefix directly into buffer[0..1]
    int bytesRead = 0;
    while (bytesRead < 2)
    {
        int readRes = read(server_fd_, buffer + bytesRead, 2 - bytesRead);
        if (readRes <= 0)
        {
            perror("read failed or connection closed");
            return 0; // return 0 on error
        }
        bytesRead += readRes;
    }

    uint16_t msgLength;
    std::memcpy(&msgLength, buffer, 2);

    if (msgLength > bufferCap)
    {
        fprintf(stderr, "FeedReader: msgLength %u exceeds buffer capacity %zu\n",
                msgLength, bufferCap);
        return 0;
    }

    // Phase 2: read the remaining msgLength-2 bytes into buffer[2..msgLength)
    while (bytesRead < msgLength)
    {
        int readRes = read(server_fd_, buffer + bytesRead,
                            std::min(bufferCap - bytesRead,
                                     static_cast<size_t>(msgLength - bytesRead)));
        if (readRes <= 0)
        {
            perror("read failed or connection closed");
            return 0; // return 0 on error
        }
        bytesRead += readRes;
    }

    return msgLength;
}

void FeedReader::handleStockDirectory(char* data, uint16_t length)
{
    StockDirectoryMsg msg{};
    std::memcpy(&msg, data, length);

    uint16_t symbolID = static_cast<uint16_t>(tickerToSymbolId_.size());
    if (symbolID >= kMaxSymbols)
    {
        fprintf(stderr, "FeedReader: symbol count exceeds kMaxSymbols=%zu, dropping tickerID=%u\n",
                kMaxSymbols, msg.tickerID);
        return;
    }

    tickerToSymbolId_[msg.tickerID] = symbolID;
    symbolNames_[symbolID] = msg.symbol;
}

void FeedReader::handleOrderEvent(char* data, uint16_t length)
{
    OrderMsg msg{};
    std::memcpy(&msg, data, length);

    auto it = tickerToSymbolId_.find(msg.tickerID);
    if (it == tickerToSymbolId_.end())
    {
        fprintf(stderr, "FeedReader: unknown tickerID=%u, dropping\n", msg.tickerID);
        return;
    }

    TradeEvent event{};
    event.symbolID = it->second;
    event.price = msg.price;
    event.qty = msg.qty;
    event.msgType = msg.msgType;
    event.shard = static_cast<uint8_t>(event.symbolID % numShards_);
    event.timestampNs = std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::high_resolution_clock::now().time_since_epoch()).count();

    if (!ingressQueue_.push(event))
        fprintf(stderr, "FeedReader: ingress queue full, dropping event\n");
}

void FeedReader::run()
{
    if (!connectToServer())
    {
        running_ = false;
        return;
    }

    // Main loop: read messages from the server and dispatch them
    while (running_)
    {
        char buffer[sizeof(OrderMsg)];
        uint16_t len = readRawMsg(buffer, sizeof(buffer));
        if (len == 0)
        {
            printf("FeedReader: connection closed by peer\n");
            break;
        }

        char msgType = buffer[len - 1]; // msgType is always the last byte

        if (msgType == 'R')
            handleStockDirectory(buffer, len);
        else
            handleOrderEvent(buffer, len);
    }

    close(server_fd_);
}