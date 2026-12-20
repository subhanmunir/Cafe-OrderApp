// Provides file helpers and cross-process locks for the café's local records.

#ifndef CAFE_STORAGE_H
#define CAFE_STORAGE_H

#include <cerrno>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <direct.h>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace {
const char* const ordersDirectory = "orders";

int createDirectory(const char* path) {
#ifdef _WIN32
    return _mkdir(path);
#else
    return mkdir(path, 0700);
#endif
}

// Hold the relevant lock for the lifetime of the object. Account changes use a separate lock from order and wallet updates.
class StorageLock {
public:
    explicit StorageLock(bool forAccounts = false) {
        if (!forAccounts && createDirectory(ordersDirectory) != 0 && errno != EEXIST) {
            return;
        }
        const std::string path = forAccounts ? ".accounts.lock" : "orders/.wallet.lock";
#ifdef _WIN32
        handle = CreateFileA(path.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS,
                             FILE_ATTRIBUTE_NORMAL, nullptr);
#else
        descriptor = open(path.c_str(), O_CREAT | O_RDWR, 0600);
        if (descriptor != -1 && flock(descriptor, LOCK_EX | LOCK_NB) != 0) {
            close(descriptor);
            descriptor = -1;
        }
#endif
    }

    ~StorageLock() {
#ifdef _WIN32
        if (acquired()) {
            CloseHandle(handle);
        }
#else
        if (acquired()) {
            close(descriptor);
        }
#endif
    }

    StorageLock(const StorageLock&) = delete;
    StorageLock& operator=(const StorageLock&) = delete;

    bool acquired() const {
#ifdef _WIN32
        return handle != INVALID_HANDLE_VALUE;
#else
        return descriptor != -1;
#endif
    }

private:
#ifdef _WIN32
    HANDLE handle = INVALID_HANDLE_VALUE;
#else
    int descriptor = -1;
#endif
};

// Treat a missing data file as empty and accept lines with either Windows or Unix endings.
bool readLines(const std::string& path, std::vector<std::string>& lines) {
    errno = 0;
    std::ifstream input(path);
    if (!input) {
        return errno == ENOENT;
    }
    std::string line;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        lines.push_back(line);
    }
    return !input.bad();
}

// Writers hold the corresponding storage lock until the replacement is complete.
bool saveLines(const std::string& path, const std::vector<std::string>& lines) {
    // Write the complete replacement beside the destination before making it visible to readers.
    const std::string temp = path + ".tmp";
    std::ofstream output(temp);
    if (!output) {
        return false;
    }
    for (const std::string& line : lines) {
        output << line << '\n';
    }
    output.close();
#ifdef _WIN32
    if (output && MoveFileExA(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) {
#else
    if (output && std::rename(temp.c_str(), path.c_str()) == 0) {
#endif
        return true;
    }
    std::remove(temp.c_str());
    return false;
}
}
#endif
