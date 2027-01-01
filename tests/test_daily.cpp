#include <set>
#include "daily.h"
#include "test.h"
#include "text.h"
using namespace biblia;
TEST(daily_verses_exist) {
    const Bible& b = bible();
    for (const char* t : DAILY) {
        Passage p;
        CHECK(passage(b, t, p));
        std::string l = label(b, p);
        EQ(l, std::string(t)); CHECK(words(b, p).size() > 20 && words(b, p).size() < 520);
    }
    EQ(words(b, dailyPassage(b, 5)), words(b, dailyPassage(b, 5)));
    std::set<std::string> all;
    for (long d = 739000; d < 739000 + (long)DAILY.size(); ++d) all.insert(label(b, dailyPassage(b, d)));
    EQ(all.size(), DAILY.size());
    CHECK(b.valid(dailyPassage(b, 0).place)); CHECK(b.valid(dailyPassage(b, -3).place));
}
