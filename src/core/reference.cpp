#include "reference.h"

#include <algorithm>

#include "fold.h"

namespace biblia {

namespace {
bool digit(char c) { return c >= '0' && c <= '9'; }
bool gap(char c) { return c == ' ' || c == '.'; }

// The name without spaces and dots: "1. Korinťanom" is "1korintanom".
std::string plain(const std::string& name) {
    std::string s = fold(name);
    s.erase(std::remove_if(s.begin(), s.end(), gap), s.end());
    return s;
}

// -1 when there is none or more of them. exact: the whole abbreviation or name was written.
int findBook(const Bible& b, const std::string& name, bool& exact) {
    exact = true;
    const int n = static_cast<int>(b.books().size());
    for (int i = 0; i < n; ++i) if (plain(b.books()[i].abbr) == name) return i;
    for (int i = 0; i < n; ++i) if (plain(b.books()[i].name) == name) return i;
    exact = false;
    int found = -1;
    if (name.size() < 3) return -1;
    for (int i = 0; i < n; ++i)
        if (plain(b.books()[i].name).compare(0, name.size(), name) == 0) {
            if (found >= 0) return -1;
            found = i;
        }
    return found;
}
}  // namespace

RefResult parseReference(const Bible& b, const std::string& text, Place& out) {
    const std::string s = fold(text);
    size_t i = 0;
    const auto skip = [&] { while (i < s.size() && s[i] == ' ') ++i; };
    const auto number = [&](int& n) {  // counted from 0; large ones are out of every range
        const size_t from = i;
        long v = 0;
        for (; i < s.size() && digit(s[i]); ++i) v = std::min(100000L, v * 10 + s[i] - '0');
        n = static_cast<int>(v) - 1;
        return i > from;
    };
    skip();
    std::string name;
    if (i < s.size() && digit(s[i])) name += s[i++];
    const size_t letters = name.size();
    for (; i < s.size() && !digit(s[i]) && s[i] != ',' && s[i] != ':'; ++i) if (!gap(s[i])) name += s[i];
    if (name.size() == letters) return RefResult::NotReference;
    bool exact;
    Place p;
    p.book = findBook(b, name, exact);
    if (p.book < 0) return RefResult::NotReference;
    if (!number(p.chapter)) {
        if (!exact || i < s.size()) return RefResult::NotReference;
        p.chapter = 0;
    }
    skip();
    if (i < s.size() && (s[i] == ',' || s[i] == ':')) {
        ++i;
        skip();
        if (!number(p.verse)) return RefResult::NotReference;
        // the rest of "4-7" or "4.7": the place is where it begins
        for (; i < s.size(); ++i) if (!digit(s[i]) && !gap(s[i]) && s[i] != '-' && s[i] != ',') return RefResult::NotReference;
    }
    if (i < s.size()) return RefResult::NotReference;
    if (!b.valid(p)) return RefResult::OutOfRange;
    out = p;
    return RefResult::Ok;
}

}  // namespace biblia
