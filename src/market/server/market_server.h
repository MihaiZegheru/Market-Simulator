#ifndef MARKERT_SERVER_H__
#define MARKERT_SERVER_H__

#include "matching_engine.h"

class MarketServer {
public:
    MarketServer() : listenfd_(-1), epollfd_(-1), running_(false) {};
    ~MarketServer();

    void Start(int port);
    void Stop();

private:
    void InitializeSockets(int port);
    void HandleNewConnection();
    void HandleTCPMessage(int client_fd);

private:
    int listenfd_;
    int epollfd_;
    bool running_;
    MatchingEngine matching_engine_;
};

#endif // MARKERT_SERVER_H__
