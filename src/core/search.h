// Search in the verses: every word has to begin some word of the verse, words in quotation marks stand together.
#pragma once
#include <string>
#include <vector>
#include "bible.h"
namespace biblia {
struct Scope { int from = 0, to = 73; };  // books, the last one is not included
struct Found {
    std::vector<Place> places;
    bool more = false;  // there are others over the limit
};
class Search {
public:
    explicit Search(const Bible& b) : bible_(b) {}
    void forget() { plain_.clear(); at_.clear(); }  // the text was changed for another one
    Found find(const std::string& query, Scope scope, size_t limit = 500);
private:
    void prepare();
    const Bible& bible_;
    std::string plain_;                       // " na pociatku stvoril boh nebo a zem \n..."
    std::vector<std::pair<size_t, Place>> at_;  // where the verses begin in it
};
}
