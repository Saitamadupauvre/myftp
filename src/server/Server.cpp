#include "./Server.hpp"

#include "../parser/Parser.hpp"
#include "../socket/Socket.hpp"

#include "../parser/CommandParser.hpp"

#include <iostream>

Server::Server(int argc, const char *argv[]): _commandHandler(_processManager)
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

    auto addr = Socket::makeAddress(_port);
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

    _poll.addSocket(_listenSocket.fd(), POLLIN, [this](int fd){ (void)fd; onAccept(); }, nullptr);

    while (true) {
        _processManager.cleanChildren();
        try {
            _poll.pollLoop(1000);
        } catch (const PollManager::PollException& e) {
            std::cerr << e.what() << "\n";
            continue;
        }
    }
}

void Server::onAccept()
{
    try {
        Socket clientSocket = _listenSocket.accept();

        clientSocket.writeMulti("220 Service ready for new user.", ESPACE_SEQUENCE);

        _poll.addSocket(clientSocket.fd(), POLLIN,
            [this](int fd){
                onClientCommand(fd);
            },
        nullptr);

        _clients.push_back({
            std::move(clientSocket),
            _rootPath,
        });
    } catch (const Socket::SocketException& e) {
        std::cerr << e.what() << "\n";
    }
}

ClientSession& Server::findClient(int fd)
{
    static ClientSession noSession;
    for (auto& client: _clients) {
        if (client.socket.fd() == fd) {
            return client;
        }
    }
    return noSession;
}

void Server::onClientCommand(int fd)
{
    ClientSession& client = findClient(fd);
    if (!client.socket) return;

    try {
        while (true) {
            std::string data = client.socket.read(MAX_BYTES_RECEIVABLE);

            if (data.empty()) {
                return;
            }
            client.buffer += data;
            if (data.size() < MAX_BYTES_RECEIVABLE)
                break;
        }
        processClientBuffer(client);
    } catch (const Socket::SocketException&) {
        std::cerr << "Socket dead\n";
    }
}

void Server::processClientBuffer(ClientSession& client)
{
    size_t pos;

    while ((pos = client.buffer.find(ESPACE_SEQUENCE)) != std::string::npos) {
        std::string line = client.buffer.substr(0, pos);

        client.buffer.erase(0, pos + 2);
        handleCommand(client, line);
    }
}

void Server::handleCommand(ClientSession& client, const std::string& line)
{
    FTPCommand command = CommandParser::parseCommand(line);

    _commandHandler.executeCommand(command, client);
}
