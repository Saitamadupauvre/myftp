#pragma once

#include "./FTPCommand.hpp"

class CommandParser
{
public:
    static FTPCommand parseCommand(const std::string& line);

private:
    static FTPCommandType parseCommandType(const std::string& word);
};
