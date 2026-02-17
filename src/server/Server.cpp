#include "./Server.hpp"

#include "../parser/Parser.hpp"

#include <iostream>

Server::Server(int argc, const char *argv[])
{
    Parser parser(argc, argv);

    try {
        Parser::ParseData data = parser.parse();
        _port = data.port;
        _rootPath = std::move(data.rootPath);

    } catch (const Parser::ParseException& e) {
        std::cerr << e.what() << "\n";
        _exitCode = FAILURE_STATUS;
        return;
    }
}

void Server::initNetwork()
{
    _listenSocket = Socket(AF_INET, SOCK_STREAM);
    _listenSocket.setReuseAddr();

    auto addr = _listenSocket.makeAddress(_port);
    _listenSocket.bind(addr);
    _listenSocket.listen();
}

void Server::run()
{
    if (_exitCode != SUCCESS_STATUS) return;

    try {
        initNetwork();
    } catch (const Socket::SocketException& e) {
        std::cerr << e.what() << "\n";
        _exitCode = FAILURE_STATUS;
        return;
    }

    
    while (true) {

    }
}
