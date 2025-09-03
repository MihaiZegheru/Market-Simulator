#ifndef MARKERT_SERVER_H__
#define MARKERT_SERVER_H__

#include "market/matching_engine/matching_engine.h"

class MarketServer {
public:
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
