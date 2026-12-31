#include "search.h"

#include <algorithm>

#include "fold.h"

namespace biblia {

namespace {
// Words with one space before each and one after the last; empty without words.
std::string wordsOf(std::string_view text) {
    std::string out;
    bool inside = false;
    const std::string folded = fold(text);
    for (size_t i = 0; i < folded.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(folded[i]);
        // of the other letters only those of two bytes are kept, longer ones are quotation marks and dashes
        const bool pair = c >= 0xC3 && c < 0xE0 && i + 1 < folded.size();
        if (!pair && !(c >= 'a' && c <= 'z') && !(c >= '0' && c <= '9')) {
            inside = false;
            continue;
        }
        if (!inside) out += ' ';
        inside = true;
        out += static_cast<char>(c);
        if (pair) out += folded[++i];
    }
    if (!out.empty()) out += ' ';
    return out;
}

// What has to be in a verse: " word" or " words together".
std::vector<std::string> partsOf(const std::string& query) {
    std::string q = query;
    for (const char* mark : {"„", "“", "”", "»", "«"})
        for (size_t i; (i = q.find(mark)) != std::string::npos;) q.replace(i, std::string(mark).size(), "\"");
    std::vector<std::string> parts;
    bool quoted = false;
    for (size_t from = 0; from <= q.size(); quoted = !quoted) {
        const size_t end = std::min(q.find('"', from), q.size());
        std::string w = wordsOf(q.substr(from, end - from));
        if (!w.empty()) w.pop_back();
        if (quoted) {
            if (!w.empty()) parts.push_back(w);
        } else {
            for (size_t i = 0; i < w.size();) {
                const size_t next = std::min(w.find(' ', i + 1), w.size());
                parts.push_back(w.substr(i, next - i));
                i = next;
            }
        }
        from = end + 1;
    }
    return parts;
}
}  // namespace

void Search::prepare() {
    if (!at_.empty()) return;
    Place p;
    for (p.book = 0; p.book < static_cast<int>(bible_.books().size()); ++p.book) {
        const auto& chapters = bible_.books()[p.book].chapters;
        for (p.chapter = 0; p.chapter < static_cast<int>(chapters.size()); ++p.chapter)
            for (p.verse = 0; p.verse < static_cast<int>(chapters[p.chapter].size()); ++p.verse) {
                at_.push_back({plain_.size(), p});
                plain_ += wordsOf(chapters[p.chapter][p.verse]);
            }
    }
}

Found Search::find(const std::string& query, Scope scope, size_t limit) {
    Found found;
    const std::vector<std::string> parts = partsOf(query);
    if (parts.empty()) return found;
    prepare();
    const std::string_view all = plain_;
    for (size_t i = 0; i < at_.size(); ++i) {
        const Place& p = at_[i].second;
        if (p.book < scope.from || p.book >= scope.to) continue;
        const size_t end = i + 1 < at_.size() ? at_[i + 1].first : all.size();
        const std::string_view verse = all.substr(at_[i].first, end - at_[i].first);
        bool every = true;
        for (const std::string& part : parts) every = every && verse.find(part) != std::string_view::npos;
        if (!every) continue;
        if (found.places.size() == limit) {
            found.more = true;
            break;
        }
        found.places.push_back(p);
    }
    return found;
}

}  // namespace biblia
