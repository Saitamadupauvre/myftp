#include "./CommandHandler.hpp"

void CommandHandler::executeCommand(const FTPCommand& command, ClientSession& client)
{
    auto it = getCmdMap().find(command.type);
    if (it == getCmdMap().end()) {
        client.socket.writeMulti("500 Unknown command.", ESPACE_SEQUENCE);
        return;
    }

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
        { FTPCommandType::TYPE, [this](ClientSession& client, const std::vector<std::string>& args){ executeType(client, args); } },
        { FTPCommandType::STOR, [this](ClientSession& client, const std::vector<std::string>& args){ executeStor(client, args); } },
        { FTPCommandType::RETR, [this](ClientSession& client, const std::vector<std::string>& args){ executeRetr(client, args); } },
        { FTPCommandType::LIST, [this](ClientSession& client, const std::vector<std::string>& args){ executeList(client, args); } },
        { FTPCommandType::PWD, [this](ClientSession& client, const std::vector<std::string>& args){ executePwd(client, args); } },
        { FTPCommandType::HELP, [this](ClientSession& client, const std::vector<std::string>& args){ executeHelp(client, args); } },
        { FTPCommandType::DELE, [this](ClientSession& client, const std::vector<std::string>& args){ executeDele(client, args); } },
        { FTPCommandType::NOOP, [this](ClientSession& client, const std::vector<std::string>& args){ executeNoop(client, args); } },
    };

    return cmdMap;
}
