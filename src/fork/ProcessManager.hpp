#pragma once
#include <functional>
#include <vector>
#include <sys/wait.h>
#include <unistd.h>
#include <exception>
#include <string>

class ProcessManager
{
public:
    using ChildFunction = std::function<void()>;
    using OnExitFunction = std::function<void(int)>;

    ProcessManager() = default;
    ~ProcessManager();

    template<typename F>
    pid_t forkChild(F&& fn, OnExitFunction onExit = nullptr)
    {
        pid_t pid = fork();

        if (pid < 0) {
            throw ProcessManagerException("fork failed");
        }
        else if (pid == 0) {
            std::forward<F>(fn)();
            _exit(0);
        }
        else {
            _children.push_back(ChildInfo{pid, onExit});
            return pid;
        }
    }

    void cleanChildren();

    class ProcessManagerException : public std::exception
    {
    public:
        ProcessManagerException(const std::string& msg): _msg(msg) {}
        const char* what() const noexcept override { return _msg.c_str(); }
    private:
        std::string _msg;
    };

private:
    struct ChildInfo {
        pid_t pid;
        OnExitFunction onExit;
    };

    std::vector<ChildInfo> _children;
};
