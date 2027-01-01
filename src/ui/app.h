// The screens: reading, choosing a place, search, marked verses and settings.
#pragma once
#include <algorithm>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

#include "bible.h"
#include "daily.h"
#include "icons.h"
#include "layout.h"
#include "platform.h"
#include "search.h"
#include "state.h"

namespace biblia {

class App {
public:
    App() : search_(bible_) {}
    void start();                // once, before the first show
    void show();
    void redraw() { draw(true); }  // the dark mode was turned on or off
    void press(int x, int y);    // the finger went down,
    void hold(int x, int y);     // stays there,
    void tap(int x, int y);      // went up
    void typed(const std::string& text, bool confirmed);  // on the keyboard
    void back();                 // the keys
    void menu();
    void home();
    void previous() { turn(-1); }
    void next() { turn(1); }
    bool store();  // false when it cannot be written
    void exit() { store(); }  // too late to say anything

private:
    enum class Screen { Home, Books, Chapters, Verses, Reading, Search, Marks, Settings, Texts, Compare, About, Plan, Note, Broken };
    enum class Window { None, Verse, Message, Panel };
    enum Align { LEFT, CENTER, RIGHT };
    struct Rect {
        int x = 0, y = 0, w = 0, h = 0;
        bool has(int px, int py) const { return px >= x && px < x + w && py >= y && py < y + h; }
    };
    struct Button {
        Rect r;
        std::function<void()> action;
    };

    // app.cpp: drawing and moving between the screens
    int bottom() const { return pf::height() - u(124); }  // where the bar begins
    int u(int v) const { return v * unit_ / 1000; }  // of a display 1072 pixels wide
    void fill(const Rect& r, int grey) { pf::fill(r.x, r.y, r.w, r.h, grey); }
    void box(const Rect& r, int radius, int thick, int inside = 255, int line = 0, int outside = 255) { drawBox(r.x, r.y, r.w, r.h, u(radius), thick ? std::max(1, u(thick)) : 0, line, inside, outside); }
    int pill(int x, const std::string& label, int maxWidth, std::function<void()> action);  // in the header; returns its right edge
    void text(int x, int y, const std::string& s, int size, Align align, int maxWidth, bool bold = false, int grey = 0);
    int paragraph(int x, int y, int w, const std::string& s, int size, int maxLines = 100, bool bold = false);  // returns where the next line would be
    void arrow(int x, int y, int direction, std::function<void()> action);
    void button(const Rect& r, const std::string& label, std::function<void()> action, bool chosen = false, int size = 34, Icon icon = Icon::None);
    void header(const std::string& title, bool closes);
    void drawBar();  // at the bottom of every screen: the way to the main ones
    void draw(bool full);
    std::vector<std::string> wrapped(const std::string& s, int size, int w, bool bold) const;  // into lines
    std::string shortened(std::string s, int size, int width) const;
    void drawWindow();
    void drawTab();        // at the upper edge: the panel of the reader can be pulled down here
    void drawPanelHint();  // says it once
    void drawBroken();
    void open(Screen s);
    static std::string dir();  // of the stored state
    void turn(int direction);
    void loadStored();
    bool save(bool written = true);  // stores, and says it once when that fails; after drawing
    std::vector<Place> marksOf(const Place& p, bool highlights) const;
    void toggle(const Place& p, bool highlights);  // a mark
    Place nearest(const Place& p) const { return placeIn(bible_, p, bible_.info().vulgate); }  // of a mark
    bool prepareMenu();  // true when the entry in the menu of the reader is new

    // home.cpp
    void drawHome();
    int drawDaily(int y, int day);  // its verse, or the line that shows it again; returns where the next card begins
    int card(int y, int h, const std::string& name, const std::string& title, const std::string& words, std::function<void()> action);

    // plan.cpp
    void drawPlan();
    int drawToday(int y);          // the card of the plan on the home screen
    void readPlan();
    void askPlanRead();            // at the end of the reading of the day
    void movePlan(int day, bool read);  // to another day; read when the one before was read today
    void leavePlan();              // back to the other place of reading, if it was being read

    // reader.cpp
    void drawReading();
    void layout();
    void go(const Place& p, bool marked, int word = 0);
    void lookAt(const Place& p);  // from a list; the place of reading is kept
    void comeBack();              // to it
    void turnPage(int direction);
    int verseAt(int x, int y) const;  // -1 when there is none
    int fontSize() const;
    int lineHeight() const;
    int top() const { return u(118); }

    // notes.cpp
    const Place* noteOf(const Place& p) const;  // where the note of this verse is stored, or null
    void openNote(const Place& p);
    void writeNote(const Place& p);
    void noteTyped(const std::string& words);
    void askNoteDelete();
    void drawNote();
    void drawNoteMarks();

    // picker.cpp
    void drawBooks();
    void drawNumbers();  // chapters or verses
    void chooseBook(int book);
    void chooseChapter(int chapter);

    // texts.cpp
    static std::string textFile(const std::string& id);
    bool loadText(const std::string& id);
    void chooseText();  // the first one to be read
    void changeText(const std::string& id);
    void drawTexts();
    void compare(const Place& p);
    void drawCompare();

    // about.cpp
    void drawAbout();
    void say(const std::string& words, const char* action = nullptr, std::function<void()> run = nullptr);
    void lookForUpdate();
    void install(const std::string& url, const std::string& sha256);

    // lists.cpp
    void drawSearch();
    void drawMarks();
    void drawSettings();
    void drawPlaces(const std::vector<Place>& places, int top, const std::string& count, const std::string& none, bool notes = false);  // from the top; notes: with them in the place of the verses
    void runSearch(const std::string& query);
    Scope scope() const;

    Bible bible_;
    Search search_;
    State state_;
    std::string text_ = "sk";  // the translation that is read
    std::string stored_;  // as it is in the file
    Screen screen_ = Screen::Books, settingsFrom_ = Screen::Books;
    Screen list_ = Screen::Reading;  // Search or Marks when the verse was opened from there
    Screen lastList_ = Screen::Reading;  // whose page listPage_ is
    Window window_ = Window::None;
    std::vector<Button> buttons_;
    std::string note_;                 // the text of Window::Message
    const char* noteAction_ = nullptr;
    std::function<void()> noteRun_;
    bool busy_ = false, confirmed_ = false;  // waiting for the network; this version has started well
    int unit_ = 1000;
    int pressedX_ = -1, pressedY_ = -1;
    bool held_ = false;

    std::vector<Page> pages_;
    int page_ = 0, quick_ = 0;   // quick_: updates since the last full one
    int marked_ = -1, window_verse_ = 0;  // the verse that was asked for; the one of the open window
    std::unordered_map<std::string, int> widths_[2];
    int measured_ = 0;           // the size of the letters in widths_

    Place chosen_;               // in the picker
    std::string query_, message_;
    Found found_;
    int scope_ = 0, listPage_ = 0, listPages_ = 1;
    int book_ = -1;              // its name was typed
    struct Version { std::string id, title, label, words; };
    std::vector<Version> versions_;  // of the compared verse
    int version_ = 0;            // the first one on the page,
    std::vector<int> versionPages_;  // and that of every page
    Place compared_;
    Screen comparedFrom_ = Screen::Reading, textsFrom_ = Screen::Settings;  // where the arrow back leads
    Screen shown_ = Screen::Books;
    bool warned_ = false;        // that the state cannot be written
    int marks_ = 0;              // Marks shows bookmarks, highlighted verses or notes
    Place noteAt_;               // the note that is open or being written
    Screen noteFrom_ = Screen::Reading;
    int notePage_ = 0, notePages_ = 1;
    bool writing_ = false;       // the keyboard was opened for a note, not for the search
};

}  // namespace biblia
