// What the application remembers: the place, settings, bookmarks, highlighted verses, notes and searches.
#pragma once
#include <map>
#include <set>
#include <string>
#include <vector>
#include "bible.h"
#include "plan.h"
namespace biblia {
struct State {
    static constexpr int FONTS = 8, SPACINGS = 3, SEARCHES = 10;
    Place place;
    int word = 0;  // the page begins with this one of the verse, when the verse began on an earlier page
    bool opened = false;  // something has been read already
    Place origin;         // where the reading goes on after looking at a verse elsewhere,
    int originWord = 0;
    bool away = false;    // when this is set
    int day = 0;  // when it was used the last time, see pf::now
    int plan = -1;           // the chosen reading plan, or none
    int planDone[PLANS] = {};  // the days that have been read, in each of them
    int planDay = 0;         // when the last one was, see pf::now
    bool inPlan = false;     // place is in the reading of the plan; the other reading waits in origin
    bool planBegun = false;  // the reading of the day goes on at planAt
    Place planAt;
    bool verseHidden = false;  // the verse of the day
    bool panelShown = false;  // it was said how the panel of the reader opens
    int fontSize = 3, spacing = 1;
    std::vector<Place> bookmarks;  // the newest one first
    std::set<Place> highlights;
    std::map<Place, std::string> notes;  // never an empty one
    std::vector<std::string> searches;  // the newest one first
    bool bookmarked(const Place& p) const;
    void toggleBookmark(const Place& p);
    void toggleHighlight(const Place& p);
    void setNote(const Place& p, const std::string& text);  // in one line; without words it is removed
    void remember(const std::string& query);
};
// Marks are the same in all translations; some can be verses that the one being read does not have, see readStoredPlace.
std::string saveState(const State& s, const Bible& b);
// Leaves out what is damaged; whole is false when it is not a stored state at all.
State loadState(const std::string& json, const Bible& b, bool* whole = nullptr);
}
