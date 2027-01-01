#include "bible.h"

#include <algorithm>
#include <cstdio>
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
        else if (key == "abbr") t.abbr = value;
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

const char* const ABBREVIATIONS[73] = {
    "Gn", "Ex", "Lv", "Nm", "Dt", "Joz", "Sdc", "Rút", "1Sam", "2Sam", "1Kr", "2Kr", "1Krn", "2Krn", "Ezd", "Neh", "Tob", "Jdt", "Est", "Jób", "Ž",
    "Prís", "Kaz", "Pies", "Múd", "Sir", "Iz", "Jer", "Nár", "Bar", "Ez", "Dan", "Oz", "Joel", "Am", "Abd", "Jon", "Mich", "Nah", "Hab", "Sof", "Ag",
    "Zach", "Mal", "1Mach", "2Mach", "Mt", "Mk", "Lk", "Jn", "Sk", "Rim", "1Kor", "2Kor", "Gal", "Ef", "Flp", "Kol", "1Sol", "2Sol", "1Tim", "2Tim",
    "Tít", "Flm", "Hebr", "Jak", "1Pt", "2Pt", "1Jn", "2Jn", "3Jn", "Júd", "Zjv",
};

namespace {
std::string labelOf(std::string abbr, int chapter, const std::string& sign, int verse) {
    if (abbr[0] >= '1' && abbr[0] <= '9') abbr.insert(1, " ");
    return abbr + " " + std::to_string(chapter + 1) + (verse < 0 ? "" : sign + std::to_string(verse + 1));
}
}  // namespace

std::string storedPlace(const Bible& b, const Place& p) {
    const Place q = b.info().vulgate ? converted(p, false) : p;
    return q.book < 0 || q.book >= 73 ? "" : labelOf(ABBREVIATIONS[q.book], q.chapter, ",", q.verse);
}

bool readStoredPlace(const Bible& b, const std::string& text, Place& p) {
    const size_t space = text.rfind(' ');
    if (space == std::string::npos) return false;
    std::string abbr = text.substr(0, space);
    abbr.erase(std::remove(abbr.begin(), abbr.end(), ' '), abbr.end());
    Place q;
    char more;
    if (std::sscanf(text.c_str() + space, " %3d,%3d%c", &q.chapter, &q.verse, &more) != 2) return false;
    --q.chapter, --q.verse;
    for (q.book = 0; q.book < 73 && abbr != ABBREVIATIONS[q.book];) ++q.book;
    if (b.info().vulgate) q = converted(q, true);
    if (q.verse < 0 || !b.valid({q.book, q.chapter, 0})) return false;
    p = q;
    return true;
}

bool oneVerse(std::string_view file, const Place& place, bool fromVulgate, std::string& label, std::string& words) {
    const TextInfo info = textInfo(file);
    if (info.id.empty()) return false;
    const Place p = fromVulgate == info.vulgate ? place : converted(place, info.vulgate);
    int book = -1, chapter = -1, verse = -1;
    bool found = false;
    std::string abbr;
    for (size_t at = 0, end; at < file.size() && (end = file.find('\n', at)) != std::string_view::npos; at = end + 1) {
        const std::string_view line = file.substr(at, end - at);
        if (line.empty()) return false;
        if (line[0] == '#') {
            if (++book > p.book) break;
            abbr = line.substr(line.find('|') + 1);
        } else if (book < p.book || line[0] == '!') {
            continue;
        } else if (line[0] == '=') {
            if (++chapter > p.chapter) break;
            verse = -1;
        } else if (++verse <= p.verse) {  // the last one when there are fewer of them
            words = line;
            label = labelOf(abbr, chapter, info.sign, verse);
            found = true;
        }
    }
    return found;
}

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
    return labelOf(b.books()[p.book].abbr, p.chapter, b.info().sign, withVerse ? p.verse : -1);
}

}  // namespace biblia
