#pragma once

#include <string>
#include "../socket/Socket.hpp"

struct ClientSession {
    std::string buffer;
    Socket socket;
    std::string path;
};
