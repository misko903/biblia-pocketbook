#include "layout.h"
#include "test.h"
#include "text.h"
using namespace biblia;
namespace {
int measure(const std::string& s, bool number) { int n = 0; for (unsigned char c : s) n += (c & 0xC0) != 0x80; return n * (number ? 6 : 10); }
const LayoutSpec SPEC = {600, 800, 40, 8, 120};
std::string joined(const std::vector<Page>& pages) {
    std::string s;
    for (auto& p : pages) for (auto& k : p.pieces) if (!k.number) s += k.text;
    return s;
}
std::string joined(const std::vector<std::string_view>& verses) {
    std::string s;
    for (auto v : verses) for (char c : v) if (c != ' ') s += c;
    return s;
}
void sound(const std::vector<std::string_view>& verses, const LayoutSpec& spec) {
    const auto pages = layoutChapter(verses, spec, measure);
    EQ(joined(pages), joined(verses));
    int last = 0, number = 0;
    for (size_t i = 0; i < pages.size(); ++i) {
        CHECK(!pages[i].pieces.empty());
        for (size_t k = 0; k < pages[i].pieces.size(); ++k) {
            const Piece& p = pages[i].pieces[k];
            CHECK(p.x >= 0 && p.x + p.w <= spec.width); CHECK(p.y - spec.lineHeight / 2 >= (i ? 0 : spec.title) && p.y + spec.lineHeight / 2 <= spec.height);
            CHECK(p.verse >= pages[i].firstVerse && p.verse <= pages[i].lastVerse); CHECK(p.verse >= last); last = p.verse;
            if (!p.number) continue;
            EQ(p.verse, number); EQ(p.text, std::to_string(++number)); EQ(pageOfVerse(pages, p.verse), (int)i);
            CHECK(k + 1 < pages[i].pieces.size() && pages[i].pieces[k + 1].y == p.y);  // not alone at the end of a line
        }
    }
    EQ(number, (int)verses.size());
}
}
TEST(pages_hold_every_word) {
    for (Place p : {Place{49, 2, 0}, Place{20, 118, 0}, Place{30, 2, 0}, Place{35, 0, 0}, Place{16, 4, 0}}) sound(bible().books()[p.book].chapters[p.chapter], SPEC);
    sound(bible().books()[20].chapters[118], {600, 800, 80, 8, 120});  // twice as high lines
    CHECK(layoutChapter(bible().books()[20].chapters[118], SPEC, measure).size() > 5);
}
TEST(long_words_are_cut) {
    std::string w; for (int i = 0; i < 100; ++i) w += "ž";
    sound({std::string_view(w), "ab"}, {300, 800, 40, 8, 0});
    sound({"slovo", std::string_view(w)}, {300, 200, 40, 8, 100});
}
TEST(layout_extremes) {
    auto p = layoutChapter({}, SPEC, measure); EQ((int)p.size(), 1); CHECK(p[0].pieces.empty()); EQ(pageOfVerse(p, 5), 0);
    EQ(joined(layoutChapter({"ab cd"}, {1, 1, 40, 8, 120}, measure)), "abcd");  // ends even when nothing fits
}
