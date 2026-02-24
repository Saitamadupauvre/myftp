#include "./CommandParser.hpp"

#include <sstream>
#include <unordered_map>

FTPCommand CommandParser::parseCommand(const std::string& line)
{
    FTPCommand cmd;
    std::istringstream stream(line);
    std::string commandStr;

    stream >> commandStr;

    cmd.type = parseCommandType(commandStr);

    std::string arg;
    while (stream >> arg) {
        cmd.args.push_back(arg);
    }
    return cmd;
}

FTPCommandType CommandParser::parseCommandType(const std::string& word)
{
    static const std::unordered_map<std::string, FTPCommandType> cmdMap = {
        {"USER", FTPCommandType::USER},
        {"PASS", FTPCommandType::PASS},
        {"SYST", FTPCommandType::SYST},
        {"CWD",  FTPCommandType::CWD},
        {"CDUP", FTPCommandType::CDUP},
        {"QUIT", FTPCommandType::QUIT},
        {"PORT", FTPCommandType::PORT},
        {"PASV", FTPCommandType::PASV},
        {"TYPE", FTPCommandType::TYPE},
        {"STOR", FTPCommandType::STOR},
        {"RETR", FTPCommandType::RETR},
        {"LIST", FTPCommandType::LIST},
        {"DELE", FTPCommandType::DELE},
        {"PWD",  FTPCommandType::PWD},
        {"HELP", FTPCommandType::HELP},
        {"NOOP", FTPCommandType::NOOP}
    };

    auto it = cmdMap.find(word);
    if (it == cmdMap.end()) {
        return FTPCommandType::UNKNOWN;
    }
    return it->second;
}
