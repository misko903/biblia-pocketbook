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
    // the Slovak abbreviations are understood in every translation, and some other ways of writing them
    static const char* const slovak[] = {"gn", "ex", "lv", "nm", "dt", "joz", "sdc", "rut", "1sam", "2sam", "1kr", "2kr", "1krn", "2krn", "ezd", "neh", "tob", "jdt",
        "est", "job", "z", "pris", "kaz", "pies", "mud", "sir", "iz", "jer", "nar", "bar", "ez", "dan", "oz", "joel", "am", "abd", "jon", "mich", "nah", "hab", "sof",
        "ag", "zach", "mal", "1mach", "2mach", "mt", "mk", "lk", "jn", "sk", "rim", "1kor", "2kor", "gal", "ef", "flp", "kol", "1sol", "2sol", "1tim", "2tim", "tit",
        "flm", "hebr", "jak", "1pt", "2pt", "1jn", "2jn", "3jn", "jud", "zjv"};
    static const std::pair<const char*, const char*> others[] = {{"fil", "flp"}, {"1tes", "1sol"}, {"2tes", "2sol"}, {"genesis", "gn"}, {"zid", "hebr"}};
    std::string known = name;
    for (const auto& other : others) if (name == other.first) known = other.second;
    for (int i = 0; i < n && n == 73; ++i) if (known == slovak[i]) return i;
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
    std::string s = fold(text);
    for (const char* dash : {"–", "—"})
        for (size_t at; (at = s.find(dash)) != std::string::npos;) s.replace(at, std::string(dash).size(), "-");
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
    const bool bare = !number(p.chapter);
    if (bare) {
        if (!exact || i < s.size()) return RefResult::NotReference;
        p.chapter = 0;
    }
    // "3,16", "3:16", "3.16" or "3 16"
    while (i < s.size() && (gap(s[i]) || s[i] == ',' || s[i] == ':')) ++i;
    if (i < s.size() && digit(s[i])) number(p.verse);
    // the rest of "16-18", "16a.18", "3-4": the place is where it begins
    for (; i < s.size(); ++i) {
        const bool part = s[i] >= 'a' && s[i] <= 'z' && digit(s[i - 1]) && (i + 1 == s.size() || s[i + 1] < 'a');  // of a verse
        if (!digit(s[i]) && !gap(s[i]) && s[i] != '-' && s[i] != ',' && !part) return RefResult::NotReference;
    }
    if (!b.valid(p)) return RefResult::OutOfRange;
    out = p;
    return bare ? RefResult::Name : RefResult::Ok;
}

}  // namespace biblia
