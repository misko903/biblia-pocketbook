// The text of the Bible in memory. Books, chapters and verses are counted from 0.
#pragma once
#include <string>
#include <string_view>
#include <vector>
namespace biblia {
struct Place { int book = 0, chapter = 0, verse = 0; };
bool operator==(const Place& a, const Place& b);
bool operator<(const Place& a, const Place& b);
struct Book {
    std::string name, abbr;
    std::vector<std::vector<std::string_view>> chapters;
};
class Bible {
public:
    static constexpr int NEW_TESTAMENT = 46;  // the first book of it
    Bible() = default;
    Bible(const Bible&) = delete;  // the verses point into data_
    Bible& operator=(const Bible&) = delete;
    // data/bible.dat, see tools/text.py; false and no books when it is damaged.
    bool load(std::string data);
    const std::vector<Book>& books() const { return books_; }
    bool valid(const Place& p) const;
    std::string_view verse(const Place& p) const;  // empty out of range
private:
    bool parse();
    std::string data_;
    std::vector<Book> books_;
};
std::string label(const Bible& b, const Place& p, bool withVerse);  // "Jn 3,16", "Jn 3"
}  // namespace biblia
