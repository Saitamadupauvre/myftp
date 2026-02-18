#pragma once

#include <string>
#include <cstdint>

class Parser
{
public:
    struct ParseData {
        uint16_t port;
        std::string rootPath;
    };

public:
    Parser(int argc, const char* argv[]): _argc(argc), _argv(argv) {}

    ParseData parse();

    class ParseException : public std::exception
    {
    public:
        ParseException(const std::string& msg): _msg(msg) {}
        const char* what() const noexcept override { return _msg.c_str(); }
    private:
        std::string _msg;
    };

private:
    int _argc;
    const char** _argv;
};
