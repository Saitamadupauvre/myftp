#pragma once

#include "../socket/Socket.hpp"

constexpr int SUCCESS_STATUS = 0;
constexpr int FAILURE_STATUS = 84;

class Server
{
public:
    Server(int argc, const char *argv[]);

    void run();
    int getExitStatus() const { return _exitCode; }
private:
    uint16_t _port;
    std::string _rootPath;

    Socket _listenSocket;
    void initNetwork();

    int _exitCode = SUCCESS_STATUS;
};
