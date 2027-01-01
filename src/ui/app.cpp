#include "app.h"

#include <algorithm>
#include <cstdlib>
#include <iterator>

#include "desktop.h"
#include "files.h"
#include "i18n.h"
#include "update.h"

namespace biblia {

namespace {
const int FULL_EVERY = 6;  // updates of the display, against ghosts of the old pages
}

std::string App::dir() { return pf::storage() + "/system/biblia"; }

void App::start() {
    setLang(pf::language());
    makeDirs(dir());
    chooseText();
    if (!loadText(text_) && !loadText("sk")) {
        logLine("the text cannot be read");
        screen_ = Screen::Broken;
        return;
    }
    loadStored();
    if (state_.opened) go(state_.place, false);
    const int day = pf::now().day;
    if (day && state_.day != day && (!state_.verseHidden || state_.plan >= 0)) screen_ = Screen::Home;  // the first time today
    state_.day = day;
    if (prepareMenu()) window_ = Window::Message, note_ = T("menu_added");
    else if (!state_.panelShown) window_ = Window::Panel, state_.panelShown = true;
}

// Bookmarks have to survive a damaged file: it is put aside and the one from the last good start is used.
void App::loadStored() {
    const std::string path = dir() + "/state.cfg", backup = path + ".bak";
    if (fileExists(path)) {
        bool whole = false;
        if (readFile(path, stored_)) state_ = loadState(stored_, bible_, &whole);
        if (whole) {
            std::string old;
            if ((!readFile(backup, old) || old != stored_) && !writeFile(backup, stored_)) logLine("no copy of the state");
            return;
        }
        logLine("the stored state is damaged");
        moveFile(path, path + ".bad");
    }
    stored_.clear();
    state_ = State();
    std::string old;
    if (readFile(backup, old)) state_ = loadState(old, bible_);
}

void App::show() {
    draw(true);
    if (confirmed_ || screen_ == Screen::Broken) return;
    confirmed_ = true;
    confirmUpdate(pf::storage() + "/applications/biblia");
}

bool App::store() {
    if (screen_ == Screen::Broken) return true;
    const std::string text = saveState(state_, bible_);
    if (text == stored_) return true;
    if (!writeFile(dir() + "/state.cfg", text)) {
        logLine("cannot write the state");
        return false;
    }
    stored_ = text;
    return true;
}

bool App::save(bool written) {
    if (store() && written) {
        warned_ = false;
        return true;
    }
    if (!warned_) say(T("save_failed"));
    warned_ = true;
    return false;
}

// The entry in the menu; view.json as it was before the first change stays as view.json.biblia.bak.
bool App::prepareMenu() {
    const std::string path = pf::storage() + "/system/config/desktop/view.json", backup = path + ".biblia.bak";
    std::string text, out, old;
    if (!readFile(path, text) || !addMenuEntry(text, T("title"), out)) return false;
    if (!readFile(backup, old) && !writeFile(backup, text)) {
        logLine("menu: no backup, not changed");
        return false;
    }
    const bool ok = writeFile(path, out);
    logLine(ok ? "menu: changed" : "menu: write failed");
    return ok && text.find("\"U_biblia\"") == std::string::npos;
}

// --- drawing ---------------------------------------------------------------------------------

void App::text(int x, int y, const std::string& s, int size, Align align, int maxWidth, bool bold, int grey) {
    size = u(size);
    int w = pf::textWidth(s, size, bold);
    while (w > maxWidth && size > 10) w = pf::textWidth(s, --size, bold);
    pf::text(align == CENTER ? x - w / 2 : align == RIGHT ? x - w : x, y, s, size, grey, bold);
}

std::string App::shortened(std::string s, int size, int width) const {
    if (pf::textWidth(s, u(size)) <= width) return s;
    while (!s.empty() && pf::textWidth(s + "…", u(size)) > width) {
        while (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xC0) == 0x80) s.pop_back();  // whole letters
        if (!s.empty()) s.pop_back();
    }
    return s + "…";
}

std::vector<std::string> App::wrapped(const std::string& s, int size, int w, bool bold) const {
    std::vector<std::string> lines;
    std::string line;
    for (size_t from = 0; from < s.size();) {
        const size_t to = std::min(s.find(' ', from), s.size());
        std::string word = s.substr(from, to - from);
        const std::string longer = line.empty() ? word : line + " " + word;
        if (!line.empty() && pf::textWidth(longer, u(size), bold) > w) {
            lines.push_back(line);
            line = word;
        } else {
            line = longer;
        }
        while (line.size() == word.size() && pf::textWidth(line, u(size), bold) > w) {  // a word wider than a line, as many letters as fit
            const auto letterEnd = [&](size_t i) {
                do ++i; while (i < line.size() && (static_cast<unsigned char>(line[i]) & 0xC0) == 0x80);
                return i;
            };
            size_t cut = letterEnd(0);
            for (size_t next = letterEnd(cut); next < line.size() && pf::textWidth(line.substr(0, next), u(size), bold) <= w; next = letterEnd(next)) cut = next;
            if (cut >= line.size()) break;
            lines.push_back(line.substr(0, cut));
            line.erase(0, cut);
            word = line;
        }
        from = to + 1;
    }
    lines.push_back(line);
    return lines;
}

int App::paragraph(int x, int y, int w, const std::string& s, int size, int maxLines, bool bold) {
    std::vector<std::string> lines = wrapped(s, size, w, bold);
    if (static_cast<int>(lines.size()) > maxLines) {
        lines.resize(maxLines);
        std::string& line = lines.back();
        while (!line.empty() && pf::textWidth(line + "…", u(size), bold) > w) line.resize(line.rfind(' ') == std::string::npos ? 0 : line.rfind(' '));
        line += "…";
    }
    for (const std::string& line : lines) {
        text(x, y, line, size, LEFT, w, bold);
        y += u(size * 4 / 3);
    }
    return y;
}

void App::arrow(int x, int y, int direction, std::function<void()> action) {
    drawIcon(direction < 0 ? Icon::Back : Icon::Next, x, y, u(44), 0, 255);
    buttons_.push_back({{x - u(60), y - u(45), u(120), u(90)}, std::move(action)});
}

void App::button(const Rect& r, const std::string& label, std::function<void()> action, bool chosen, int size, Icon icon) {
    box(r, 16, chosen ? 0 : 3, chosen ? 0 : 255);
    const int grey = chosen ? 255 : 0, side = icon == Icon::None ? 0 : u(size * 5 / 4), gap = side ? u(18) : 0, room = r.w - u(24) - side - gap;
    const int w = std::min(room, pf::textWidth(label, u(size), chosen)), left = r.x + (r.w - w - side - gap) / 2, middle = r.y + r.h / 2;
    drawIcon(icon, left + side / 2, middle, side, grey, 255 - grey);
    text(left + side + gap + w / 2, middle, label, size, CENTER, room, chosen, grey);
    buttons_.push_back({r, std::move(action)});
}

// Left the cross that ends the application or the arrow back.
void App::header(const std::string& title, bool closes) {
    const int w = pf::width(), y = u(57);
    drawTab();
    if (closes) {
        drawIcon(Icon::Close, u(56), y, u(46), 0, 255);
        buttons_.push_back({{0, 0, u(120), u(101)}, [this] { home(); }});
    } else {
        arrow(u(56), y, -1, [this] { back(); });
    }
    text(w / 2, y, title, 38, CENTER, w - u(440), true);
    pf::fill(0, u(101), w, std::max(1, u(2)), 0);
}

void App::drawTab() {
    const int middle = pf::width() / 2, h = u(23), half = u(22), thick = std::max(2, u(5)), grey = 170;
    const Rect r = {middle - u(75), 0, u(150), h};
    box(r, 12, 0, grey);
    fill({r.x, 0, r.w, h / 2}, grey);  // it hangs from the edge
    for (int i = -half; i <= half; ++i) pf::fill(middle + i, u(4) + (half - std::abs(i)) / 2, 1, thick, 255);
    buttons_.push_back({{r.x, 0, r.w, u(30)}, [] { pf::systemPanel(); }});
}

void App::drawPanelHint() {
    const int w = u(860), x = (pf::width() - w) / 2, y = u(132), middle = pf::width() / 2, tip = u(24), line = u(50);
    const std::vector<std::string> lines = wrapped(T("panel_hint"), 36, w - u(100), false);
    const Rect r = {x, y, w, u(190) + line * static_cast<int>(lines.size())};
    box({r.x - u(10), r.y - u(10), r.w + u(20), r.h + u(20)}, 38, 0);  // white around it, apart from the text
    box(r, 28, 0, 0);
    for (int i = 0; i < tip; ++i) pf::fill(middle - i, y - tip + i, 2 * i + 1, 1, 0);  // points to the tab
    for (size_t i = 0; i < lines.size(); ++i) text(middle, y + u(62) + line * static_cast<int>(i), lines[i], 36, CENTER, w - u(100), false, 255);
    const Rect b = {middle - u(170), r.y + r.h - u(120), u(340), u(80)};
    box(b, 40, 0, 255, 0, 0);
    text(middle, b.y + b.h / 2, T("close"), 34, CENTER, b.w - u(40), true);
    buttons_.push_back({b, [this] { back(); }});
}

int App::pill(int x, const std::string& label, int maxWidth, std::function<void()> action) {
    const int w = std::min(maxWidth, pf::textWidth(label, u(36), true) + u(56));
    box({x, u(28), w, u(64)}, 32, 3);
    text(x + w / 2, u(59), label, 36, CENTER, w - u(40), true);
    buttons_.push_back({{x, 0, w, u(101)}, std::move(action)});
    return x + w;
}

void App::drawBar() {
    struct Item { Icon icon; std::string name; bool here; std::function<void()> action; };
    const auto in = [this](std::initializer_list<Screen> screens) { return std::find(screens.begin(), screens.end(), screen_) != screens.end(); };
    const auto list = [this](Screen s) { return [this, s] { if (screen_ != Screen::Search && screen_ != Screen::Marks) list_ = Screen::Reading; open(s); }; };
    const bool returns = screen_ == Screen::Reading && state_.away;  // to the place of reading
    const bool texts = screen_ == Screen::Texts, home = in({Screen::Home, Screen::Plan}) || (screen_ == Screen::Compare && comparedFrom_ == Screen::Home);
    const bool marks = screen_ == Screen::Marks || (screen_ == Screen::Note && noteFrom_ == Screen::Marks);
    const bool settings = in({Screen::Settings, Screen::About}) || (texts && textsFrom_ == Screen::Settings);
    std::vector<Item> items;
    items.push_back({Icon::Home, T("home"), home, [this] { list_ = Screen::Reading; open(Screen::Home); }});
    if (returns) items.push_back({Icon::Return, label(bible_, state_.origin, true), true, [this] { comeBack(); }});
    else items.push_back({Icon::Book, T("title"), !home && !settings && !marks && !in({Screen::Search}), [this] { list_ = Screen::Reading; open(state_.opened ? Screen::Reading : Screen::Books); }});
    items.push_back({Icon::Bookmark, T("marks"), marks, list(Screen::Marks)});
    items.push_back({Icon::Search, T("search"), in({Screen::Search}), list(Screen::Search)});
    items.push_back({Icon::Settings, T("settings"), settings, [this, settings, texts] {
        if (!settings) settingsFrom_ = texts ? Screen::Reading : screen_;
        open(Screen::Settings);
    }});
    const int y = bottom(), n = static_cast<int>(items.size());
    pf::fill(0, y, pf::width(), std::max(1, u(2)), 0);
    for (int i = 0; i < n; ++i) {
        const int x = pf::width() * i / n, w = pf::width() * (i + 1) / n - x, middle = x + w / 2;
        if (items[i].here && items[i].icon != Icon::Return) pf::fill(x + u(24), y, w - u(48), u(8), 0);
        drawIcon(items[i].icon, middle, y + u(46), u(50), 0, 255);
        text(middle, y + u(95), items[i].name, 27, CENTER, w - u(16), items[i].here);
        buttons_.push_back({{x, y, w, pf::height() - y}, items[i].action});
    }
}

void App::draw(bool full) {
    const int unit = std::min(pf::width() * 1000 / 1072, pf::height() * 1000 / 1448);
    if (unit != unit_ || (pages_.empty() && state_.opened)) {
        unit_ = unit;
        layout();
    }
    buttons_.clear();
    pf::fill(0, 0, pf::width(), pf::height(), 255);
    switch (screen_) {
        case Screen::Home: drawHome(); break;
        case Screen::Books: drawBooks(); break;
        case Screen::Chapters: case Screen::Verses: drawNumbers(); break;
        case Screen::Reading: drawReading(); break;
        case Screen::Search: drawSearch(); break;
        case Screen::Marks: drawMarks(); break;
        case Screen::Settings: drawSettings(); break;
        case Screen::Texts: drawTexts(); break;
        case Screen::Compare: drawCompare(); break;
        case Screen::About: drawAbout(); break;
        case Screen::Plan: drawPlan(); break;
        case Screen::Note: drawNote(); break;
        case Screen::Broken: drawBroken(); break;
    }
    if (screen_ != Screen::Broken) drawBar();
    if (window_ != Window::None) drawWindow();
    full = full || (shown_ == Screen::Home && screen_ != Screen::Home);  // after the large black card
    shown_ = screen_;
    if (full || ++quick_ >= FULL_EVERY) {
        quick_ = 0;
        pf::updateAll();
    } else {
        pf::update(0, 0, pf::width(), pf::height());
    }
}

void App::drawWindow() {
    const int w = u(860), x = (pf::width() - w) / 2;
    buttons_.clear();  // nothing under the window can be tapped
    if (window_ == Window::Panel) return drawPanelHint();
    const auto close = [this] { window_ = Window::None; draw(false); };
    const Rect r = {x, pf::height() / 2 - u(window_ == Window::Message ? 270 : 400), w, u(window_ == Window::Message ? 400 : 800)};
    box({r.x - u(10), r.y - u(10), r.w + u(20), r.h + u(20)}, 38, 0);  // white around it, apart from the text
    box(r, 28, 5);
    if (window_ == Window::Message) {
        paragraph(x + u(50), r.y + u(80), w - u(100), note_, 36);
        const Rect b = {x + u(50), r.y + r.h - u(130), w - u(100), u(90)};
        if (busy_) return;  // nothing to choose yet
        if (!noteAction_) return button(b, T("close"), close);
        button({b.x, b.y, b.w / 2 - u(10), b.h}, T("close"), close);
        button({b.x + b.w / 2 + u(10), b.y, b.w - b.w / 2 - u(10), b.h}, T(noteAction_), [this] {
            const auto run = noteRun_;  // it changes the window
            run();
        }, true);
        return;
    }
    const Place p = {state_.place.book, state_.place.chapter, window_verse_};
    text(pf::width() / 2, r.y + u(70), label(bible_, p, true), 42, CENTER, w - u(100), true);
    const auto line = [&](int i, Icon icon, const char* key, std::function<void()> action) {
        const Rect b = {x + u(50), r.y + u(130 + 130 * i), w - u(100), u(100)};
        pf::fill(b.x, b.y - u(15), b.w, std::max(1, u(2)), 160);
        drawIcon(icon, b.x + u(40), b.y + b.h / 2, u(52), 0, 255);
        text(b.x + u(100), b.y + b.h / 2, T(key), 36, LEFT, b.w - u(110));
        buttons_.push_back({b, std::move(action)});
    };
    line(0, Icon::Bookmark, marksOf(p, false).empty() ? "bookmark_add" : "bookmark_remove", [this, p, close] { toggle(p, false); close(); save(); });
    line(1, Icon::Marker, marksOf(p, true).empty() ? "highlight_add" : "highlight_remove", [this, p, close] { toggle(p, true); close(); save(); });
    const Place* const note = noteOf(p);
    if (note) line(2, Icon::Note, "note_show", [this, at = *note] { openNote(at); });
    else line(2, Icon::Note, "note_add", [this, p] { writeNote(p); });
    line(3, Icon::Book, "compare", [this, p] { compare(p); });
    line(4, Icon::Close, "close", close);
}

// A mark of a verse that this translation does not have belongs to the nearest one.
std::vector<Place> App::marksOf(const Place& p, bool highlights) const {
    std::vector<Place> out;
    if (highlights) std::copy_if(state_.highlights.begin(), state_.highlights.end(), std::back_inserter(out), [&](const Place& m) { return nearest(m) == p; });
    else std::copy_if(state_.bookmarks.begin(), state_.bookmarks.end(), std::back_inserter(out), [&](const Place& m) { return nearest(m) == p; });
    return out;
}

void App::toggle(const Place& p, bool highlights) {
    std::vector<Place> marks = marksOf(p, highlights);
    if (marks.empty()) marks.push_back(p);
    for (const Place& m : marks) highlights ? state_.toggleHighlight(m) : state_.toggleBookmark(m);
}

void App::drawBroken() {
    header(T("title"), true);
    paragraph(u(60), u(200), pf::width() - u(120), T("text_missing"), 38);
}

// --- fingers and keys ------------------------------------------------------------------------

void App::press(int x, int y) {
    held_ = false;
    pressedX_ = x;
    pressedY_ = y;
}

void App::hold(int x, int y) {
    if (busy_ || held_ || screen_ != Screen::Reading || window_ != Window::None) return;
    if (y < top() || y >= bottom()) return;
    held_ = true;  // the finger going up belongs to this
    const int verse = verseAt(x, y);
    if (verse < 0) return;
    window_verse_ = verse;
    window_ = Window::Verse;
    draw(false);
}

void App::tap(int x, int y) {
    const int from = pressedX_;
    pressedX_ = -1;
    if (busy_) return;
    if (held_) {
        held_ = false;
        return;
    }
    if (from < 0) return;  // it went down on the keyboard or on something else over the application
    const bool pulled = pressedY_ < top() && y - pressedY_ > pf::height() / 20 && y - pressedY_ > std::abs(x - from);
    if (pulled && window_ == Window::Panel) back();  // just as it says
    if (pulled && window_ == Window::None) return pf::systemPanel();
    if (window_ == Window::None && std::abs(x - from) > pf::width() / 8) return turn(x < from ? 1 : -1);
    for (size_t i = 0; i < buttons_.size(); ++i)
        if (buttons_[i].r.has(x, y)) {
            const std::function<void()> action = buttons_[i].action;  // drawing replaces the buttons
            return action();
        }
    if (window_ != Window::None) {
        window_ = Window::None;
        draw(false);
    } else if (y < u(101)) {
        pf::systemPanel();
    } else if (screen_ == Screen::Reading && y >= top() && y < bottom()) {
        turn(x < pf::width() / 3 ? -1 : 1);
    }
}

void App::open(Screen s) {
    window_ = Window::None;
    screen_ = s;
    if ((s == Screen::Search || s == Screen::Marks) && s != lastList_) lastList_ = s, listPage_ = 0;
    draw(false);
}

void App::turn(int direction) {
    if (window_ == Window::Panel) return back();
    if (busy_ || window_ != Window::None) return;
    if (screen_ == Screen::Reading) return turnPage(direction);
    if (screen_ == Screen::Note) {
        const int to = notePage_ + direction;
        if (to < 0 || to >= notePages_) return;
        notePage_ = to;
        return draw(false);
    }
    if (screen_ == Screen::Compare) {
        const auto at = std::find(versionPages_.begin(), versionPages_.end(), version_) - versionPages_.begin() + direction;
        if (at < 0 || at >= static_cast<int>(versionPages_.size())) return;
        version_ = versionPages_[at];
        return draw(false);
    }
    if (screen_ != Screen::Search && screen_ != Screen::Marks) return;
    const int to = listPage_ + direction;
    if (to < 0 || to >= listPages_) return;
    listPage_ = to;
    draw(false);
}

void App::back() {
    if (busy_) return;
    if (window_ != Window::None) {
        window_ = Window::None;
        return draw(false);
    }
    const Screen reading = state_.opened ? Screen::Reading : Screen::Books;
    switch (screen_) {
        case Screen::Home: return home();
        case Screen::Verses: return open(bible_.books()[chosen_.book].chapters.size() > 1 ? Screen::Chapters : Screen::Books);
        case Screen::Chapters: return open(Screen::Books);
        case Screen::Books: return state_.opened ? open(reading) : home();
        case Screen::Search: case Screen::Marks:
            if (state_.away) return comeBack();
            return open(reading);
        case Screen::Settings: return open(settingsFrom_);
        case Screen::About: return open(Screen::Settings);
        case Screen::Plan: return open(Screen::Home);
        case Screen::Texts: return open(textsFrom_);
        case Screen::Compare: return open(comparedFrom_);
        case Screen::Note: return open(noteFrom_);
        case Screen::Reading:
            if (list_ == Screen::Reading) return home();
            screen_ = list_;  // to the same page of the list
            list_ = Screen::Reading;
            return draw(false);
        case Screen::Broken: return home();
    }
}

void App::menu() {
    if (window_ != Window::None || screen_ == Screen::Broken || screen_ == Screen::Settings || screen_ == Screen::Texts || screen_ == Screen::About) return;
    settingsFrom_ = screen_;
    open(Screen::Settings);
}

void App::home() {
    if (busy_) return;
    const bool known = warned_;
    if (!save() && !known) return;  // ends when it is tapped again
    pf::close();
}

}  // namespace biblia
