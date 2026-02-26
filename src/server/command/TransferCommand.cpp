#include "./CommandHandler.hpp"

void CommandHandler::executePort(ClientSession& client, const std::vector<std::string>& args)
{
    if (client.authState != AuthState::AUTHENTICATED) {
        client.socket.writeMulti("530 Not logged in.", ESPACE_SEQUENCE);
        return;
    }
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
    if (client.authState != AuthState::AUTHENTICATED) {
        client.socket.writeMulti("530 Not logged in.", ESPACE_SEQUENCE);
        return;
    }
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
