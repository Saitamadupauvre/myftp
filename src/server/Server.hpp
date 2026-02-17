#pragma once

#include "../socket/Socket.hpp"
#include "../poll/PollManager.hpp"

constexpr int SUCCESS_STATUS = 0;
constexpr int FAILURE_STATUS = 84;

class Server
{
public:
    Server(int argc, const char *argv[]);

    void run();
    int getExitStatus() const { return _exitCode; }

    void onAccept();

private:
    uint16_t _port;
    std::string _rootPath;

    Socket _listenSocket;
    void initNetwork();

    PollManager _poll;

    int _exitCode = SUCCESS_STATUS;
};
