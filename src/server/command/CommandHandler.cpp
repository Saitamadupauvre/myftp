#include "./CommandHandler.hpp"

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
