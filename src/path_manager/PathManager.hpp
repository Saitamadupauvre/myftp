#pragma once

#include <filesystem>
#include <string>

class PathManager
{
public:
    PathManager() = default;
    PathManager(const std::string& path): _path(path), _rootPath(std::filesystem::weakly_canonical(path).string()) {}

    const std::string& getPath() const { return _path; }
    const std::string& getRoot() const { return _rootPath; }

    void setPath(const std::string& path) { _path = path; }

private:
    std::string _path;
    const std::string _rootPath;
};
