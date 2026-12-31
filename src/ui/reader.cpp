// Reading: a chapter in pages.
#include <algorithm>

#include "app.h"
#include "i18n.h"

namespace biblia {

int App::fontSize() const {
    static const int sizes[State::FONTS] = {28, 32, 36, 40, 45, 51, 58, 66};
    return u(sizes[state_.fontSize]);
}
int App::lineHeight() const { return fontSize() * (120 + 18 * state_.spacing) / 100; }

void App::layout() {
    if (!bible_.valid(state_.place)) return;
    const int size = fontSize();
    if (measured_ != size) {
        for (auto& w : widths_) w.clear();
        measured_ = size;
    }
    const Measure measure = [&](const std::string& word, bool number) {
        const auto known = widths_[number].find(word);
        if (known != widths_[number].end()) return known->second;
        return widths_[number][word] = pf::textWidth(word, number ? size * 6 / 10 : size, number);
    };
    const LayoutSpec spec = {pf::width() - 2 * u(56), bottom() - top() - u(10), lineHeight(), size * 27 / 100, u(110)};
    pages_ = layoutChapter(bible_.books()[state_.place.book].chapters[state_.place.chapter], spec, measure);
    page_ = pageOfVerse(pages_, state_.place.verse);
}

void App::go(const Place& p, bool marked) {
    state_.place = p;
    state_.opened = true;
    marked_ = marked ? p.verse : -1;
    screen_ = Screen::Reading;
    window_ = Window::None;
    layout();
}

void App::lookAt(const Place& p) {
    if (state_.opened && !state_.away) state_.origin = state_.place, state_.away = true;
    list_ = screen_;
    go(p, true);
    if (state_.origin == p) state_.away = false;
}

void App::comeBack() {
    state_.away = false;
    list_ = Screen::Reading;
    go(state_.origin, false);
    draw(false);
    store();
}

void App::turnPage(int direction) {
    marked_ = -1;
    const auto& books = bible_.books();
    Place& p = state_.place;
    const int to = page_ + direction;
    if (to >= 0 && to < static_cast<int>(pages_.size())) {
        page_ = to;
    } else {
        Place other = {p.book, p.chapter + direction, 0};
        if (other.chapter < 0 && --other.book >= 0) other.chapter = static_cast<int>(books[other.book].chapters.size()) - 1;
        else if (other.chapter >= static_cast<int>(books[p.book].chapters.size())) other = {p.book + 1, 0, 0};
        if (!bible_.valid(other)) return;  // the beginning or the end of the Bible
        p = other;
        state_.away = false;  // the reading goes on here
        layout();
        page_ = direction > 0 ? 0 : static_cast<int>(pages_.size()) - 1;
    }
    // the first verse that begins on the page: another size of letters stays with it
    const Page& page = pages_[page_];
    p.verse = page.firstVerse;
    for (const Piece& k : page.pieces)
        if (k.number) {
            p.verse = k.verse;
            break;
        }
    draw(false);
    store();  // the page does not wait for it
}

int App::verseAt(int x, int y) const {
    const int line = lineHeight();
    int best = -1, distance = 0;
    x -= u(56);
    y -= top();
    if (page_ >= static_cast<int>(pages_.size())) return -1;
    for (const Piece& k : pages_[page_].pieces) {
        if (y < k.y - line / 2 || y >= k.y + line / 2) continue;
        const int d = x < k.x ? k.x - x : x > k.x + k.w ? x - k.x - k.w : 0;
        if (best < 0 || d < distance) best = k.verse, distance = d;
    }
    return best;
}

void App::drawReading() {
    const int w = pf::width(), left = u(56), size = fontSize(), line = lineHeight();
    const Place& p = state_.place;
    const std::string chapter = std::to_string(p.chapter + 1);
    header(bible_.books()[p.book].name + " " + chapter, list_ == Screen::Reading);
    buttons_.push_back({{u(140), 0, w - u(360), u(101)}, [this] {
        chosen_ = state_.place;
        open(bible_.books()[chosen_.book].chapters.size() > 1 ? Screen::Chapters : Screen::Verses);
    }});
    if (page_ == 0) text(w / 2, top() + u(52), bible_.books()[p.book].name + " " + chapter, 54, CENTER, w - 2 * left, true);
    const std::vector<Piece>& pieces = pages_[page_].pieces;
    for (size_t i = 0; i < pieces.size(); ++i) {  // under the words
        const Piece& k = pieces[i];
        if (!state_.highlights.count({p.book, p.chapter, k.verse})) continue;
        const bool joined = i + 1 < pieces.size() && pieces[i + 1].y == k.y && pieces[i + 1].verse == k.verse;
        pf::fill(left + k.x, top() + k.y - line * 45 / 100, joined ? pieces[i + 1].x - k.x : k.w, line * 9 / 10, 205);
    }
    for (const Piece& k : pieces) {
        if (k.number) pf::text(left + k.x, top() + k.y - size * 2 / 10, k.text, size * 6 / 10, 0, true);
        else pf::text(left + k.x, top() + k.y, k.text, size, 0);
        if (k.verse == marked_) pf::fill(u(26), top() + k.y - line / 2, u(8), line, 0);
    }
    const int y = bottom(), items = state_.away ? 4 : 3, part = w / items;
    pf::fill(0, y, w, std::max(1, u(2)), 0);
    const auto item = [&](int i, const char* key, std::function<void()> action) {
        text(part * i + part / 2, (y + pf::height()) / 2, T(key), 34, CENTER, part - u(30));
        buttons_.push_back({{part * i, y, part, pf::height() - y}, std::move(action)});
    };
    item(0, "books", [this] { open(Screen::Books); });
    item(1, "search", [this] { list_ = Screen::Reading; open(Screen::Search); });
    item(2, "marks", [this] { list_ = Screen::Reading; open(Screen::Marks); });
    if (state_.away) {
        const int middle = (y + pf::height()) / 2;
        arrow(part * 3 + u(40), middle, -1, [this] { comeBack(); });
        text(part * 3 + u(68), middle, label(bible_, state_.origin, true), 34, LEFT, part - u(80), true);
        buttons_.back().r = {part * 3, y, part, pf::height() - y};
        pf::fill(part * 3, y, std::max(1, u(2)), pf::height() - y, 0);
    }
    text(w - u(125), u(52), std::to_string(page_ + 1) + "/" + std::to_string(pages_.size()), 28, RIGHT, u(90));
}

}  // namespace biblia
