#pragma once

#include <string>
#include "../socket/Socket.hpp"
#include "../path_manager/PathManager.hpp"

constexpr std::string_view ESPACE_SEQUENCE = "\r\n";

enum class AuthState {
    NOT_AUTHENTICATED,
    WAIT_PASS,
    AUTHENTICATED
};

struct ClientSession {
    Socket socket;
    PathManager path;
    std::string buffer = "";
    AuthState authState = AuthState::NOT_AUTHENTICATED;
    std::string username = "";
};
