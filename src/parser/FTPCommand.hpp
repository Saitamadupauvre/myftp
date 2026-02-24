#pragma once

#include <vector>
#include <string>

enum class FTPCommandType {
    // Connection establishment / Login
    USER,
    PASS,
    SYST,
    CWD,
    CDUP,
    QUIT,

    // Transfer parameters
    PORT,
    PASV,

    // File action commands
    TYPE,
    STOR,
    RETR,
    LIST,
    DELE,
    PWD,

    // Informational
    HELP,

    // Miscellaneous
    NOOP,

    UNKNOWN
};

struct FTPCommand {
    FTPCommandType type;
    std::vector<std::string> args;
};
