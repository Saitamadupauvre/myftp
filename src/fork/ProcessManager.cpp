#include "ProcessManager.hpp"
#include <unistd.h>

ProcessManager::~ProcessManager()
{
    cleanChildren();
}

pid_t ProcessManager::forkChild(ChildFunction fn)
{
    pid_t pid = fork();

    if (pid < 0) {
        throw ProcessManagerException("fork failed");
    } else if (pid == 0) {
        fn();
        _exit(0);
    } else {
        _children.push_back(pid);
        return pid;
    }
}

void ProcessManager::cleanChildren()
{
    for (auto it = _children.begin(); it != _children.end();) {
        int status;
        pid_t ret = waitpid(*it, &status, WNOHANG);

        if (ret > 0) {
            it = _children.erase(it);
        } else {
            ++it;
        }
    }
}
