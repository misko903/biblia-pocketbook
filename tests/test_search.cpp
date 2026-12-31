#include <chrono>
#include "search.h"
#include "test.h"
#include "text.h"
using namespace biblia;
namespace { Search& search() { static Search s(bible()); return s; }
bool has(const Found& f, Place p) { for (auto& q : f.places) if (q == p) return true; return false; } }
TEST(finds_words) {
    Found f = search().find("na pociatku stvoril", {});
    CHECK(!f.places.empty() && f.places[0] == (Place{0, 0, 0})); CHECK(!f.more);
    CHECK(search().find("NA POČIATKU", {}).places == search().find("na pociatku", {}).places);
    CHECK(has(search().find("miloval jednorodeneho", {}), {49, 2, 15}));       // in any order, not next to each other
    CHECK(has(search().find("jednorod", {}), {49, 2, 15})); CHECK(!has(search().find("norodeneho", {}), {49, 2, 15}));  // only beginnings
}
TEST(finds_phrases) {
    CHECK(has(search().find("\"boh tak miloval\"", {}), {49, 2, 15})); CHECK(has(search().find("„Boh tak miloval“ svet", {}), {49, 2, 15}));
    CHECK(!has(search().find("\"tak boh miloval\"", {}), {49, 2, 15})); CHECK(has(search().find("\"boh tak", {}), {49, 2, 15}));
}
TEST(search_limits) {
    Found f = search().find("a", {}, 500); EQ((int)f.places.size(), 500); CHECK(f.more);
    for (size_t i = 1; i < f.places.size(); ++i) CHECK(f.places[i - 1] < f.places[i]);
    f = search().find("boh", {46, 73}, 100000); CHECK(!f.places.empty() && !f.more); for (auto& p : f.places) CHECK(p.book >= 46);
    f = search().find("boh", {49, 50}, 100000); for (auto& p : f.places) EQ(p.book, 49);
    for (const char* q : {"", "  ,", "\"\"", "xqzw", "–"}) CHECK(search().find(q, {}).places.empty());
}
TEST(search_is_fast) {
    search().find("boh", {});
    const auto t = std::chrono::steady_clock::now(); search().find("xqzw", {});
    const int ms = (int)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t).count();
    std::printf("  search %d ms\n", ms); CHECK(ms < 100);
}
