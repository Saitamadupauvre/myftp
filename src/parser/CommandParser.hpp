#pragma once

#include "./FTPCommand.hpp"

class CommandParser
{
public:
    static FTPCommand parseCommand(const std::string& line);

    class CommandParserException : public std::exception
    {
    public:
        CommandParserException(const std::string& msg): _msg(msg) {}
        const char* what() const noexcept override { return _msg.c_str(); }
    private:
        std::string _msg;
    };

private:
    static FTPCommandType parseCommandType(const std::string& word);
};
