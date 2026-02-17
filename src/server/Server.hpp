#pragma once

#include "../socket/Socket.hpp"
#include "../poll/PollManager.hpp"

constexpr int SUCCESS_STATUS = 0;
constexpr int FAILURE_STATUS = 84;

constexpr int MAX_BYTES_RECEIVABLE = 4096;

constexpr std::string_view ESPACE_SEQUENCE = "\r\n";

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

    PollManager _poll;

    struct ClientSession {
        std::string buffer;
        Socket socket;
        std::string path;
    };

    void onAccept();
    void onClientCommand(int fd);
    ClientSession& findClient(int fd);

    void processClientBuffer(ClientSession& client);
    void handleCommand(ClientSession& client, const std::string& line);

    std::vector<ClientSession> _clients;

    int _exitCode = SUCCESS_STATUS;
};
