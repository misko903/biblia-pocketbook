// The first screen of a day: its verse, where the reading goes on and the last bookmark.
#include "app.h"
#include "i18n.h"

namespace biblia {

// A white card; returns where the next one begins.
int App::card(int y, int h, const std::string& name, const std::string& title, const std::string& words, std::function<void()> action) {
    const Rect r = {u(40), y, pf::width() - u(80), h};
    const int x = r.x + u(40), w = r.w - u(150);
    box(r, 34, 3);
    text(x, y + u(42), name, 28, LEFT, w);
    text(x, y + u(90), title, 38, LEFT, w, true);
    text(x, y + u(138), shortened(words, 30, w), 30, LEFT, w);
    drawIcon(Icon::Next, r.x + r.w - u(54), y + h / 2, u(44), 0, 255);
    buttons_.push_back({r, std::move(action)});
    return y + h + u(24);
}

void App::drawHome() {
    const pf::Time now = pf::now();
    header(T("home"), true);
    text(u(40), u(156), T(now.hour < 10 ? "morning" : now.hour < 18 ? "day" : "evening"), 46, LEFT, pf::width() - u(80), true);
    const Passage today = dailyPassage(bible_, now.day);
    const std::string verse = words(bible_, today);
    const Rect r = {u(40), u(206), pf::width() - u(80), u(664)};
    const int x = r.x + u(48), w = r.w - u(96), space = u(360);
    box(r, 40, 0, 0);
    text(x, r.y + u(56), T("verse_of_day"), 30, LEFT, w, false, 255);
    text(x, r.y + u(106), label(bible_, today) + "  " + bible_.info().abbr, 40, LEFT, w, true, 255);
    int size = 48;  // the largest letters that fit
    std::vector<std::string> lines = wrapped(verse, size, w, false);
    while (static_cast<int>(lines.size()) * u(size * 4 / 3) > space && size > 26) lines = wrapped(verse, size -= 2, w, false);
    int y = r.y + u(164) + (space - static_cast<int>(lines.size() - 1) * u(size * 4 / 3)) / 2;
    for (const std::string& line : lines) {
        text(x, y, line, size, LEFT, w, false, 255);
        y += u(size * 4 / 3);
    }
    const Place p = today.place;
    buttons_.push_back({{r.x, r.y, r.w, u(540)}, [this, p] { lookAt(p); draw(false); save(); }});
    const int half = (w - u(20)) / 2, top = r.y + r.h - u(116);
    const auto choice = [&](int left, Icon icon, const char* key, std::function<void()> action) {
        const Rect b = {left, top, half, u(80)};
        box(b, 40, 0, 255, 0, 0);
        drawIcon(icon, b.x + u(50), b.y + b.h / 2, u(42), 0, 255);
        text(b.x + u(88), b.y + b.h / 2, T(key), 30, LEFT, b.w - u(110));
        buttons_.push_back({b, std::move(action)});
    };
    choice(x, Icon::Bookmark, marksOf(p, false).empty() ? "bookmark_add" : "bookmark_remove", [this, p] { toggle(p, false); draw(false); save(); });
    choice(x + half + u(20), Icon::Book, "compare", [this, p] { compare(p); });

    const int height = u(192);
    y = r.y + r.h + u(24);
    if (state_.opened) {
        const Place at = state_.away ? state_.origin : state_.place;
        y = card(y, height, T("continue"), bible_.books()[at.book].name + " " + std::to_string(at.chapter + 1), std::string(bible_.verse(at)), [this] {
            if (state_.away) return comeBack();
            list_ = Screen::Reading;
            open(Screen::Reading);
        });
    } else {
        y = card(y, height, T("title"), T("start"), bible_.info().title, [this] { open(Screen::Books); });
    }
    if (state_.bookmarks.empty()) return;
    const Place mark = nearest(state_.bookmarks[0]);
    card(y, height, T("last_bookmark"), label(bible_, mark, true), std::string(bible_.verse(mark)), [this, mark] { lookAt(mark); draw(false); save(); });
}

}  // namespace biblia
