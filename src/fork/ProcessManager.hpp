#pragma once
#include <functional>
#include <vector>
#include <sys/wait.h>

#include <string>

class ProcessManager
{
public:
    using ChildFunction = std::function<void()>;

    ProcessManager() = default;
    ~ProcessManager();

    pid_t forkChild(ChildFunction fn);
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
    std::vector<pid_t> _children;
};
