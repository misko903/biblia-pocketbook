#include "bible.h"

#include <algorithm>
#include <tuple>

namespace biblia {

bool operator==(const Place& a, const Place& b) { return a.book == b.book && a.chapter == b.chapter && a.verse == b.verse; }
bool operator<(const Place& a, const Place& b) { return std::tie(a.book, a.chapter, a.verse) < std::tie(b.book, b.chapter, b.verse); }

TextInfo textInfo(std::string_view text) {
    TextInfo t;
    while (!text.empty() && text[0] == '!') {
        const size_t end = text.find('\n'), bar = text.find('|');
        if (end == std::string_view::npos || bar > end) break;
        const std::string key(text.substr(1, bar - 1)), value(text.substr(bar + 1, end - bar - 1));
        if (key == "id") t.id = value;
        else if (key == "language") t.language = value;
        else if (key == "title") t.title = value;
        else if (key == "about") t.about.push_back(value);
        else if (key == "numbering") t.vulgate = value == "vulgate";
        else if (key == "sign") t.sign = value;
        text.remove_prefix(end + 1);
    }
    return t;
}

namespace {
const int PSALMS = 20, JOEL = 33, MALACHI = 43;

// A part of a book: where it begins in the Hebrew counting and in that of the Vulgate, and how many verses it has;
// chapters and verses are counted from 1 here.
struct Part { int book, chapter, verse, vulgateChapter, vulgateVerse, count; };
const Part PARTS[] = {
    {PSALMS, 9, 1, 9, 1, 21},     {PSALMS, 10, 1, 9, 22, 99},   {PSALMS, 114, 1, 113, 1, 8},  {PSALMS, 115, 1, 113, 9, 99},
    {PSALMS, 116, 1, 114, 1, 9},  {PSALMS, 116, 10, 115, 1, 99}, {PSALMS, 147, 1, 146, 1, 11}, {PSALMS, 147, 12, 147, 1, 99},
    {JOEL, 3, 1, 2, 28, 99},      {JOEL, 4, 1, 3, 1, 99},       {MALACHI, 3, 19, 4, 1, 99},
};

Place converted(const Place& p, bool toVulgate) {
    for (const Part& k : PARTS) {
        const int chapter = toVulgate ? k.chapter : k.vulgateChapter, verse = toVulgate ? k.verse : k.vulgateVerse;
        if (p.book != k.book || p.chapter + 1 != chapter || p.verse + 1 < verse || p.verse + 1 >= verse + k.count) continue;
        return {p.book, (toVulgate ? k.vulgateChapter : k.chapter) - 1, p.verse + (toVulgate ? k.vulgateVerse - k.verse : k.verse - k.vulgateVerse)};
    }
    const int chapter = p.chapter + 1;
    if (p.book == PSALMS && toVulgate && chapter > 10 && chapter < 147) return {p.book, p.chapter - 1, p.verse};
    if (p.book == PSALMS && !toVulgate && chapter > 9 && chapter < 147) return {p.book, p.chapter + 1, p.verse};
    return p;
}
}  // namespace

Place placeIn(const Bible& b, Place p, bool fromVulgate) {
    if (fromVulgate != b.info().vulgate) p = converted(p, b.info().vulgate);
    const auto within = [](int i, size_t n) { return std::max(0, std::min(i, static_cast<int>(n) - 1)); };
    p.book = within(p.book, b.books().size());
    p.chapter = within(p.chapter, b.books()[p.book].chapters.size());
    p.verse = within(p.verse, b.books()[p.book].chapters[p.chapter].size());
    return p;
}

bool Bible::load(std::string data) {
    data_ = std::move(data);
    info_ = textInfo(data_);
    books_.clear();
    if (parse()) return true;
    books_.clear();
    return false;
}

bool Bible::parse() {
    const std::string_view all = data_;
    const auto complete = [this] { return books_.empty() || (!books_.back().chapters.empty() && !books_.back().chapters.back().empty()); };
    for (size_t at = 0; at < all.size();) {
        const size_t end = all.find('\n', at);
        if (end == at || end == std::string_view::npos) return false;  // the file is cut
        const std::string_view line = all.substr(at, end - at);
        at = end + 1;
        if (line[0] == '!') {
            if (!books_.empty()) return false;
        } else if (line[0] == '#') {
            const size_t bar = line.find('|');
            if (!complete() || bar == std::string_view::npos) return false;
            books_.push_back({std::string(line.substr(1, bar - 1)), std::string(line.substr(bar + 1)), {}});
        } else if (books_.empty()) {
            return false;
        } else if (line == "=") {
            if (!books_.back().chapters.empty() && !complete()) return false;
            books_.back().chapters.emplace_back();
        } else {
            if (books_.back().chapters.empty()) return false;
            books_.back().chapters.back().push_back(line);
        }
    }
    return !books_.empty() && complete();
}

bool Bible::valid(const Place& p) const {
    const auto in = [](int i, size_t n) { return i >= 0 && static_cast<size_t>(i) < n; };
    return in(p.book, books_.size()) && in(p.chapter, books_[p.book].chapters.size()) && in(p.verse, books_[p.book].chapters[p.chapter].size());
}

std::string_view Bible::verse(const Place& p) const {
    return valid(p) ? books_[p.book].chapters[p.chapter][p.verse] : std::string_view();
}

std::string label(const Bible& b, const Place& p, bool withVerse) {
    if (!b.valid(p)) return "";
    std::string abbr = b.books()[p.book].abbr;
    if (abbr[0] >= '1' && abbr[0] <= '9') abbr.insert(1, " ");
    return abbr + " " + std::to_string(p.chapter + 1) + (withVerse ? b.info().sign + std::to_string(p.verse + 1) : "");
}

}  // namespace biblia
