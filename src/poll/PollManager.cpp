#include "PollManager.hpp"
#include <algorithm>
#include <stdexcept>
#include <iostream>

void PollManager::addSocket(int fd, short events, Callback onReadable, Callback onWritable)
{
    struct pollfd pfd{};
    pfd.fd = fd;
    pfd.events = events;
    _entries.push_back({pfd, onReadable, onWritable});
}

void PollManager::removeSocket(int fd)
{
    for (auto it = _entries.begin(); it != _entries.end(); ++it) {
        if (it->pfd.fd == fd) {
            _entries.erase(it);
            break;
        }
    }
}

void PollManager::pollLoop(int timeoutMs)
{
    if (_entries.empty()) return;

    std::vector<pollfd> pfds;
    pfds.reserve(_entries.size());
    for (auto& entry: _entries) {
        pfds.push_back(entry.pfd);
    }

    int ret = ::poll(pfds.data(), pfds.size(), timeoutMs);
    if (ret < 0)
        throw std::runtime_error("poll failed");

    for (size_t i = 0; i < pfds.size(); ++i) {
        if (pfds[i].revents & POLLIN && _entries[i].readCb)
            _entries[i].readCb(pfds[i].fd);
        if (pfds[i].revents & POLLOUT && _entries[i].writeCb)
            _entries[i].writeCb(pfds[i].fd);
    }
}
