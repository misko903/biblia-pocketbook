#include "layout.h"

#include <algorithm>

namespace biblia {

namespace {
size_t letterEnd(const std::string& s, size_t i) {
    do ++i; while (i < s.size() && (static_cast<unsigned char>(s[i]) & 0xC0) == 0x80);
    return i;
}

class Setter {
public:
    explicit Setter(const LayoutSpec& s) : spec_(s), pages_(1), y_(s.title + s.lineHeight / 2) {}
    void line() {
        x_ = 0;
        y_ += spec_.lineHeight;
        if (y_ + spec_.lineHeight / 2 <= spec_.height) return;
        if (!pages_.back().pieces.empty()) pages_.emplace_back();
        y_ = spec_.lineHeight / 2;
    }
    bool fits(int w) const { return x_ + w <= spec_.width; }
    bool atStart() const { return x_ == 0; }
    int left() const { return spec_.width - x_; }
    void put(const std::string& text, int w, int verse, bool number, int after) {
        Page& p = pages_.back();
        if (p.pieces.empty()) p.firstVerse = verse;
        p.lastVerse = verse;
        p.pieces.push_back({x_, y_, w, text, verse, number});
        x_ += w + after;
    }
    std::vector<Page> take() { return std::move(pages_); }

private:
    LayoutSpec spec_;
    std::vector<Page> pages_;
    int x_ = 0, y_;
};
}  // namespace

std::vector<Page> layoutChapter(const std::vector<std::string_view>& verses, const LayoutSpec& spec, const Measure& measure) {
    Setter set(spec);
    for (size_t v = 0; v < verses.size(); ++v) {
        const int verse = static_cast<int>(v);
        std::string number = std::to_string(v + 1);
        const std::string_view text = verses[v];
        for (size_t at = 0; at < text.size();) {
            if (text[at] == ' ') { ++at; continue; }
            const size_t end = std::min(text.find(' ', at), text.size());
            std::string word(text.substr(at, end - at));
            at = end;
            int w = measure(word, false);
            const int gap = spec.space / 2, n = number.empty() ? 0 : measure(number, true);
            // the number stays with the first word
            if (!set.atStart() && !set.fits(number.empty() ? w : n + gap + w)) set.line();
            if (!number.empty()) set.put(number, n, verse, true, gap);
            number.clear();
            while (!set.fits(w)) {  // wider than a line: as many letters as fit, at least one
                size_t cut = letterEnd(word, 0);
                for (size_t next = cut; next < word.size() && measure(word.substr(0, next), false) <= set.left(); next = letterEnd(word, next)) cut = next;
                if (cut >= word.size()) break;
                const std::string part = word.substr(0, cut);
                set.put(part, measure(part, false), verse, false, 0);
                set.line();
                word.erase(0, cut);
                w = measure(word, false);
            }
            set.put(word, w, verse, false, spec.space);
        }
    }
    return set.take();
}

int pageOfVerse(const std::vector<Page>& pages, int verse, int word) {
    int found = 0;
    for (size_t i = 0; i < pages.size(); ++i)
        for (const Piece& p : pages[i].pieces) {
            if (p.verse != verse) continue;
            found = static_cast<int>(i);  // the last page of the verse when it has fewer words
            if (!p.number && word-- <= 0) return found;
        }
    return found;
}

int wordsBefore(const std::vector<Page>& pages, int page) {
    int words = 0;
    for (int i = 0; i < page; ++i)
        for (const Piece& p : pages[i].pieces) words += !p.number && p.verse == pages[page].firstVerse;
    return words;
}

}  // namespace biblia
