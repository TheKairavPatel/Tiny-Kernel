#include <thread>
#include <atomic>
#include <csignal>
#include <chrono>
#include <vector>
#include "common/trade_event.hpp"
#include "queue/queues.hpp"
#include "feedserver/feedserver.hpp"
#include "feedreader/feedreader.hpp"
#include "dispatcher/dispatcher.hpp"
#include "aggregator/aggregator_pool.hpp"
#include "broadcast/broadcast.hpp"

bool running = true;
void signalHandler(int) { running = false; }

int main() {
    std::signal(SIGINT, signalHandler);

    const std::string IP = "127.0.0.1";
    const int PORT = 9000;
    constexpr uint8_t NUM_SHARDS = 3;
    std::vector<uint16_t> symbolIds = {0, 1, 2, 3, 4, 5};

    SPSCQueue<TradeEvent, 4096> ingressQueue;

FeedServer feedServer(PORT, IP, running);
std::thread feedServerThread([&]() { feedServer.run(); });

FeedReader feedReader(IP, PORT, running, ingressQueue, NUM_SHARDS);
std::thread feedReaderThread([&]() { feedReader.run(); });

Dispatcher dispatcher(running, ingressQueue, NUM_SHARDS);
std::thread dispatcherThread([&]() { dispatcher.run(); });

AggregatorPool aggregatorPool(dispatcher, symbolIds);
aggregatorPool.start();

Broadcast broadcast(aggregatorPool.getSharedState());
std::thread broadcastThread([&]() { broadcast.start(8080); });

    while (running) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    aggregatorPool.stop();
    if (feedServerThread.joinable()) feedServerThread.join();
    if (feedReaderThread.joinable()) feedReaderThread.join();
    if (dispatcherThread.joinable()) dispatcherThread.join();
    broadcast.stop();
    if (broadcastThread.joinable()) broadcastThread.join();

    return 0;
}