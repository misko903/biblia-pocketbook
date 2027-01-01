// The application on a computer: commands from the standard input, drawing written down for tools/sim.py.
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>

#include "app.h"
#include "files.h"
#include "platform.h"

namespace {
int W = 1072, H = 1448;
bool asking = false, closed = false;
std::map<unsigned, int> advance[2];  // of the regular and of the bold letters
const char* env(const char* n, const char* d) { const char* v = std::getenv(n); return v ? v : d; }
}

namespace pf {
int width() { return W; }
int height() { return H; }
void fill(int x, int y, int w, int h, int g) { std::printf("F %d %d %d %d %d\n", x, y, w, h, g); }
int textWidth(const std::string& s, int size, bool bold) {
    long sum = 0;
    for (size_t i = 0; i < s.size();) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        const int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : 3;
        unsigned cp = n == 1 ? c : n == 2 ? c & 31 : c & 15;
        for (int k = 1; k < n; ++k) cp = cp << 6 | (static_cast<unsigned char>(s[i + k]) & 63);
        sum += advance[bold][cp];
        i += n;
    }
    return static_cast<int>((sum * size + 999) / 1000);
}
void text(int x, int y, const std::string& s, int size, int g, bool bold) { std::printf("T %d %d %d %d %d %s\n", x, y, size, g, bold, s.c_str()); }
void image(int x, int y, int w, int h, const std::vector<unsigned char>& greys) {
    std::printf("I %d %d %d %d ", x, y, w, h);
    for (unsigned char g : greys) std::printf("%02x", g);
    std::printf("\n");
}
void update(int x, int y, int w, int h) { std::printf("U %d %d %d %d\n", x, y, w, h); }
void updateAll() { std::printf("U 0 0 %d %d full\n", W, H); }
// SIM_NET is a folder in the place of the internet: the last part of the address is a file there.
bool connect() { return std::getenv("SIM_NET") != nullptr; }
bool download(const std::string& url, const std::string& path, std::string& error) {
    const size_t from = url.rfind('/') + 1;
    std::string data;
    error = "not found";
    return readFile(std::string(env("SIM_NET", "")) + "/" + url.substr(from, url.find('?') - from), data) && writeFile(path, data);
}
bool inverted() { return std::getenv("SIM_DARK") != nullptr; }
void keyboard(const std::string&, const std::string&) { asking = true; std::printf("keyboard\n"); }
void close() { closed = true; std::printf("closed\n"); }
void systemPanel() { std::printf("panel\n"); }
Time now() { return {std::atoi(env("SIM_DAY", "0")), std::atoi(env("SIM_HOUR", "9"))}; }
std::string version() { return "1.2.3"; }
std::string language() { return env("SIM_LANG", "sk"); }
std::string dataFile() { return env("SIM_TEXT", "data/bible.dat"); }
std::string storage() { return env("SIM_STORAGE", "build/storage"); }
}

int main() {
    std::sscanf(env("SIM_SIZE", "1072x1448"), "%dx%d", &W, &H);
    std::ifstream f("build/roboto.txt");
    for (unsigned c; f >> c;) f >> advance[0][c] >> advance[1][c];
    biblia::App app;
    app.start();
    app.show();
    std::string line;
    while (!closed && std::getline(std::cin, line)) {
        std::istringstream in(line);
        std::string cmd, name;
        int x = 0, y = 0;
        in >> cmd;
        if (cmd == "tap") { in >> x >> y; app.press(x, y); app.tap(x, y); }
        else if (cmd == "hold") { in >> x >> y; app.press(x, y); app.hold(x, y); app.tap(x, y); }  // the finger goes up at the end
        else if (cmd == "pull") { int to = 0; in >> x >> y >> to; app.press(x, y); app.tap(x, to); }
        else if (cmd == "swipe") { int to = 0; in >> x >> to >> y; app.press(x, y); app.tap(to, y); }
        else if (cmd == "type" || cmd == "cancel") {
            std::getline(in >> std::ws, name);
            if (asking) asking = false, app.typed(name, cmd == "type");
            else std::printf("no keyboard\n");
        }
        else if (cmd == "back") app.back();
        else if (cmd == "menu") app.menu();
        else if (cmd == "home") app.home();
        else if (cmd == "previous") app.previous();
        else if (cmd == "next") app.next();
        else if (cmd == "kill") { std::fflush(stdout); std::_Exit(0); }  // as when the battery dies
        else if (cmd == "shot") { in >> name; std::printf("S %s\n", name.c_str()); }
    }
    app.exit();
}
