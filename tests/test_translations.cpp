// The translations beside the Slovak one, and the way of a place from one to another.
#include <fstream>
#include <map>
#include <sstream>
#include "bible.h"
#include "fold.h"
#include "reference.h"
#include "search.h"
#include "state.h"
#include "test.h"
#include "text.h"
using namespace biblia;
namespace {
const char* const OTHERS[] = {"la", "en", "de", "fr", "es", "pl"};
const Bible& other(const std::string& id) {
    static std::map<std::string, Bible> all;
    Bible& b = all[id];
    if (b.books().empty()) {
        std::ifstream f("data/bible-" + id + ".dat", std::ios::binary);
        std::stringstream s;
        s << f.rdbuf();
        CHECK(b.load(s.str()));
    }
    return b;
}
// "Jn 3,16" of the Slovak text in another one
std::string moved(const char* place, const std::string& to) {
    Place p;
    CHECK(parseReference(bible(), place, p) != RefResult::NotReference);
    return label(other(to), placeIn(other(to), p, false), true);
}
std::string back(const std::string& from, const char* place) {
    Place p;
    CHECK(parseReference(other(from), place, p) != RefResult::NotReference);
    return label(bible(), placeIn(bible(), p, other(from).info().vulgate), true);
}
}
TEST(translations_are_whole) {
    EQ(bible().info().id, "sk"); CHECK(!bible().info().vulgate); EQ((int)bible().info().about.size(), 3);
    for (const std::string id : OTHERS) {
        const Bible& b = other(id);
        EQ(b.info().id, id); CHECK(!b.info().title.empty() && !b.info().language.empty() && !b.info().about.empty());
        EQ(b.info().vulgate, id != "fr");
        EQ((int)b.books().size(), 73);
        size_t chapters = 0, verses = 0;
        for (auto& k : b.books()) for (auto& c : k.chapters) { ++chapters; verses += c.size(); for (auto v : c) CHECK(!v.empty()); }
        EQ((int)chapters, 1334); CHECK(verses > 35500 && verses < 35850);
    }
    EQ(std::string(other("en").verse({0, 0, 0})), "In the beginning God created heaven, and earth.");
    EQ(label(other("en"), {49, 2, 15}, true), "Jn 3:16"); EQ(label(other("de"), {49, 2, 15}, true), "Joh 3,16");
}
TEST(places_are_read_back_in_every_translation) {  // so are bookmarks stored
    for (const std::string id : OTHERS) {
        const Bible& b = other(id);
        for (int i = 0; i < 73; ++i) {
            const int c = static_cast<int>(b.books()[i].chapters.size()) - 1, v = static_cast<int>(b.books()[i].chapters[c].size()) - 1;
            Place p;
            CHECK(parseReference(b, label(b, {i, c, v}, true), p) == RefResult::Ok); CHECK(p == (Place{i, c, v}));
            CHECK(parseReference(b, b.books()[i].name + " 1,1", p) == RefResult::Ok); CHECK(p == (Place{i, 0, 0}));
        }
        Place p;
        CHECK(parseReference(b, "1 Kor 13", p) == RefResult::Ok); CHECK(p == (Place{52, 12, 0}));  // the hint of the search
        CHECK(parseReference(b, "Jn 3,16", p) == RefResult::Ok); CHECK(p == (Place{49, 2, 15}));
    }
}
TEST(numbers_of_psalms) {
    EQ(moved("Ž 8,2", "en"), "Ps 8:2"); EQ(moved("Ž 9,21", "en"), "Ps 9:21"); EQ(moved("Ž 10,1", "en"), "Ps 9:22"); EQ(moved("Ž 10,18", "en"), "Ps 9:39");
    EQ(moved("Ž 23,1", "en"), "Ps 22:1"); EQ(moved("Ž 114,8", "en"), "Ps 113:8"); EQ(moved("Ž 115,1", "en"), "Ps 113:9"); EQ(moved("Ž 115,18", "en"), "Ps 113:26");
    EQ(moved("Ž 116,9", "en"), "Ps 114:9"); EQ(moved("Ž 116,10", "en"), "Ps 115:1"); EQ(moved("Ž 117,1", "en"), "Ps 116:1"); EQ(moved("Ž 146,1", "en"), "Ps 145:1");
    EQ(moved("Ž 147,11", "en"), "Ps 146:11"); EQ(moved("Ž 147,12", "en"), "Ps 147:1"); EQ(moved("Ž 148,1", "en"), "Ps 148:1"); EQ(moved("Ž 23,1", "fr"), "Ps 23,1");
    EQ(moved("Joel 3,1", "en"), "Joel 2:28"); EQ(moved("Joel 4,1", "en"), "Joel 3:1"); EQ(moved("Mal 3,19", "en"), "Mal 4:1"); EQ(moved("Mal 3,18", "en"), "Mal 3:18");
    EQ(back("en", "Ps 9:22"), "Ž 10,1"); EQ(back("en", "Ps 22:1"), "Ž 23,1"); EQ(back("en", "Ps 113:9"), "Ž 115,1"); EQ(back("en", "Ps 115:1"), "Ž 116,10");
    EQ(back("en", "Ps 147:9"), "Ž 147,20"); EQ(back("fr", "Ps 23,1"), "Ž 23,1");
}
TEST(numbers_there_and_back) {
    const Bible &sk = bible(), &en = other("en");
    int lost = 0;
    for (int i = 0; i < 73; ++i)
        for (int c = 0; c < (int)sk.books()[i].chapters.size(); ++c)
            for (int v = 0; v < (int)sk.books()[i].chapters[c].size(); ++v) {
                const Place p = placeIn(en, {i, c, v}, false);
                CHECK(en.valid(p));
                lost += !(placeIn(sk, p, true) == Place{i, c, v});
            }
    CHECK(lost < 150);  // the last verses of chapters that are shorter in the other one
    CHECK(sk.valid(placeIn(sk, {99, 99, 999}, true)));
}
TEST(words_of_translations) {
    EQ(fold("cælum Cœna große"), "caelum coena grosse");
    Search la(other("la"));
    EQ(la.find("\"caelum et terram\"", {0, 1}).places.size() > 0, true); CHECK(la.find("\"caelum et terram\"", {0, 1}).places[0] == (Place{0, 0, 0}));
    Search de(other("de"));
    CHECK(de.find("dreissig", {0, 73}).places.size() > 10);
}
TEST(one_verse_without_the_whole_text) {
    for (const std::string id : OTHERS) {
        std::ifstream f("data/bible-" + id + ".dat", std::ios::binary);
        std::stringstream s;
        s << f.rdbuf();
        const std::string file = s.str();
        const Bible& b = other(id);
        for (const Place p : {Place{0, 0, 0}, Place{20, 22, 0}, Place{20, 9, 17}, Place{33, 2, 0}, Place{43, 2, 23}, Place{49, 2, 15}, Place{72, 21, 20}, Place{20, 11, 8}}) {
            std::string name, words;
            CHECK(oneVerse(file, p, false, name, words));
            const Place q = placeIn(b, p, false);
            EQ(name, label(b, q, true)); EQ(words, std::string(b.verse(q)));
        }
    }
    std::string a, b;
    CHECK(!oneVerse("", {0, 0, 0}, false, a, b)); CHECK(!oneVerse("no text\n", {0, 0, 0}, false, a, b));
}
TEST(marks_are_common_to_all_translations) {
    State s;
    s.opened = true;
    s.place = {20, 22, 0};
    const Bible& sk = bible();
    for (int i = 0; i < 73; ++i) {  // the last verses are those that others may not have
        const int c = (int)sk.books()[i].chapters.size() - 1;
        s.toggleBookmark({i, c, (int)sk.books()[i].chapters[c].size() - 1});
    }
    for (int c = 0; c < 150; ++c) s.toggleHighlight({20, c, (int)sk.books()[20].chapters[c].size() - 1});
    const std::string stored = saveState(s, sk);
    for (const std::string id : OTHERS) {
        const Bible& b = other(id);
        State there = loadState(stored, b);
        CHECK(there.place == (Place{20, id == "fr" ? 22 : 21, 0}));
        EQ((int)there.bookmarks.size(), 73); EQ((int)there.highlights.size(), 150);
        for (const Place& p : there.bookmarks) CHECK(b.valid(placeIn(b, p, b.info().vulgate)));
        there.place = {20, 21, 0};
        if (id == "fr") there.place.chapter = 22;
        const State again = loadState(saveState(there, b), sk);
        CHECK(again.bookmarks == s.bookmarks); CHECK(again.highlights == s.highlights); CHECK(again.place == s.place);
    }
    // and every verse of another one comes back to itself
    const Bible& en = other("en");
    for (int i = 0; i < 73; ++i)
        for (int c = 0; c < (int)en.books()[i].chapters.size(); ++c)
            for (int v = 0; v < (int)en.books()[i].chapters[c].size(); ++v) {
                Place p;
                CHECK(readStoredPlace(en, storedPlace(en, {i, c, v}), p)); CHECK(p == (Place{i, c, v}));
            }
}
