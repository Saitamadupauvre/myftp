#include "./CommandHandler.hpp"

#include <iostream>

void CommandHandler::executeCommand(const FTPCommand& command, ClientSession& client)
{
    auto it = getCmdMap().find(command.type);
    if (it == getCmdMap().end()) return;

    it->second(client, command.args);
}

const std::unordered_map<FTPCommandType, CommandHandler::CmdFn>& CommandHandler::getCmdMap()
{
    static const std::unordered_map<FTPCommandType, CommandHandler::CmdFn> cmdMap = {
        { FTPCommandType::USER, [this](ClientSession& client, const std::vector<std::string>& args){ executeUser(client, args); } },
        { FTPCommandType::PASS, [this](ClientSession& client, const std::vector<std::string>& args){ executePassword(client, args); } },
        { FTPCommandType::SYST, [this](ClientSession& client, const std::vector<std::string>& args){ executeSyst(client, args); } },
        { FTPCommandType::CWD, [this](ClientSession& client, const std::vector<std::string>& args){ executeCwd(client, args); } },
        { FTPCommandType::CDUP, [this](ClientSession& client, const std::vector<std::string>& args){ executeCdup(client, args); } },
        { FTPCommandType::QUIT, [this](ClientSession& client, const std::vector<std::string>& args){ executeQuit(client, args); } },
        { FTPCommandType::PORT, [this](ClientSession& client, const std::vector<std::string>& args){ executePort(client, args); } },
        { FTPCommandType::PASV, [this](ClientSession& client, const std::vector<std::string>& args){ executePasv(client, args); } },
    };

    return cmdMap;
}

void CommandHandler::executeUser(ClientSession& client, const std::vector<std::string>& args)
{
    if (args.empty()) {
        client.socket.writeMulti("530 Missing username", ESPACE_SEQUENCE);
        return;
    }

    if (args.size() > 1) {
        client.socket.writeMulti("530 Too many arguments", ESPACE_SEQUENCE);
        return;
    }

    const std::string& username = args[0];

    if (username != ANONYMOUS_USER) {
        client.socket.writeMulti("530 Only anonymous login allowed", ESPACE_SEQUENCE);
        return;
    }
    client.username = username;
    client.authState = AuthState::WAIT_PASS;
    client.socket.writeMulti("331 User name okay, need password.", ESPACE_SEQUENCE);
}

void CommandHandler::executePassword(ClientSession& client, const std::vector<std::string>& args)
{
    if (client.authState != AuthState::WAIT_PASS) {
        client.socket.writeMulti("503 Bad sequence of commands", ESPACE_SEQUENCE);
        return;
    }

    const std::string password = args.empty() ? "" : args[0];

    if (client.username != ANONYMOUS_USER || !password.empty()) {
        client.authState = AuthState::NOT_AUTHENTICATED;
        client.username.clear();
        client.socket.writeMulti("530 Login incorrect.", ESPACE_SEQUENCE);
        return;
    }

    client.authState = AuthState::AUTHENTICATED;
    client.socket.writeMulti("230 User logged in, proceed.", ESPACE_SEQUENCE);
}

void CommandHandler::executeSyst(ClientSession& client, const std::vector<std::string>& args)
{
    if (!args.empty()) {
        client.socket.writeMulti("501 Syntax error in parameters or arguments.", ESPACE_SEQUENCE);
        return;
    }

    client.socket.writeMulti("215 UNIX Type: L8", ESPACE_SEQUENCE);
}

void CommandHandler::executeQuit(ClientSession& client, const std::vector<std::string>& args)
{
    if (!args.empty()) {
        client.socket.writeMulti("501 Syntax error in parameters or arguments.", ESPACE_SEQUENCE);
        return;
    }

    client.socket.writeMulti("221 Service closing control connection.", ESPACE_SEQUENCE);
}

void CommandHandler::executeCwd(ClientSession& client, const std::vector<std::string>& args)
{
    if (args.size() != 1) {
        client.socket.writeMulti("501 Syntax error in parameters or arguments.", ESPACE_SEQUENCE);
        return;
    }

    const std::string& requestedPath = args[0];

    std::filesystem::path newPath = std::filesystem::weakly_canonical(
        std::filesystem::path(client.path.getPath()) / requestedPath
    );

    if (newPath.string().find(client.path.getRoot()) != 0 || !std::filesystem::exists(newPath) || !std::filesystem::is_directory(newPath)) {
        client.socket.writeMulti("550 Requested action not taken.", ESPACE_SEQUENCE);
        return;
    }

    client.path.setPath(newPath.string());
    client.socket.writeMulti("250 Requested file action okay, completed.", ESPACE_SEQUENCE);
}

void CommandHandler::executeCdup(ClientSession& client, const std::vector<std::string>& args)
{
    if (!args.empty()) {
        client.socket.writeMulti("501 Syntax error in parameters or arguments.", ESPACE_SEQUENCE);
        return;
    }

    std::filesystem::path parentPath = std::filesystem::weakly_canonical(std::filesystem::path(client.path.getPath()) / "..");

    if (parentPath.string().find(client.path.getRoot()) != 0) {
        client.socket.writeMulti("550 Requested action not taken.", ESPACE_SEQUENCE);
        return;
    }

    client.path.setPath(parentPath.string());
    client.socket.writeMulti("200 Directory changed to parent.", ESPACE_SEQUENCE);
}

void CommandHandler::executePort(ClientSession& client, const std::vector<std::string>& args)
{
    if (args.size() != 1) {
        client.socket.writeMulti("501 Syntax error in parameters or arguments.", ESPACE_SEQUENCE);
        return;
    }

    std::stringstream ss(args[0]);
    std::string token;
    std::vector<int> values;

    while (std::getline(ss, token, ',')) {
        if (token.empty())
            return client.socket.writeMulti("501 Syntax error in parameters or arguments.", ESPACE_SEQUENCE);

        try {
            int v = std::stoi(token);
            if (v < 0 || v > 255)
                throw std::out_of_range("range");
            values.push_back(v);
        } catch (...) {
            client.socket.writeMulti("501 Syntax error in parameters or arguments.", ESPACE_SEQUENCE);
            return;
        }
    }

    if (values.size() != 6) {
        client.socket.writeMulti("501 Syntax error in parameters or arguments.", ESPACE_SEQUENCE);
        return;
    }

    std::string ip =
        std::to_string(values[0]) + "." +
        std::to_string(values[1]) + "." +
        std::to_string(values[2]) + "." +
        std::to_string(values[3]);

    uint16_t port = static_cast<uint16_t>(values[4] * 256 + values[5]);

    client.activeAddr = Socket::makeAddress(port, &ip);
    client.dataMode = DataMode::ACTIVE;
    client.passiveListenSocket.close();

    client.socket.writeMulti("200 Command okay.", ESPACE_SEQUENCE);
}

void CommandHandler::executePasv(ClientSession& client, const std::vector<std::string>& args)
{
    if (!args.empty()) {
        client.socket.writeMulti("501 Syntax error in parameters or arguments.", ESPACE_SEQUENCE);
        return;
    }

    try {
        client.passiveListenSocket.close();

        client.passiveListenSocket = Socket(AF_INET, SOCK_STREAM);
        client.passiveListenSocket.setReuseAddr();

        sockaddr_in addr = Socket::makeAddress(0, nullptr);
        client.passiveListenSocket.bind(addr);
        client.passiveListenSocket.listen();

        sockaddr_in realAddr{};
        socklen_t len = sizeof(realAddr);
        getsockname(client.passiveListenSocket.fd(), (sockaddr*)&realAddr, &len);

        uint16_t port = ntohs(realAddr.sin_port);

        sockaddr_in localAddr{};
        len = sizeof(localAddr);
        getsockname(client.socket.fd(), (sockaddr*)&localAddr, &len);

        uint32_t ipRaw = ntohl(localAddr.sin_addr.s_addr);

        int h1 = (ipRaw >> 24) & 0xFF;
        int h2 = (ipRaw >> 16) & 0xFF;
        int h3 = (ipRaw >> 8) & 0xFF;
        int h4 = ipRaw & 0xFF;

        int p1 = port / 256;
        int p2 = port % 256;

        std::string response =
            "227 Entering Passive Mode (" +
            std::to_string(h1) + "," +
            std::to_string(h2) + "," +
            std::to_string(h3) + "," +
            std::to_string(h4) + "," +
            std::to_string(p1) + "," +
            std::to_string(p2) + ").";

        client.dataMode = DataMode::PASSIVE;
        client.socket.writeMulti(response, ESPACE_SEQUENCE);

    } catch (...) {
        client.socket.writeMulti("425 Can't open data connection.", ESPACE_SEQUENCE);
    }
}
