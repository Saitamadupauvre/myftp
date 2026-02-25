#include "ProcessManager.hpp"
#include <unistd.h>

ProcessManager::~ProcessManager()
{
    cleanChildren();
}

void ProcessManager::cleanChildren()
{
    for (auto it = _children.begin(); it != _children.end();) {
        int status;
        pid_t ret = waitpid(it->pid, &status, WNOHANG);

        if (ret > 0) {
            if (it->onExit) {
                it->onExit(status);
            }
            it = _children.erase(it);
        } else {
            ++it;
        }
    }
}
