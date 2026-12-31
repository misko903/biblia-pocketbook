// What the application remembers: the place, settings, bookmarks, highlighted verses and searches.
#pragma once
#include <set>
#include <string>
#include <vector>
#include "bible.h"
namespace biblia {
struct State {
    static constexpr int FONTS = 8, SPACINGS = 3, SEARCHES = 10;
    Place place;
    bool opened = false;  // something has been read already
    Place origin;         // where the reading goes on after looking at a verse elsewhere,
    bool away = false;    // when this is set
    int fontSize = 3, spacing = 1;
    std::vector<Place> bookmarks;  // the newest one first
    std::set<Place> highlights;
    std::vector<std::string> searches;  // the newest one first
    bool bookmarked(const Place& p) const;
    void toggleBookmark(const Place& p);
    void toggleHighlight(const Place& p);
    void remember(const std::string& query);
};
std::string saveState(const State& s, const Bible& b);
// Leaves out what is damaged; whole is false when it is not a stored state at all.
State loadState(const std::string& json, const Bible& b, bool* whole = nullptr);
}
