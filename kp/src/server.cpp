#include "common.hpp"
#include <algorithm>
#include <map>
#include <poll.h>
#include <random>
#include <set>

using namespace std;
struct Game {
    size_t limit;
    string secret;
    set<string> players;
};

bool valid(const string& s) {
    return s.size() == 4 && s[0] != '0' && s.find_first_not_of("0123456789") == string::npos
        && set<char>(s.begin(), s.end()).size() == 4;
}

string generateNumber() {
    static mt19937 rng(random_device{}());
    string digits = "0123456789";
    do { shuffle(digits.begin(), digits.end(), rng); } while (digits.front() == '0');
    return digits.substr(0, 4);
}

class Server {
    map<string, Game> games;
    string fixedNumber;

    void broadcast(const Game& game, const string& msg) {
        for (const auto& id : game.players) sendLine(id, msg);
    }

public:
    explicit Server(string number) : fixedNumber(number) {}
    void prune() {
        for (auto it = games.begin(); it != games.end();) {
            auto& players = it->second.players;
            for (auto p = players.begin(); p != players.end();) {
                int fd = open((directory()+"/"+*p).c_str(), O_WRONLY | O_NONBLOCK | O_NOFOLLOW);
                if (fd >= 0) { close(fd); ++p; }
                else if (errno == ENOENT || errno == ENXIO) p = players.erase(p);
                else ++p;
            }
            if (players.empty()) it = games.erase(it);
            else ++it;
        }
    }

    void request(const string& line) {
        istringstream input(line);
        string id, cmd, arg, extra;
        if (!(input >> id >> cmd) || id.empty() || id.size() > 20 ||
            id.find_first_not_of("0123456789") != string::npos) return;
        auto reply = [&](string msg) { sendLine(id, msg); };
        auto current = find_if(games.begin(), games.end(), [&](const auto& entry) {
            return entry.second.players.count(id);
        });
        if (cmd == "leave" || cmd == "quit") {
            if (current != games.end()) {
                current->second.players.erase(id);
                if (current->second.players.empty()) games.erase(current);
                else broadcast(current->second, "LEFT " + id);
            }
            return reply("OK left");
        }
        if (cmd == "guess") {
            if (current == games.end()) return reply("ERR no game");
            auto& g = current->second;
            if (!(input >> arg) || !valid(arg) || input >> extra) return reply("ERR invalid number");
            if (g.players.size() < g.limit) return reply("ERR waiting for players");
            int bulls = 0, cows = 0;
            for (size_t i = 0; i < 4; ++i) {
                if (arg[i] == g.secret[i]) ++bulls;
                else if (g.secret.find(arg[i]) != string::npos) ++cows;
            }
            if (bulls == 4) {
                broadcast(g, "WIN " + id + " number=" + arg);
                games.erase(current);
            } else reply("RESULT bulls=" + to_string(bulls) + " cows=" + to_string(cows));
            return;
        }
        if (current != games.end()) return reply("ERR already playing");
        if (cmd == "create") {
            int count;
            if (!(input >> arg >> count) || arg.size() > 32 || count < 1 || count > 64 || input >> extra)
                return reply("ERR create NAME 1..64");
            if (games.count(arg)) return reply("ERR name taken");
            games.emplace(arg, Game{static_cast<size_t>(count),
                fixedNumber.empty() ? generateNumber() : fixedNumber, {}});
        } else if (cmd == "find") {
            if (input >> extra) return reply("ERR usage: find");
            auto freeGame = find_if(games.begin(), games.end(), [](const auto& entry) {
                return entry.second.players.size() < entry.second.limit;
            });
            if (freeGame == games.end()) return reply("ERR no free game");
            arg = freeGame->first;
        } else if (cmd != "join" || !(input >> arg) || input >> extra)
            return reply("ERR expected create, join, find, guess, leave or quit");
        auto it = games.find(arg);
        if (it == games.end()) return reply("ERR unknown game");
        auto& g = it->second;
        if (g.players.size() == g.limit) return reply("ERR full");
        g.players.insert(id);
        reply("OK joined " + arg);
        broadcast(g, g.players.size() == g.limit ? "START " + arg :
            "WAIT " + to_string(g.players.size()) + "/" + to_string(g.limit));
    }
};

int main(int argc, char** argv) try {
    if (argc > 2 || (argc == 2 && !valid(argv[1])))
        throw runtime_error("Usage: server [TEST_NUMBER]");
    signals();
    if (mkdir(directory().c_str(), 0700) && errno != EEXIST) throw runtime_error("mkdir failed");
    struct stat st{};
    if (lstat(directory().c_str(), &st) || !S_ISDIR(st.st_mode) ||
        st.st_uid != getuid() || (st.st_mode & 077)) throw runtime_error("Unsafe directory");
    Fifo requests("server");
    Server server(argc == 2 ? argv[1] : "");
    pollfd channel{requests.fd, POLLIN, 0};
    string pending;
    cout << "READY" << endl;
    while (!stopped) {
        int n = poll(&channel, 1, 500);
        if (n < 0 && errno != EINTR) throw runtime_error("poll failed");
        server.prune();
        if (n > 0) receive(requests.fd, pending, [&](const string& s){ server.request(s); });
    }
    return 0;
} catch (const exception& e) { cerr << e.what() << endl; return 1; }
