#pragma once
#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

inline std::string directory() {
    return "/tmp/bulls-" + std::to_string(getuid());
}

struct Fifo {
    std::string path;
    int fd;
    explicit Fifo(std::string name) : path(directory() + "/" + name) {
        if (mkfifo(path.c_str(), 0600) < 0)
            throw std::runtime_error("Cannot create " + path);
        fd = open(path.c_str(), O_RDWR | O_NONBLOCK);
        if (fd < 0) {
            unlink(path.c_str());
            throw std::runtime_error("Cannot open " + path);
        }
    }
    Fifo(const Fifo&) = delete;
    ~Fifo() { close(fd); unlink(path.c_str()); }
};

// One write per line, within the POSIX minimum PIPE_BUF.
inline bool sendLine(const std::string& name, std::string line) {
    line += '\n';
    if (line.size() > 512) return false;
    int fd = open((directory() + "/" + name).c_str(), O_WRONLY | O_NONBLOCK | O_NOFOLLOW);
    if (fd < 0) return false;
    struct stat st{};
    bool ok = fstat(fd, &st) == 0 && S_ISFIFO(st.st_mode)
        && write(fd, line.data(), line.size()) == static_cast<ssize_t>(line.size());
    close(fd);
    return ok;
}

template<class Handler>
void receive(int fd, std::string& pending, Handler handle) {
    char buf[4096];
    ssize_t n = read(fd, buf, sizeof buf);
    if (n < 0) {
        if (errno == EINTR || errno == EAGAIN) return;
        throw std::runtime_error("read failed");
    }
    for (ssize_t i = 0; i < n; ++i) {
        if (buf[i] == '\n') {
            if (pending.size() < 512) handle(pending);
            pending.clear();
        } else if (pending.size() < 512) pending += buf[i];
    }
}
inline volatile sig_atomic_t stopped = 0;
inline void stop(int) { stopped = 1; }
inline void signals() {
    signal(SIGINT, stop);
    signal(SIGTERM, stop);
    signal(SIGPIPE, SIG_IGN);
}
