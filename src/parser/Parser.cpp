#include "./Parser.hpp"

#include <sys/stat.h>

Parser::ParseData Parser::parse()
{
    if (_argc != 3) {
        throw ParseException("USAGE: ./myftp port path");
    }

    ParseData data;

    char* end = nullptr;
    errno = 0;
    long port = std::strtol(_argv[1], &end, 10);

    if (errno != 0 || *end != '\0' || port <= 0 || port > 65535)
        throw ParseException("Invalid port");

    data.port = static_cast<uint16_t>(port);

    struct stat st;
    if (stat(_argv[2], &st) != 0 || !S_ISDIR(st.st_mode))
        throw ParseException("Invalid path (must be existing directory)");

    data.rootPath = _argv[2];

    return data;
}
