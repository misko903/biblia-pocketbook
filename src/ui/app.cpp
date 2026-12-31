#include "app.h"

#include <algorithm>
#include <cstdlib>

#include "desktop.h"
#include "files.h"
#include "i18n.h"

namespace biblia {

namespace {
std::string dir() { return pf::storage() + "/system/biblia"; }
std::string stateFile() { return dir() + "/state.cfg"; }
const int FULL_EVERY = 6;  // updates of the display, against ghosts of the old pages
}

void App::start() {
    setLang(pf::language());
    makeDirs(dir());
    std::string text;
    if (!readFile(pf::dataFile(), text) || !bible_.load(std::move(text))) {
        logLine("the text cannot be read");
        screen_ = Screen::Broken;
        return;
    }
    loadStored();
    if (state_.opened) go(state_.place, false);
    if (prepareMenu()) window_ = Window::Note;
}

// Bookmarks have to survive a damaged file: it is put aside and the one from the last good start is used.
void App::loadStored() {
    const std::string path = stateFile(), backup = path + ".bak";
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
    std::string old;
    if (readFile(backup, old)) state_ = loadState(old, bible_);
}

void App::store() {
    if (screen_ == Screen::Broken) return;
    const std::string text = saveState(state_, bible_);
    if (text == stored_) return;
    if (writeFile(stateFile(), text)) stored_ = text;
    else logLine("cannot write the state");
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

int App::paragraph(int x, int y, int w, const std::string& s, int size, int maxLines, bool bold) {
    std::string line;
    int lines = 1;
    for (size_t from = 0; from < s.size();) {
        const size_t to = std::min(s.find(' ', from), s.size());
        const std::string word = s.substr(from, to - from), longer = line.empty() ? word : line + " " + word;
        if (!line.empty() && pf::textWidth(longer, u(size), bold) > w) {
            if (lines++ == maxLines) {
                while (!line.empty() && pf::textWidth(line + "…", u(size), bold) > w) line.resize(line.rfind(' ') == std::string::npos ? 0 : line.rfind(' '));
                line += "…";
                break;
            }
            text(x, y, line, size, LEFT, w, bold);
            y += u(size * 4 / 3);
            line = word;
        } else {
            line = longer;
        }
        from = to + 1;
    }
    text(x, y, line, size, LEFT, w, bold);
    return y + u(size * 4 / 3);
}

void App::arrow(int x, int y, int direction, std::function<void()> action) {
    drawIcon(direction < 0 ? Icon::Back : Icon::Next, x, y, u(44), 0, 255);
    buttons_.push_back({{x - u(60), y - u(45), u(120), u(90)}, std::move(action)});
}

void App::button(const Rect& r, const std::string& label, std::function<void()> action, bool chosen, int size, Icon icon) {
    box(r, 16, chosen ? 0 : 2, chosen ? 0 : 255, 90);
    const int grey = chosen ? 255 : 0, side = icon == Icon::None ? 0 : u(size * 5 / 4), gap = side ? u(18) : 0, room = r.w - u(24) - side - gap;
    const int w = std::min(room, pf::textWidth(label, u(size), chosen)), left = r.x + (r.w - w - side - gap) / 2, middle = r.y + r.h / 2;
    drawIcon(icon, left + side / 2, middle, side, grey, 255 - grey);
    text(left + side + gap + w / 2, middle, label, size, CENTER, room, chosen, grey);
    buttons_.push_back({r, std::move(action)});
}

// Left the cross that ends the application or the arrow back, right the settings.
void App::header(const std::string& title, bool closes) {
    const int w = pf::width(), y = u(52);
    if (closes) {
        drawIcon(Icon::Close, u(56), y, u(46), 0, 255);
        buttons_.push_back({{0, 0, u(120), u(101)}, [this] { home(); }});
    } else {
        arrow(u(56), y, -1, [this] { back(); });
    }
    if (screen_ != Screen::Settings && screen_ != Screen::About) {
        drawIcon(Icon::Settings, w - u(56), y, u(56), 0, 255);
        buttons_.push_back({{w - u(120), 0, u(120), u(101)}, [this] { menu(); }});
    }
    text(w / 2, y, title, 38, CENTER, w - u(440), true);
    pf::fill(0, u(101), w, std::max(1, u(2)), 0);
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
        case Screen::Books: drawBooks(); break;
        case Screen::Chapters: case Screen::Verses: drawNumbers(); break;
        case Screen::Reading: drawReading(); break;
        case Screen::Search: drawSearch(); break;
        case Screen::Marks: drawMarks(); break;
        case Screen::Settings: drawSettings(); break;
        case Screen::About: drawAbout(); break;
        case Screen::Broken: drawBroken(); break;
    }
    if (window_ != Window::None) drawWindow();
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
    const auto close = [this] { window_ = Window::None; draw(false); };
    const Rect r = {x, pf::height() / 2 - u(270), w, u(window_ == Window::Note ? 360 : 540)};
    box({r.x - u(10), r.y - u(10), r.w + u(20), r.h + u(20)}, 38, 0);  // white around it, apart from the text
    box(r, 28, 5);
    if (window_ == Window::Note) {
        paragraph(x + u(50), r.y + u(80), w - u(100), T("menu_added"), 36);
        button({x + u(50), r.y + r.h - u(130), w - u(100), u(90)}, T("close"), close);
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
    line(0, Icon::Bookmark, state_.bookmarked(p) ? "bookmark_remove" : "bookmark_add", [this, p, close] { state_.toggleBookmark(p); store(); close(); });
    line(1, Icon::Marker, state_.highlights.count(p) ? "highlight_remove" : "highlight_add", [this, p, close] { state_.toggleHighlight(p); store(); close(); });
    line(2, Icon::Close, "close", close);
}

void App::drawAbout() {
    header(T("about"), false);
    const int x = u(60), w = pf::width() - 2 * x;
    int y = u(170);
    drawIcon(Icon::Book, x + u(40), y, u(80), 0, 255);
    text(x + u(104), y, std::string(T("title")) + " " + pf::version(), 44, LEFT, w - u(104), true);
    y = paragraph(x, y + u(80), w, T("about_app"), 32) + u(30);
    text(x, y, T("about_text"), 36, LEFT, w, true);
    y = paragraph(x, y + u(60), w, T("about_translation"), 32) + u(10);
    y = paragraph(x, y, w, std::string(T("about_rights")) + " Spolok svätého Vojtecha, Trnava", 32) + u(10);
    y = paragraph(x, y, w, std::string(T("about_edition")) + " Peter Michalík, Zdenko Podobný, Viliam Púčik (spell.linux.sk/biblia-sk)", 32) + u(30);
    paragraph(x, y, w,
              "“Spolok Svätého Vojtecha, Trnava is owner of the publishing rights for texts of old testament and new testament in "
              "Slovak catholic translation. We grant permission for using this texts of Bible in computer viewing programms, "
              "internet online bibles and mobile devices, and publishing this installation files on the internet.”", 28);
}

void App::drawBroken() {
    header(T("title"), true);
    paragraph(u(60), u(200), pf::width() - u(120), T("text_missing"), 38);
}

// --- fingers and keys ------------------------------------------------------------------------

void App::press(int x, int) {
    held_ = false;
    pressedX_ = x;
}

void App::hold(int x, int y) {
    if (held_ || screen_ != Screen::Reading || window_ != Window::None) return;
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
    if (held_) {
        held_ = false;
        return;
    }
    if (from < 0) return;  // it went down on the keyboard or on something else over the application
    if (window_ == Window::None && std::abs(x - from) > pf::width() / 8) return turn(x < from ? 1 : -1);
    for (size_t i = 0; i < buttons_.size(); ++i)
        if (buttons_[i].r.has(x, y)) {
            const std::function<void()> action = buttons_[i].action;  // drawing replaces the buttons
            return action();
        }
    if (window_ != Window::None) {
        window_ = Window::None;
        draw(false);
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
    if (window_ != Window::None) return;
    if (screen_ == Screen::Reading) return turnPage(direction);
    if (screen_ != Screen::Search && screen_ != Screen::Marks) return;
    const int to = listPage_ + direction;
    if (to < 0 || to >= listPages_) return;
    listPage_ = to;
    draw(false);
}

void App::back() {
    if (window_ != Window::None) {
        window_ = Window::None;
        return draw(false);
    }
    const Screen reading = state_.opened ? Screen::Reading : Screen::Books;
    switch (screen_) {
        case Screen::Verses: return open(bible_.books()[chosen_.book].chapters.size() > 1 ? Screen::Chapters : Screen::Books);
        case Screen::Chapters: return open(Screen::Books);
        case Screen::Books: return state_.opened ? open(reading) : home();
        case Screen::Search: case Screen::Marks:
            if (state_.away) return comeBack();
            return open(reading);
        case Screen::Settings: return open(settingsFrom_);
        case Screen::About: return open(Screen::Settings);
        case Screen::Reading:
            if (list_ == Screen::Reading) return home();
            screen_ = list_;  // to the same page of the list
            list_ = Screen::Reading;
            return draw(false);
        case Screen::Broken: return home();
    }
}

void App::menu() {
    if (window_ != Window::None || screen_ == Screen::Broken || screen_ == Screen::Settings || screen_ == Screen::About) return;
    settingsFrom_ = screen_;
    open(Screen::Settings);
}

void App::home() {
    store();
    pf::close();
}

}  // namespace biblia
