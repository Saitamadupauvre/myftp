#include "./CommandHandler.hpp"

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
