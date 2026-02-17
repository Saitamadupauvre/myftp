#include "./server/Server.hpp"

int main(int argc, const char* argv[])
{
    Server server(argc, argv);

    server.run();
    return server.getExitStatus();
}
