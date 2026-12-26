#include "common.hpp"
#include <poll.h>

int main() try {
    signals();
    std::string id = std::to_string(getpid());
    Fifo inbox(id);
    std::cout << "PLAYER " << id << "\ncreate NAME COUNT | join NAME | find | guess NUMBER | leave | quit" << std::endl;
    pollfd channels[] = {{STDIN_FILENO, POLLIN, 0}, {inbox.fd, POLLIN, 0}};
    std::string responses, commands;
    while (!stopped) {
        int n = poll(channels, 2, 500);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) throw std::runtime_error("poll failed");
        if (channels[1].revents)
            receive(inbox.fd, responses, [](const std::string& s){ std::cout << s << std::endl; });
        if (channels[0].revents) {
            char buf[512];
            ssize_t count = read(STDIN_FILENO, buf, sizeof buf);
            if (count <= 0) break;
            for (ssize_t i = 0; i < count; ++i) {
                if (buf[i] != '\n') {
                    if (commands.size() < 481) commands += buf[i];
                    continue;
                }
                if (commands == "quit") { stopped = 1; break; }
                if (commands.size() > 480) std::cerr << "Command too long\n";
                else if (!commands.empty() && !sendLine("server", id + " " + commands))
                    throw std::runtime_error("Server unavailable");
                commands.clear();
            }
        }
    }
    sendLine("server", id + " quit");
    return 0;
} catch (const std::exception& e) { std::cerr << e.what() << std::endl; return 1; }
