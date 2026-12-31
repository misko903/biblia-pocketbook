#include "bible.h"
#include "test.h"
#include "text.h"
using namespace biblia;
TEST(whole_text) {
    const Bible& b = bible();
    EQ((int)b.books().size(), 73);
    size_t chapters = 0, verses = 0;
    for (auto& k : b.books()) for (auto& c : k.chapters) { ++chapters; verses += c.size(); for (auto v : c) CHECK(!v.empty()); }
    EQ((int)chapters, 1334); EQ((int)verses, 35751);
    EQ(b.books()[Bible::NEW_TESTAMENT].name, "Matúš");
    EQ(std::string(b.verse({0, 0, 0})), "Na počiatku stvoril Boh nebo a zem.");
    CHECK(b.verse({49, 2, 15}).find("Veď Boh tak miloval svet") == 0);
    EQ((int)b.books()[28].chapters.size(), 5); EQ((int)b.books()[28].chapters[2].size(), 66);  // Lamentations
    EQ(b.books()[58].name, "1. Solúnčanom");
}
TEST(places_out_of_range) {
    const Bible& b = bible();
    CHECK(b.valid({72, 21, 20})); CHECK(b.verse({49, 98, 0}).empty());
    for (Place p : {Place{49, 2, 999}, Place{-1, 0, 0}, Place{73, 0, 0}, Place{0, -1, 0}, Place{0, 0, -1}}) CHECK(!b.valid(p));
}
TEST(labels) {
    EQ(label(bible(), {49, 2, 15}, true), "Jn 3,16"); EQ(label(bible(), {49, 2, 15}, false), "Jn 3"); EQ(label(bible(), {99, 0, 0}, true), "");
    CHECK((Place{1, 2, 3} < Place{1, 3, 0})); CHECK((Place{1, 2, 3} == Place{1, 2, 3}));
}
TEST(damaged_text) {
    Bible b;
    for (const char* t : {"", "Verse without a book\n", "#Name\n=\nx\n", "#Name|N\nx\n", "#Name|N\n=\n", "#Name|N\n", "#Name|N\n=\nx"}) { CHECK(!b.load(t)); CHECK(b.books().empty()); }
    CHECK(b.load("#Name|N\n=\nx\n")); EQ(std::string(b.verse({0, 0, 0})), "x");
}
