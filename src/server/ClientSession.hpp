#pragma once

#include <string>
#include "../socket/Socket.hpp"

constexpr std::string_view ESPACE_SEQUENCE = "\r\n";

enum class AuthState {
    NOT_AUTHENTICATED,
    WAIT_PASS,
    AUTHENTICATED
};

struct ClientSession {
    Socket socket;
    std::string path;
    std::string buffer = "";
    AuthState authState = AuthState::NOT_AUTHENTICATED;
    std::string username = "";
};
