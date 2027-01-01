// Choosing a place: a book, its chapter and a verse.
#include <algorithm>

#include "app.h"
#include "i18n.h"

namespace biblia {

void App::drawBooks() {
    header(T("books"), !state_.opened);
    const int columns = 6, gap = u(10), left = u(40), w = (pf::width() - 2 * left + gap) / columns;
    const int all = static_cast<int>(bible_.books().size());
    int y = u(112);
    for (const auto& part : {std::make_pair(0, "old_testament"), std::make_pair(Bible::NEW_TESTAMENT, "new_testament")}) {
        const int first = part.first, last = first ? all : std::min(all, Bible::NEW_TESTAMENT);
        text(left, y + u(24), T(part.second), 32, LEFT, pf::width() - 2 * left, true);
        y += u(50);
        for (int i = first; i < last; ++i) {
            const int n = i - first;
            std::string name = label(bible_, {i, 0, 0}, false);
            name.resize(name.rfind(' '));  // without the chapter
            button({left + n % columns * w, y + n / columns * u(83), w - gap, u(73)}, name, [this, i] { chooseBook(i); }, state_.opened && i == state_.place.book);
        }
        y += (last - first + columns - 1) / columns * u(83) + u(8);
    }
}

void App::chooseBook(int book) {
    chosen_ = {book, 0, 0};
    open(bible_.books()[book].chapters.size() > 1 ? Screen::Chapters : Screen::Verses);
}

void App::chooseChapter(int chapter) {
    chosen_.chapter = chapter;
    open(Screen::Verses);
}

void App::drawNumbers() {
    const bool verses = screen_ == Screen::Verses;
    const Book& book = bible_.books()[chosen_.book];
    const int count = static_cast<int>(verses ? book.chapters[chosen_.chapter].size() : book.chapters.size());
    header(book.name + (verses ? " " + std::to_string(chosen_.chapter + 1) : ""), false);
    int y = u(130);
    const int left = u(40), gap = u(10), width = pf::width() - 2 * left;
    const auto read = [this](int verse, bool marked) {
        chosen_.verse = verse;
        list_ = Screen::Reading;
        state_.away = state_.inPlan = false;
        go(chosen_, marked);
        draw(false);
        save();
    };
    if (verses) {
        button({left, y, width, u(90)}, T("whole_chapter"), [read] { read(0, false); });
        y += u(110);
    }
    const int columns = count > 150 ? 12 : count > 100 ? 10 : count > 50 ? 8 : 6, rows = (count + columns - 1) / columns;
    const int w = (width + gap) / columns, h = std::min(u(110), (bottom() - u(10) - y) / rows);
    for (int i = 0; i < count; ++i)
        button({left + i % columns * w, y + i / columns * h, w - gap, h - gap}, std::to_string(i + 1), [this, verses, read, i] {
            if (verses) read(i, true);
            else chooseChapter(i);
        });
}

}  // namespace biblia
