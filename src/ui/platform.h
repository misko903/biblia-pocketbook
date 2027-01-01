// What the application needs from the reader: platform_inkview.cpp, on a computer platform_sim.cpp.
// Colours are grey, 0 black to 255 white.
#pragma once
#include <string>
#include <vector>
namespace pf {
int width();
int height();
void fill(int x, int y, int w, int h, int grey);
int textWidth(const std::string& s, int size, bool bold = false);
void text(int x, int y, const std::string& s, int size, int grey, bool bold = false);  // left edge and vertical middle
void image(int x, int y, int w, int h, const std::vector<unsigned char>& greys);  // by rows; greys have to stay where they are
void update(int x, int y, int w, int h);                            // shows the changed part
void updateAll();                                                   // with the full refresh of e-ink
bool connect();  // to a network, asks for one when there is none
bool download(const std::string& url, const std::string& path, std::string& error);
bool inverted();  // the reader shows everything turned over: its dark mode
void keyboard(const std::string& title, const std::string& start);  // the answer comes to App::typed
void close();
void systemPanel();  // opens the panel of the reader with the light, Wi-Fi and the clock
struct Time { int day = 0, hour = 12; };  // day: a number that grows; 0 when the clock is not set
Time now();
std::string version();  // of the application
std::string language();
std::string dataFile();  // the Slovak text, the others are beside it: bible-en.dat
std::string storage();  // root of the storage of the reader
}  // namespace pf
