#include "./CommandHandler.hpp"

#include <iostream>
#include <fstream>

#include <sys/stat.h>
#include <pwd.h>
#include <grp.h>
#include <ctime>
#include <sstream>
#include <iomanip>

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

void CommandHandler::executeDele(ClientSession& client, const std::vector<std::string>& args)
{
    if (client.authState != AuthState::AUTHENTICATED) {
        client.socket.writeMulti("530 Not logged in.", ESPACE_SEQUENCE);
        return;
    }

    if (args.size() != 1) {
        client.socket.writeMulti("501 Syntax error in parameters.", ESPACE_SEQUENCE);
        return;
    }

    try {
        std::filesystem::path requested = args[0];

        std::filesystem::path absolute = std::filesystem::weakly_canonical(client.path.getPath()) / args[0];

        if (!std::filesystem::exists(absolute)) {
            client.socket.writeMulti("550 File not found.", ESPACE_SEQUENCE);
            return;
        }

        if (!std::filesystem::is_regular_file(absolute)) {
            client.socket.writeMulti("550 Not a plain file.", ESPACE_SEQUENCE);
            return;
        }

        if (!std::filesystem::remove(absolute)) {
            client.socket.writeMulti("450 Requested file action not taken.", ESPACE_SEQUENCE);
            return;
        }

        client.socket.writeMulti("250 Requested file action okay, completed.", ESPACE_SEQUENCE);
    }
    catch (const std::filesystem::filesystem_error&) {
        client.socket.writeMulti("550 File action failed.", ESPACE_SEQUENCE);
    }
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
