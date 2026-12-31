#include "bible.h"

#include <tuple>

namespace biblia {

bool operator==(const Place& a, const Place& b) { return a.book == b.book && a.chapter == b.chapter && a.verse == b.verse; }
bool operator<(const Place& a, const Place& b) { return std::tie(a.book, a.chapter, a.verse) < std::tie(b.book, b.chapter, b.verse); }

bool Bible::load(std::string data) {
    data_ = std::move(data);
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
        if (line[0] == '#') {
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
    return abbr + " " + std::to_string(p.chapter + 1) + (withVerse ? "," + std::to_string(p.verse + 1) : "");
}

}  // namespace biblia
