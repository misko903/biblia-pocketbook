// Search, marked verses and settings.
#include <algorithm>
#include <chrono>

#include "app.h"
#include "files.h"
#include "i18n.h"
#include "reference.h"

namespace biblia {

// Verses with their beginning, in pages; count is written between the arrows.
void App::drawPlaces(const std::vector<Place>& places, int y, const std::string& count, const std::string& none, bool notes) {
    const int left = u(40), w = pf::width() - 2 * left, row = u(152), end = bottom() - u(90);
    const int fit = std::max(1, (end - y) / row), n = static_cast<int>(places.size());
    listPages_ = std::max(1, (n + fit - 1) / fit);
    listPage_ = std::min(listPage_, listPages_ - 1);
    if (!n) {
        paragraph(left, y + u(50), w, none, 34);
        return;
    }
    for (int i = listPage_ * fit; i < std::min(n, (listPage_ + 1) * fit); ++i, y += row) {
        const Place p = nearest(places[i]);
        text(left, y + u(30), label(bible_, p, true), 32, LEFT, w, true);
        paragraph(left, y + u(72), w, notes ? state_.notes[places[i]] : std::string(bible_.verse(p)), 30, 2);
        pf::fill(left, y + row - 1, w, 1, 120);
        buttons_.push_back({{0, y, pf::width(), row}, [this, p, notes, at = places[i]] {
            if (notes) return openNote(at);
            lookAt(p);
            draw(false);
            save();
        }});
    }
    const int middle = pf::width() / 2, line = bottom() - u(46);
    if (listPage_ > 0) arrow(u(80), line, -1, [this] { turn(-1); });
    if (listPage_ + 1 < listPages_) arrow(pf::width() - u(80), line, 1, [this] { turn(1); });
    text(middle, line, count + (listPages_ > 1 ? "  ·  " + std::to_string(listPage_ + 1) + " / " + std::to_string(listPages_) : ""), 30, CENTER, pf::width() - u(320));
}

Scope App::scope() const {
    const int all = static_cast<int>(bible_.books().size());
    switch (scope_) {
        case 1: return {0, Bible::NEW_TESTAMENT};
        case 2: return {Bible::NEW_TESTAMENT, all};
        case 3: return {state_.place.book, state_.place.book + 1};
        default: return {0, all};
    }
}

void App::drawSearch() {
    header(T("search"), false);
    const int left = u(40), w = pf::width() - 2 * left;
    const Rect field = {left, u(130), w, u(96)};
    box(field, 28, 3);
    drawIcon(Icon::Search, field.x + u(50), field.y + field.h / 2, u(46), 0, 255);
    text(field.x + u(92), field.y + field.h / 2, shortened(query_.empty() ? T("search_hint") : query_, 36, w - u(116)), 36, LEFT, w - u(116), false, query_.empty() ? 90 : 0);
    buttons_.push_back({field, [this] { writing_ = false; pf::keyboard(T("search_hint"), query_); }});
    const char* const names[] = {"scope_all", "old_testament", "new_testament", "scope_book"};
    const int part = (w + u(10)) / 4;
    for (int i = 0; i < 4; ++i)
        button({left + i * part, u(244), part - u(10), u(74)}, T(names[i]), [this, i] {
            scope_ = i;
            if (query_.empty()) draw(false);
            else runSearch(query_);
        }, i == scope_, 28);
    int y = u(336);
    if (book_ >= 0 && !query_.empty()) {
        button({left, y, w, u(84)}, std::string(T("open_book")) + " " + bible_.books()[book_].name, [this] {
            lookAt({book_, 0, 0});
            marked_ = -1;
            draw(false);
            save();
        }, false, 34, Icon::Book);
        y += u(100);
    }
    if (!message_.empty()) {
        listPages_ = 1;
        paragraph(left, y + u(50), w, message_, 34);
    } else if (!query_.empty()) {
        drawPlaces(found_.places, y, std::string(T(found_.more ? "found_first" : "found")) + " " + std::to_string(found_.places.size()), T("found_none"));
    } else {
        listPages_ = 1;
        for (size_t i = 0; i < state_.searches.size(); ++i) {
            const std::string q = state_.searches[i];
            const Rect r = {left, y + static_cast<int>(i) * u(92), w, u(92)};
            drawIcon(Icon::Clock, left + u(24), r.y + r.h / 2, u(42), 90, 255);
            text(left + u(68), r.y + r.h / 2, shortened(q, 34, w - u(68)), 34, LEFT, w - u(68));
            pf::fill(left, r.y + r.h - 1, w, 1, 120);
            buttons_.push_back({r, [this, q] { runSearch(q); }});
        }
    }
}

void App::typed(const std::string& text, bool confirmed) {
    const bool note = writing_;
    writing_ = false;
    if (note && confirmed) return noteTyped(text);
    const size_t a = text.find_first_not_of(' '), b = text.find_last_not_of(' ');
    if (!confirmed) return draw(true);
    runSearch(a == std::string::npos ? "" : text.substr(a, b - a + 1));
}

void App::runSearch(const std::string& query) {
    query_ = query;
    message_.clear();
    book_ = -1;
    listPage_ = 0;
    lastList_ = Screen::Search;
    found_ = Found();
    screen_ = Screen::Search;
    window_ = Window::None;
    state_.remember(query);
    Place p;
    switch (parseReference(bible_, query, p)) {
        case RefResult::Ok:
            query_.clear();  // back from the verse there is nothing to repeat
            lookAt(p);
            break;
        case RefResult::OutOfRange: message_ = T("no_place"); break;
        case RefResult::Name: book_ = p.book;  // and it is looked for as a word
        // fall through
        case RefResult::NotReference: {
            const auto from = std::chrono::steady_clock::now();
            found_ = search_.find(query, scope());
            logLine("search: " + std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - from).count()) + " ms");
            // "Kor 13" was meant as a place
            if (found_.places.empty() && query.find_first_of("0123456789") != std::string::npos) message_ = T("place_hint");
            break;
        }
    }
    draw(true);
    save();
}

void App::drawMarks() {
    header(T("marks"), false);
    const int left = u(40), w = (pf::width() - 2 * left + u(10)) / 3;
    const char* const names[] = {"bookmarks", "highlights", "notes"};
    const char* const none[] = {"no_bookmarks", "no_highlights", "no_notes"};
    const Icon icons[] = {Icon::Bookmark, Icon::Marker, Icon::Note};
    for (int i = 0; i < 3; ++i)
        button({left + i * w, u(130), w - u(10), u(84)}, T(names[i]), [this, i] {
            marks_ = i;
            listPage_ = 0;
            draw(false);
        }, marks_ == i, 30, icons[i]);
    std::vector<Place> places = state_.bookmarks;
    if (marks_ == 1) places.assign(state_.highlights.begin(), state_.highlights.end());
    if (marks_ == 2) {
        places.clear();
        for (const auto& n : state_.notes) places.push_back(n.first);
    }
    drawPlaces(places, u(232), std::to_string(places.size()), T(none[marks_]), marks_ == 2);
}

void App::drawSettings() {
    header(T("settings"), false);
    const int left = u(40), w = pf::width() - 2 * left;
    const auto change = [this](int& value, int to, int count) {
        if (to < 0 || to >= count) return;
        value = to;
        layout();
        draw(false);
        save();
    };
    text(left, u(150), T("font_size"), 34, LEFT, w, true);
    button({left, u(190), u(220), u(104)}, "A−", [this, change] { change(state_.fontSize, state_.fontSize - 1, State::FONTS); }, false, 36);
    text(left + w / 2, u(242), std::to_string(state_.fontSize + 1) + " / " + std::to_string(State::FONTS), 36, CENTER, u(300));
    button({left + w - u(220), u(190), u(220), u(104)}, "A+", [this, change] { change(state_.fontSize, state_.fontSize + 1, State::FONTS); }, false, 48);
    text(left, u(350), T("spacing"), 34, LEFT, w, true);
    const char* const names[] = {"spacing0", "spacing1", "spacing2"};
    for (int i = 0; i < State::SPACINGS; ++i)
        button({left + i * (w + u(12)) / 3, u(390), (w + u(12)) / 3 - u(12), u(96)}, T(names[i]), [change, this, i] { change(state_.spacing, i, State::SPACINGS); }, i == state_.spacing, 32);
    // a sample, as it will look
    const Rect frame = {left, u(520), w, u(380)};
    const int size = fontSize(), line = lineHeight(), inside = u(30);
    box(frame, 16, 1, 255, 120);
    std::vector<std::string_view> sample = {bible_.verse({0, 0, 0}), bible_.verse({0, 0, 1})};
    const auto pages = layoutChapter(sample, {w - 2 * inside, frame.h - u(30), line, size * 27 / 100, 0},
                                     [&](const std::string& s, bool number) { return pf::textWidth(s, number ? size * 6 / 10 : size, number); });
    for (const Piece& k : pages[0].pieces) pf::text(left + inside + k.x, frame.y + u(15) + k.y - (k.number ? size * 2 / 10 : 0), k.text, k.number ? size * 6 / 10 : size, 0, k.number);
    text(left, u(960), T("translation"), 34, LEFT, w, true);
    button({left, u(1000), w, u(96)}, bible_.info().title, [this] { textsFrom_ = Screen::Settings; open(Screen::Texts); }, false, 34, Icon::Book);
    const int half = w / 2 - u(8), y = bottom() - u(130);
    button({left, y, half, u(100)}, T("update"), [this] { lookForUpdate(); }, false, 34, Icon::Update);
    button({left + w - half, y, half, u(100)}, T("about"), [this] { open(Screen::About); }, false, 34, Icon::Info);
}

}  // namespace biblia
