#include "./CommandHandler.hpp"

void CommandHandler::executeHelp(ClientSession& client, [[maybe_unused]] const std::vector<std::string>& args)
{
    static const std::unordered_map<std::string, std::string> helpMap = {
        {"USER", "USER <SP> <username> <CRLF> : Specify user for authentication"},
        {"PASS", "PASS <SP> <password> <CRLF> : Specify password for authentication"},
        {"CWD",  "CWD <SP> <pathname> <CRLF> : Change working directory"},
        {"CDUP", "CDUP <CRLF> : Change to parent directory"},
        {"QUIT", "QUIT <CRLF> : Disconnect"},
        {"DELE", "DELE <SP> <pathname> <CRLF> : Delete file"},
        {"PWD",  "PWD <CRLF> : Print working directory"},
        {"PORT", "PORT <SP> <host-port> <CRLF> : Active mode"},
        {"PASV", "PASV <CRLF> : Passive mode"},
        {"HELP", "HELP [<SP> <string>] <CRLF> : List available commands"},
        {"NOOP", "NOOP <CRLF> : Do nothing"},
        {"RETR", "RETR <SP> <pathname> <CRLF> : Download file"},
        {"STOR", "STOR <SP> <pathname> <CRLF> : Upload file"},
        {"LIST", "LIST [<SP> <pathname>] <CRLF> : List files"},
    };

    if (client.authState != AuthState::AUTHENTICATED) {
        client.socket.writeMulti("530 Not logged in.", ESPACE_SEQUENCE);
        return;
    }

    std::string message = "214-The following commands are recognized:";
    message += ESPACE_SEQUENCE;
    for (const auto& [cmd, desc] : helpMap) {
        message += cmd + " ";
    }
    message += ESPACE_SEQUENCE;
    message += "214 Help OK.";
    client.socket.writeMulti(message, ESPACE_SEQUENCE);
}

void CommandHandler::executeNoop(ClientSession& client, [[maybe_unused]] const std::vector<std::string>& args)
{
    client.socket.writeMulti("200 Command okay.", ESPACE_SEQUENCE);
}
