#include "state.h"
#include "test.h"
#include "text.h"
using namespace biblia;
namespace { State sample() {
    State s; s.place = {49, 2, 15}; s.opened = true; s.fontSize = 5; s.spacing = 2;
    s.toggleBookmark({0, 0, 0}); s.toggleBookmark({52, 12, 3}); s.toggleHighlight({20, 22, 0}); s.origin = {0, 19, 4}; s.away = true; s.remember("láska \"a\""); return s;
} }
TEST(state_round_trip) {
    const State a = sample(), b = loadState(saveState(a, bible()), bible());
    CHECK(b.place == a.place && b.opened); EQ(b.fontSize, 5); EQ(b.spacing, 2); CHECK(b.away && b.origin == a.origin); CHECK(b.bookmarks == a.bookmarks); CHECK(b.highlights == a.highlights); CHECK(b.searches == a.searches);
    CHECK(b.bookmarks[0] == (Place{52, 12, 3}));  // the newest one first
}
TEST(damaged_state) {
    const std::string whole = saveState(sample(), bible());
    for (std::string t : {std::string(), std::string("{"), std::string("[]"), std::string("3"), whole.substr(0, whole.size() / 2)}) {
        bool ok = true; const State s = loadState(t, bible(), &ok); CHECK(!ok); CHECK(!s.opened && s.place == Place{} && s.bookmarks.empty()); EQ(s.fontSize, State().fontSize);
    }
    State s = loadState(R"({"version":1,"place":"Jn 99,1","font":99,"spacing":-4,"bookmarks":["Jn 99,1",5,"Jn 3,16","láska","Jn 3,16"],"highlights":7,"searches":["a",1]})", bible());
    CHECK(!s.opened && s.place == Place{}); EQ(s.fontSize, 7); EQ(s.spacing, 0); EQ((int)s.bookmarks.size(), 1); CHECK(s.highlights.empty()); EQ((int)s.searches.size(), 1);
}
TEST(marks_and_searches) {
    State s; s.toggleBookmark({1, 1, 1}); s.toggleBookmark({1, 1, 1}); CHECK(s.bookmarks.empty()); s.toggleHighlight({1, 1, 1}); s.toggleHighlight({1, 1, 1}); CHECK(s.highlights.empty());
    s.remember("a"); s.remember("b"); s.remember("a"); EQ((int)s.searches.size(), 2); EQ(s.searches[0], "a"); s.remember(""); EQ((int)s.searches.size(), 2);
    for (int i = 0; i < 20; ++i) s.remember(std::to_string(i)); EQ((int)s.searches.size(), 10); EQ(s.searches[0], "19");
}
TEST(whole_state_is_recognized) { bool ok = false; loadState(saveState(State(), bible()), bible(), &ok); CHECK(ok); }
TEST(stored_places) {
    Place p; for (const char* t : {"", " ", "Jn", "Jn 3", "Jn 3,0", "Jn 0,1", "Jn 3,16x", "Xx 1,1", "Jn 22,1", "Jn 3,-1"}) CHECK(!readStoredPlace(bible(), t, p));
    CHECK(readStoredPlace(bible(), "1 Kor 13,4", p)); CHECK(p == (Place{52, 12, 3}));
    for (int i = 0; i < 73; ++i) EQ(std::string(ABBREVIATIONS[i]), bible().books()[i].abbr);
    State s; s.opened = s.away = true; s.word = 12; s.originWord = 7; CHECK(!s.panelShown && !s.verseHidden); s.panelShown = s.verseHidden = true; s = loadState(saveState(s, bible()), bible()); CHECK(s.panelShown && s.verseHidden); EQ(s.word, 12); EQ(s.originWord, 7);
}
TEST(notes) {
    State s; s.opened = true; const Place a = {49, 2, 15}, b = {0, 0, 0}, psalm = {20, 22, 0};
    s.setNote(a, "  môj \"text\"\n druhý\triadok "); s.setNote(b, "x"); s.setNote(psalm, std::string(3000, 'a') + " ž");
    EQ(s.notes[a], "môj \"text\"  druhý riadok"); CHECK(s.notes.begin()->first == b);  // as in the Bible
    bool ok = false; s = loadState(saveState(s, bible()), bible(), &ok); CHECK(ok); EQ((int)s.notes.size(), 3);
    EQ(s.notes[a], "môj \"text\"  druhý riadok"); EQ((int)s.notes[psalm].size(), 3003);
    s.setNote(a, " \n "); EQ((int)s.notes.size(), 2); s.setNote(a, ""); EQ((int)s.notes.size(), 2); s.setNote(b, "y"); EQ(s.notes[b], "y");
    // what is damaged is left out, the rest stays
    s = loadState(R"({"notes":[{"verse":"Jn 3,16","text":"a"},{"verse":"Jn 99,1","text":"b"},{"verse":"Jn 3,17"},{"text":"c"},5,{"verse":"Jn 3,18","text":7},{"verse":"Gn 1,1","text":""},{"verse":"Gn 1,2","text":"d"}]})", bible());
    EQ((int)s.notes.size(), 2); EQ(s.notes[a], "a"); s = loadState(R"({"notes":"x"})", bible()); CHECK(s.notes.empty());
}
