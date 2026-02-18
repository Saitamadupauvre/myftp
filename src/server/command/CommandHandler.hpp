#pragma once

#include "../ClientSession.hpp"
#include "../../parser/FTPCommand.hpp"

#include <unordered_map>
#include <functional>

class CommandHandler
{
public:
    CommandHandler() = default;

    void executeCommand(const FTPCommand& command, ClientSession& client);

private:
    using CmdFn = std::function<void(ClientSession&, const std::vector<std::string>&)>;

    const std::unordered_map<FTPCommandType, CmdFn>& getCmdMap();

    void executeUser(ClientSession& client, const std::vector<std::string>& args);
};
