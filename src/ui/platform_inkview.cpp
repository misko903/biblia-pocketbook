// The application on the reader.
#include <ctime>
#include <dlfcn.h>
#include <inkview.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <map>

#include "app.h"
#include "files.h"
#include "platform.h"

namespace {

biblia::App* app = nullptr;

const int INVERTED = 268;  // EVT_SCREEN_INVERSION_MODE_CHANGED, not in the SDK used here

int colour(int grey) { return grey * 0x010101; }

ifont* font(int size, bool bold) {
    static std::map<std::pair<int, bool>, ifont*> fonts;
    ifont*& f = fonts[std::make_pair(size, bold)];
    if (!f) f = OpenFont(bold ? DEFAULTFONTB : DEFAULTFONT, size, 1);
    return f;
}

// Firmware 6.8 and newer turns the display over in the dark mode, but only for applications that say they can bear it.
// Looked up at run time: older firmware does not have these functions.
void allowDarkMode() {
    const auto allow = reinterpret_cast<void (*)(int)>(dlsym(RTLD_DEFAULT, "IvSetAppCapability"));
    if (allow && dlsym(RTLD_DEFAULT, "IvGetScreenModeInversion")) allow(1 << 0);  // APP_CAPABILITY_SUPPORT_SCREEN_INVERSION
}

// The answer of the keyboard is handed over after it has closed, else it would lie over the new screen.
constexpr int LETTERS = 1000;  // whether the firmware counts letters or bytes is not known, so there is room for both
char typed[4 * LETTERS + 1];
std::string answer;
bool confirmed = false, asking = false, hidden = false;  // asking: the keyboard is open
void answerProc() {
    asking = false;
    if (app) app->typed(answer, confirmed);
}
void keyboardProc(char* text) {  // null when cancelled
    confirmed = text != nullptr;
    answer = text ? text : "";
    SetHardTimer("biblia_typed", answerProc, 150);
}

int handler(int type, int par1, int par2) {
    if (type == EVT_INIT) {
        allowDarkMode();
        SetPanelType(PANEL_DISABLED);  // the whole display, as the chess
        app = new biblia::App();
        app->start();
        logLine("start " + pf::version() + ", " + std::to_string(ScreenWidth()) + "x" + std::to_string(ScreenHeight()) + ", " + pf::language() + (pf::inverted() ? ", dark" : ""));
    }
    if (!app) return 0;
    switch (type) {
        case EVT_CONTROL_PANEL_ABOUT_TO_OPEN: logLine("system panel opens"); break;
        case EVT_SHOW: hidden = false; app->show(); break;
        case INVERTED:  // the reader turns over what is on the display itself; a drawing would cover the keyboard or another program
            if (asking) FullUpdate();
            else if (!hidden) app->redraw();
            break;
        case EVT_POINTERDOWN: app->press(par1, par2); break;
        case EVT_POINTERLONG: app->hold(par1, par2); break;
        case EVT_POINTERUP: app->tap(par1, par2); break;
        case EVT_HIDE: hidden = true; app->store(); break;
        case EVT_BACKGROUND: app->store(); break;
        case EVT_KEYPRESS:
            switch (par1) {
                case IV_KEY_BACK: app->back(); return 1;
                case IV_KEY_MENU: app->menu(); return 1;
                case IV_KEY_HOME: app->home(); return 1;
                case IV_KEY_PREV: case IV_KEY_PREV2: case IV_KEY_LEFT: app->previous(); return 1;
                case IV_KEY_NEXT: case IV_KEY_NEXT2: case IV_KEY_RIGHT: app->next(); return 1;
                default: return 0;
            }
        case EVT_EXIT:
            ClearTimer(answerProc);
            app->exit();  // not deleted: CloseApp may come here from inside of its own function
            break;
        default: break;
    }
    return 0;
}

}  // namespace

namespace pf {
int width() { return ScreenWidth(); }
int height() { return ScreenHeight(); }
void fill(int x, int y, int w, int h, int grey) { FillArea(x, y, w, h, colour(grey)); }
int textWidth(const std::string& s, int size, bool bold) {
    SetFont(font(size, bold), BLACK);
    return StringWidth(s.c_str());
}
void text(int x, int y, const std::string& s, int size, int grey, bool bold) {
    const int w = textWidth(s, size, bold);
    SetFont(font(size, bold), colour(grey));
    DrawTextRect(x, y - size, w + size, 2 * size, s.c_str(), ALIGN_LEFT | VALIGN_MIDDLE);
}
void image(int x, int y, int w, int h, const std::vector<unsigned char>& greys) {
    // a memory of its own for every picture, that stays: what the firmware does with it later is not known
    static std::map<const unsigned char*, std::vector<unsigned char>> bitmaps;
    std::vector<unsigned char>& memory = bitmaps[greys.data()];
    memory.resize(sizeof(ibitmap) + greys.size());
    ibitmap* b = reinterpret_cast<ibitmap*>(memory.data());
    b->width = b->scanline = static_cast<unsigned short>(w);
    b->height = static_cast<unsigned short>(h);
    b->depth = 8;
    std::memcpy(b->data, greys.data(), greys.size());
    DrawBitmap(x, y, b);
}
void update(int x, int y, int w, int h) { PartialUpdate(x, y, w, h); }
void updateAll() { FullUpdate(); }
bool inverted() {
    static const auto get = reinterpret_cast<bool (*)()>(dlsym(RTLD_DEFAULT, "IvGetScreenModeInversion"));
    return get && get();
}
void keyboard(const std::string& title, const std::string& start) {
    size_t n = std::min(start.size(), sizeof typed - 1);
    while (n && n < start.size() && (static_cast<unsigned char>(start[n]) & 0xC0) == 0x80) --n;  // whole letters
    std::memcpy(typed, start.data(), n);
    typed[n] = 0;
    static std::string shown;
    shown = title;
    asking = true;
    OpenKeyboard(shown.c_str(), typed, LETTERS, KBD_NORMAL, keyboardProc);
}
void close() { CloseApp(); }
std::string version() {
    // a string of its own: the market reads the installed version from the program
    static const char* const volatile text = BIBLIA_VERSION;
    return text;
}
// The strip of the reader is off, so that it takes no room; its panel lies over the application and goes away again.
void systemPanel() {
    const auto open = reinterpret_cast<void (*)(control_panel*)>(dlsym(RTLD_DEFAULT, "OpenControlPanel"));
    logLine(open ? "system panel" : "system panel: not in this firmware");
    if (!open) return;
    static control_panel none = {0};
    open(&none);
}
Time now() {
    const std::time_t t = std::time(nullptr);
    const std::tm* l = std::localtime(&t);
    if (!l || l->tm_year < 125) return {};
    const int y = 1900 + l->tm_year - 1;
    return {y * 365 + y / 4 - y / 100 + y / 400 + l->tm_yday + 1, l->tm_hour};
}
std::string language() {
    const char* l = currentLang();
    return l ? l : "en";
}
std::string dataFile() { return storage() + "/applications/biblia/bible.dat"; }
std::string storage() { return "/mnt/ext1"; }
}  // namespace pf

int main(int argc, char** argv) {
    if (argc == 2 && !std::strcmp(argv[1], "--check")) return 0;  // the launcher asks if the libraries load
    InkViewMain(handler);
    return 0;
}
