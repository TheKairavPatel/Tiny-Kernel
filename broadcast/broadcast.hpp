#pragma once
#include <string>
#include <unordered_map>
#include "../aggregator/candle_slot.hpp"

class Broadcast
{
public:
    explicit Broadcast(const std::unordered_map<uint16_t, CandleSlot>& sharedSlots);

    void start(int port = 8080); // binds, listens, loops accepting connections
    void stop();

private:
    void handleRequest(int client_fd);                                   // reads request, decides route, sends response
    std::string buildCandleJson() const;                                 // seqlock-reads every symbol, builds JSON body
    bool readDashboardFile(const std::string& path, std::string& out) const; // loads dashboard.html off disk
    void sendResponse(int client_fd, int status, const std::string& contentType, const std::string& body);

    const std::unordered_map<uint16_t, CandleSlot>& sharedSlots_;
    int server_fd_ = -1;
    bool running_ = true;
};