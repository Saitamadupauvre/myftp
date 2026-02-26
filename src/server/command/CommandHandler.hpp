#pragma once

#include "../ClientSession.hpp"
#include "../../parser/FTPCommand.hpp"
#include "../../fork/ProcessManager.hpp"

#include <unordered_map>
#include <functional>

constexpr std::string_view ANONYMOUS_USER = "Anonymous";

class CommandHandler
{
public:
    CommandHandler(ProcessManager& processManager): _processManager(processManager) {}

    void executeCommand(const FTPCommand& command, ClientSession& client);

private:
    ProcessManager& _processManager;

    using CmdFn = std::function<void(ClientSession&, const std::vector<std::string>&)>;

    const std::unordered_map<FTPCommandType, CmdFn>& getCmdMap();

    void executeUser(ClientSession& client, const std::vector<std::string>& args);
    void executePassword(ClientSession& client, const std::vector<std::string>& args);
    void executeSyst(ClientSession& client, const std::vector<std::string>& args);
    void executeCwd(ClientSession& client, const std::vector<std::string>& args);
    void executeCdup(ClientSession& client, const std::vector<std::string>& args);
    void executeQuit(ClientSession& client, const std::vector<std::string>& args);
    void executePort(ClientSession& client, const std::vector<std::string>& args);
    void executePasv(ClientSession& client, const std::vector<std::string>& args);
    void executeType(ClientSession& client, const std::vector<std::string>& args);
    void executeStor(ClientSession& client, const std::vector<std::string>& args);
    void executeRetr(ClientSession& client, const std::vector<std::string>& args);
    void executeList(ClientSession& client, const std::vector<std::string>& args);
    void executeHelp(ClientSession& client, const std::vector<std::string>& args);
    void executePwd(ClientSession& client, const std::vector<std::string>& args);
    void executeDele(ClientSession& client, const std::vector<std::string>& args);
    void executeNoop(ClientSession& client, const std::vector<std::string>& args);
};
