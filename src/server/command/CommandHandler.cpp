#include "./CommandHandler.hpp"

#include <iostream>
#include <fstream>
#include <format>

#include <sys/stat.h>
#include <pwd.h>
#include <grp.h>
#include <ctime>
#include <sstream>
#include <iomanip>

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

    client.username = username;
    client.authState = AuthState::WAIT_PASS;
    client.socket.writeMulti("331 User name okay, need password.", ESPACE_SEQUENCE);
}

void CommandHandler::executePassword(ClientSession& client, const std::vector<std::string>& args)
{
    if (client.authState != AuthState::WAIT_PASS) {
        client.socket.writeMulti("503 Bad sequence of commands.", ESPACE_SEQUENCE);
        return;
    }

    const std::string password = args.empty() ? "" : args[0];

    if (client.username == ANONYMOUS_USER && password.empty()) {
        client.authState = AuthState::AUTHENTICATED;
        client.socket.writeMulti("230 User logged in, proceed.", ESPACE_SEQUENCE);
        return;
    }

    client.authState = AuthState::NOT_AUTHENTICATED;
    client.socket.writeMulti("530 Login incorrect.", ESPACE_SEQUENCE);
}

void CommandHandler::executeSyst(ClientSession& client, const std::vector<std::string>& args)
{
    if (client.authState != AuthState::AUTHENTICATED) {
        client.socket.writeMulti("530 Not logged in.", ESPACE_SEQUENCE);
        return;
    }
    if (!args.empty()) {
        client.socket.writeMulti("501 Syntax error in parameters or arguments.", ESPACE_SEQUENCE);
        return;
    }

    client.socket.writeMulti("215 UNIX Type: L8", ESPACE_SEQUENCE);
}

void CommandHandler::executeQuit(ClientSession& client, const std::vector<std::string>& args)
{
    if (!args.empty()) {
        client.socket.writeMulti("501 Syntax error in parameters or arguments.", ESPACE_SEQUENCE);
        return;
    }

    client.socket.writeMulti("221 Service closing control connection.", ESPACE_SEQUENCE);
}

void CommandHandler::executeCwd(ClientSession& client, const std::vector<std::string>& args)
{
    if (client.authState != AuthState::AUTHENTICATED) {
        client.socket.writeMulti("530 Not logged in.", ESPACE_SEQUENCE);
        return;
    }
    if (args.size() != 1) {
        client.socket.writeMulti("501 Syntax error in parameters or arguments.", ESPACE_SEQUENCE);
        return;
    }

    const std::string& requestedPath = args[0];

    std::filesystem::path newPath = std::filesystem::weakly_canonical(
        std::filesystem::path(client.path.getPath()) / requestedPath
    );

    if (newPath.string().find(client.path.getRoot()) != 0 || !std::filesystem::exists(newPath) || !std::filesystem::is_directory(newPath)) {
        client.socket.writeMulti("550 Requested action not taken.", ESPACE_SEQUENCE);
        return;
    }

    client.path.setPath(newPath.string());
    client.socket.writeMulti("250 Requested file action okay, completed.", ESPACE_SEQUENCE);
}

void CommandHandler::executeCdup(ClientSession& client, const std::vector<std::string>& args)
{
    if (client.authState != AuthState::AUTHENTICATED) {
        client.socket.writeMulti("530 Not logged in.", ESPACE_SEQUENCE);
        return;
    }
    if (!args.empty()) {
        client.socket.writeMulti("501 Syntax error in parameters or arguments.", ESPACE_SEQUENCE);
        return;
    }

    std::filesystem::path parentPath = std::filesystem::weakly_canonical(std::filesystem::path(client.path.getPath()) / "..");

    if (parentPath.string().find(client.path.getRoot()) != 0) {
        client.socket.writeMulti("550 Requested action not taken.", ESPACE_SEQUENCE);
        return;
    }

    client.path.setPath(parentPath.string());
    client.socket.writeMulti("200 Directory changed to parent.", ESPACE_SEQUENCE);
}

void CommandHandler::executePort(ClientSession& client, const std::vector<std::string>& args)
{
    if (client.authState != AuthState::AUTHENTICATED) {
        client.socket.writeMulti("530 Not logged in.", ESPACE_SEQUENCE);
        return;
    }
    if (args.size() != 1) {
        client.socket.writeMulti("501 Syntax error in parameters or arguments.", ESPACE_SEQUENCE);
        return;
    }

    std::stringstream ss(args[0]);
    std::string token;
    std::vector<int> values;

    while (std::getline(ss, token, ',')) {
        if (token.empty())
            return client.socket.writeMulti("501 Syntax error in parameters or arguments.", ESPACE_SEQUENCE);

        try {
            int v = std::stoi(token);
            if (v < 0 || v > 255)
                throw std::out_of_range("range");
            values.push_back(v);
        } catch (...) {
            client.socket.writeMulti("501 Syntax error in parameters or arguments.", ESPACE_SEQUENCE);
            return;
        }
    }

    if (values.size() != 6) {
        client.socket.writeMulti("501 Syntax error in parameters or arguments.", ESPACE_SEQUENCE);
        return;
    }

    std::string ip =
        std::to_string(values[0]) + "." +
        std::to_string(values[1]) + "." +
        std::to_string(values[2]) + "." +
        std::to_string(values[3]);

    uint16_t port = static_cast<uint16_t>(values[4] * 256 + values[5]);

    client.activeAddr = Socket::makeAddress(port, &ip);
    client.dataMode = DataMode::ACTIVE;
    client.passiveListenSocket.close();

    client.socket.writeMulti("200 Command okay.", ESPACE_SEQUENCE);
}

void CommandHandler::executePasv(ClientSession& client, const std::vector<std::string>& args)
{
    if (client.authState != AuthState::AUTHENTICATED) {
        client.socket.writeMulti("530 Not logged in.", ESPACE_SEQUENCE);
        return;
    }
    if (!args.empty()) {
        client.socket.writeMulti("501 Syntax error in parameters or arguments.", ESPACE_SEQUENCE);
        return;
    }

    try {
        client.passiveListenSocket.close();

        client.passiveListenSocket = Socket(AF_INET, SOCK_STREAM);
        client.passiveListenSocket.setReuseAddr();

        sockaddr_in addr = Socket::makeAddress(0, nullptr);
        client.passiveListenSocket.bind(addr);
        client.passiveListenSocket.listen();

        sockaddr_in realAddr{};
        socklen_t len = sizeof(realAddr);
        getsockname(client.passiveListenSocket.fd(), (sockaddr*)&realAddr, &len);

        uint16_t port = ntohs(realAddr.sin_port);

        sockaddr_in localAddr{};
        len = sizeof(localAddr);
        getsockname(client.socket.fd(), (sockaddr*)&localAddr, &len);

        uint32_t ipRaw = ntohl(localAddr.sin_addr.s_addr);

        int h1 = (ipRaw >> 24) & 0xFF;
        int h2 = (ipRaw >> 16) & 0xFF;
        int h3 = (ipRaw >> 8) & 0xFF;
        int h4 = ipRaw & 0xFF;

        int p1 = port / 256;
        int p2 = port % 256;

        std::string response =
            "227 Entering Passive Mode (" +
            std::to_string(h1) + "," +
            std::to_string(h2) + "," +
            std::to_string(h3) + "," +
            std::to_string(h4) + "," +
            std::to_string(p1) + "," +
            std::to_string(p2) + ").";

        client.dataMode = DataMode::PASSIVE;
        client.socket.writeMulti(response, ESPACE_SEQUENCE);

    } catch (...) {
        client.socket.writeMulti("425 Can't open data connection.", ESPACE_SEQUENCE);
    }
}

void CommandHandler::executeStor(ClientSession& client, const std::vector<std::string>& args)
{
    if (client.authState != AuthState::AUTHENTICATED) {
        client.socket.writeMulti("530 Not logged in.", ESPACE_SEQUENCE);
        return;
    }

    if (args.size() != 1) {
        client.socket.writeMulti("501 Syntax error in parameters.", ESPACE_SEQUENCE);
        return;
    }

    Socket dataSocket;
    try {
        if (client.dataMode == DataMode::PASSIVE) {
            dataSocket = client.passiveListenSocket.accept();
        } else if (client.dataMode == DataMode::ACTIVE) {
            dataSocket = Socket(AF_INET, SOCK_STREAM);
            dataSocket.connect(client.activeAddr);
        } else {
            client.socket.writeMulti("425 Use PORT or PASV first.", ESPACE_SEQUENCE);
            return;
        }
    } catch (...) {
        client.socket.writeMulti("425 Can't open data connection.", ESPACE_SEQUENCE);
        return;
    }

    std::string filepath = client.path.getPath();
    if (!filepath.empty() && filepath.back() != '/')
        filepath += '/';
    filepath += args[0];

    client.socket.writeMulti("150 File status okay; about to open data connection.", ESPACE_SEQUENCE);

    Socket dataSocketChild = std::move(dataSocket);
    std::string filepathChild = filepath;

    _processManager.forkChild(
        [dataSocketChild = std::move(dataSocketChild), filepathChild = std::move(filepathChild)]() mutable {
            std::ofstream file(filepathChild, std::ios::binary | std::ios::trunc);
            if (!file.is_open())
                _exit(1);

            try {
                while (true) {
                    std::string chunk = dataSocketChild.read(4096);
                    if (chunk.empty())
                        break;
                    file.write(chunk.data(), static_cast<std::streamsize>(chunk.size()));
                    file.flush();
                    if (!file) {
                        _exit(1);
                    }
                }
            } catch (...) {
                _exit(1);
            }
        },

        [&client](int status) {
            if (WIFEXITED(status) && WEXITSTATUS(status) == 0)
                client.socket.writeMulti("226 Closing data connection.", ESPACE_SEQUENCE);
            else
                client.socket.writeMulti("426 Transfer aborted.", ESPACE_SEQUENCE);
        }
    );
}

void CommandHandler::executeType(ClientSession& client, const std::vector<std::string>& args)
{
    if (client.authState != AuthState::AUTHENTICATED) {
        client.socket.writeMulti("530 Not logged in.", ESPACE_SEQUENCE);
        return;
    }
    if (args.size() != 1) {
        client.socket.writeMulti("501 Syntax error in parameters or arguments.", ESPACE_SEQUENCE);
        return;
    }

    const std::string& type = args[0];
    if (type == "I" || type == "A") {
        client.socket.writeMulti("200 Command okay.", ESPACE_SEQUENCE);
    } else {
        client.socket.writeMulti("504 Command not implemented for that parameter.", ESPACE_SEQUENCE);
    }
}

void CommandHandler::executeRetr(ClientSession& client, const std::vector<std::string>& args)
{
    if (client.authState != AuthState::AUTHENTICATED) {
        client.socket.writeMulti("530 Not logged in.", ESPACE_SEQUENCE);
        return;
    }

    if (args.size() != 1) {
        client.socket.writeMulti("501 Syntax error in parameters.", ESPACE_SEQUENCE);
        return;
    }

    Socket dataSocket;
    try {
        if (client.dataMode == DataMode::PASSIVE) {
            dataSocket = client.passiveListenSocket.accept();
        } else if (client.dataMode == DataMode::ACTIVE) {
            dataSocket = Socket(AF_INET, SOCK_STREAM);
            dataSocket.connect(client.activeAddr);
        } else {
            client.socket.writeMulti("425 Use PORT or PASV first.", ESPACE_SEQUENCE);
            return;
        }
    } catch (...) {
        client.socket.writeMulti("425 Can't open data connection.", ESPACE_SEQUENCE);
        return;
    }

    std::string filepath = client.path.getPath();
    if (!filepath.empty() && filepath.back() != '/')
        filepath += '/';
    filepath += args[0];

    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        client.socket.writeMulti("550 Failed to open file.", ESPACE_SEQUENCE);
        return;
    }

    client.socket.writeMulti("150 File status okay; about to open data connection.", ESPACE_SEQUENCE);

    Socket dataSocketChild = std::move(dataSocket);
    std::string filepathChild = filepath;

    _processManager.forkChild(
        [dataSocketChild = std::move(dataSocketChild), filepathChild = std::move(filepathChild)]() mutable {
            std::ifstream file(filepathChild, std::ios::binary);
            if (!file.is_open())
                _exit(1);

            try {
                char buffer[4096];
                while (file) {
                    file.read(buffer, sizeof(buffer));
                    std::streamsize n = file.gcount();
                    if (n > 0)
                        dataSocketChild.writeMulti(std::string(buffer, static_cast<size_t>(n)));
                }
            } catch (...) {
                _exit(1);
            }
            _exit(0);
        },

        [&client](int status) {
            if (WIFEXITED(status) && WEXITSTATUS(status) == 0)
                client.socket.writeMulti("226 Closing data connection.", ESPACE_SEQUENCE);
            else
                client.socket.writeMulti("426 Transfer aborted.", ESPACE_SEQUENCE);
        }
    );
}

static std::string formatFile(const std::filesystem::path& filePath)
{
    struct stat st;
    if (stat(filePath.c_str(), &st) != 0)
        return "";

    std::stringstream ss;

    if (S_ISDIR(st.st_mode)) ss << "d";
    else if (S_ISLNK(st.st_mode)) ss << "l";
    else ss << "-";

    ss << ((st.st_mode & S_IRUSR) ? "r" : "-");
    ss << ((st.st_mode & S_IWUSR) ? "w" : "-");
    ss << ((st.st_mode & S_IXUSR) ? "x" : "-");
    ss << ((st.st_mode & S_IRGRP) ? "r" : "-");
    ss << ((st.st_mode & S_IWGRP) ? "w" : "-");
    ss << ((st.st_mode & S_IXGRP) ? "x" : "-");
    ss << ((st.st_mode & S_IROTH) ? "r" : "-");
    ss << ((st.st_mode & S_IWOTH) ? "w" : "-");
    ss << ((st.st_mode & S_IXOTH) ? "x" : "-");

    ss << " " << st.st_nlink;

    struct passwd* pw = getpwuid(st.st_uid);
    struct group* gr = getgrgid(st.st_gid);
    ss << " " << (pw ? pw->pw_name : std::to_string(st.st_uid));
    ss << " " << (gr ? gr->gr_name : std::to_string(st.st_gid));

    ss << " " << st.st_size;

    std::tm tm = *std::localtime(&st.st_mtime);
    ss << " " << std::put_time(&tm, "%b %d %H:%M");

    ss << " " << filePath.filename().string();

    ss << ESPACE_SEQUENCE;
    return ss.str();
}

void CommandHandler::executeList(ClientSession& client, const std::vector<std::string>& args)
{
    if (client.authState != AuthState::AUTHENTICATED) {
        client.socket.writeMulti("530 Not logged in.", ESPACE_SEQUENCE);
        return;
    }

    Socket dataSocket;
    try {
        if (client.dataMode == DataMode::PASSIVE) {
            dataSocket = client.passiveListenSocket.accept();
        } else if (client.dataMode == DataMode::ACTIVE) {
            dataSocket = Socket(AF_INET, SOCK_STREAM);
            dataSocket.connect(client.activeAddr);
        } else {
            client.socket.writeMulti("425 Use PORT or PASV first.", ESPACE_SEQUENCE);
            return;
        }
    } catch (...) {
        client.socket.writeMulti("425 Can't open data connection.", ESPACE_SEQUENCE);
        return;
    }

    client.socket.writeMulti("150 File status okay; about to open data connection.", ESPACE_SEQUENCE);

    _processManager.forkChild(
        [dataSocketChild = std::move(dataSocket), args, cwd = client.path.getPath()]() mutable {
            try {
                std::vector<std::filesystem::path> targets;

                if (args.empty()) {
                    targets.push_back(cwd);
                } else {
                    for (const auto& arg : args) {
                        targets.push_back(std::filesystem::path(cwd) / arg);
                    }
                }

                for (const auto& target : targets) {
                    if (!std::filesystem::exists(target))
                        continue;

                    if (std::filesystem::is_directory(target)) {
                        for (const auto& entry : std::filesystem::directory_iterator(target)) {
                            std::string line = formatFile(entry.path());
                            dataSocketChild.writeMulti(line);
                        }
                    } else if (std::filesystem::is_regular_file(target)) {
                        std::string line = formatFile(target);
                        dataSocketChild.writeMulti(line);
                    }
                }
            } catch (...) {
                _exit(1);
            }
        },

        [&client](int status) {
            if (WIFEXITED(status) && WEXITSTATUS(status) == 0)
                client.socket.writeMulti("226 Closing data connection.", ESPACE_SEQUENCE);
            else
                client.socket.writeMulti("426 Transfer aborted.", ESPACE_SEQUENCE);
        }
    );
}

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

void CommandHandler::executePwd(ClientSession& client, const std::vector<std::string>& args)
{
    if (client.authState != AuthState::AUTHENTICATED) {
        client.socket.writeMulti("530 Not logged in.", ESPACE_SEQUENCE);
        return;
    }

    if (!args.empty()) {
        client.socket.writeMulti("501 Syntax error in parameters.", ESPACE_SEQUENCE);
        return;
    }

    const std::string path = std::filesystem::weakly_canonical(client.path.getPath()).string();
    const std::string root = client.path.getRoot();

    std::string ftpPath;
    if (path.compare(0, root.size(), root) == 0) {
        ftpPath = path.substr(root.size());
        if (!ftpPath.empty() && ftpPath.back() == '/' && ftpPath.size() > 1) {
            ftpPath.pop_back();
        }
    } else {
        ftpPath = path;
    }

    if (ftpPath.empty()) {
        ftpPath = "/";
    }

    client.socket.writeMulti("257 \"" + ftpPath + "\" is the current directory", ESPACE_SEQUENCE);
}
