#include "broadcast.hpp"
#include <sstream>
#include <fstream>
#include <cstdio>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

Broadcast::Broadcast(const std::unordered_map<uint16_t, CandleSlot>& sharedSlots)
    : sharedSlots_(sharedSlots)
{
}

void Broadcast::start(int port)
{
    server_fd_ = socket(AF_INET, SOCK_STREAM, 0);

    int opt = 1;
    setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    bind(server_fd_, (sockaddr*)&addr, sizeof(addr));
    listen(server_fd_, 16);

    fprintf(stderr, "Broadcast: listening on port %d\n", port);

    while (running_)
    {
        int client_fd = accept(server_fd_, nullptr, nullptr);
        if (client_fd < 0)
            continue; // socket was closed during stop(), just check running_ again

        handleRequest(client_fd);
        close(client_fd);
    }
}

void Broadcast::stop()
{
    running_ = false;
    if (server_fd_ >= 0)
        close(server_fd_);
}

void Broadcast::handleRequest(int client_fd)
{
    char buffer[2048] = {0};
    read(client_fd, buffer, sizeof(buffer) - 1);
    std::string request(buffer);

    // only two routes exist, so a plain substring check is enough
    bool isCandlesRequest = request.find("GET /candles") == 0;
    bool isDashboardRequest = request.find("GET / ") == 0 || request.find("GET /dashboard.html") == 0;

    std::string body;
    std::string contentType;
    int status = 200; // ok

    if (isCandlesRequest)
    {
        body = buildCandleJson();
        contentType = "application/json";
    }
    else if (isDashboardRequest)
    {
        if (readDashboardFile("dashboard/dashboard.html", body))
        {
            contentType = "text/html";
        }
        else
        {
            status = 404;
            contentType = "text/plain";
            body = "dashboard.html not found on server";
        }
    }
    else
    {
        status = 404;
        contentType = "text/plain";
        body = "Not found";
    }

    sendResponse(client_fd, status, contentType, body);
}

std::string Broadcast::buildCandleJson() const
{
    std::ostringstream out;
    out << "{";

    bool first = true;
    for (const auto& [symbolID, slot] : sharedSlots_)
    {
        Candle c = readCandle(slot); // seqlock read, fresh every request

        if (!first)
            out << ",";
        first = false;

        out << "\"" << symbolID << "\":{"
            << "\"open\":" << c.open << ","
            << "\"high\":" << c.high << ","
            << "\"low\":" << c.low << ","
            << "\"close\":" << c.close << ","
            << "\"volume\":" << c.volume
            << "}";
    }

    out << "}";
    return out.str();
}

bool Broadcast::readDashboardFile(const std::string& path, std::string& out) const
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
        return false;

    std::ostringstream ss;
    ss << file.rdbuf();
    out = ss.str();
    return true;
}

void Broadcast::sendResponse(int client_fd, int status, const std::string& contentType, const std::string& body)
{
    std::string statusText = (status == 200) ? "OK" : "Not Found";

    std::ostringstream response;
    response << "HTTP/1.1 " << status << " " << statusText << "\r\n"
              << "Content-Type: " << contentType << "\r\n"
              << "Access-Control-Allow-Origin: *\r\n"
              << "Content-Length: " << body.size() << "\r\n"
              << "Connection: close\r\n"
              << "\r\n"
              << body;

    std::string responseStr = response.str();
    write(client_fd, responseStr.c_str(), responseStr.size());
}