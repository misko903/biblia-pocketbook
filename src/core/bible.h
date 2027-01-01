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
// What the file says about itself at its beginning.
struct TextInfo {
    std::string id, language, title, abbr;
    std::vector<std::string> about;
    bool vulgate = false;    // psalms, Joel and Malachi are counted as in the Vulgate, not as in the Hebrew text
    std::string sign = ",";  // between a chapter and a verse
};
TextInfo textInfo(std::string_view beginning);  // of a file; no id when it is none

class Bible {
public:
    static constexpr int NEW_TESTAMENT = 46;  // the first book of it
    Bible() = default;
    Bible(const Bible&) = delete;  // the verses point into data_
    Bible& operator=(const Bible&) = delete;
    // data/bible.dat, see tools/text.py; false and no books when it is damaged.
    bool load(std::string data);
    const TextInfo& info() const { return info_; }
    const std::vector<Book>& books() const { return books_; }
    bool valid(const Place& p) const;
    std::string_view verse(const Place& p) const;  // empty out of range
private:
    bool parse();
    std::string data_;
    TextInfo info_;
    std::vector<Book> books_;
};
// The place from a text counted in one of the ways in this one; the nearest one when it is not there.
Place placeIn(const Bible& b, Place p, bool fromVulgate);
// One verse out of a file that is not loaded whole: its label and words. False when the file is no text.
bool oneVerse(std::string_view file, const Place& p, bool fromVulgate, std::string& label, std::string& words);
// "Jn 3,16" in the Slovak way, whatever translation is read: so are places stored. They may be verses b does not have,
// but always in one of its chapters.
extern const char* const ABBREVIATIONS[73];
std::string storedPlace(const Bible& b, const Place& p);
bool readStoredPlace(const Bible& b, const std::string& text, Place& p);
std::string label(const Bible& b, const Place& p, bool withVerse);  // "Jn 3,16", "Jn 3"
}  // namespace biblia
