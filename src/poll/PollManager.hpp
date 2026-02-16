#pragma once
#include <vector>
#include <functional>
#include <poll.h>

class PollManager
{
public:
    using Callback = std::function<void(int fd)>;

    PollManager() = default;
    ~PollManager() = default;

    void addSocket(int fd, short events, Callback onReadable = nullptr, Callback onWritable = nullptr);
    void removeSocket(int fd);
    
    void pollLoop(int timeoutMs = -1);

private:
    struct PollEntry {
        struct pollfd pfd;
        Callback readCb;
        Callback writeCb;
    };

    std::vector<PollEntry> _entries;
};
