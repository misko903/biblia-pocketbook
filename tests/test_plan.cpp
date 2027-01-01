#include <fstream>
#include <sstream>
#include "plan.h"
#include "state.h"
#include "test.h"
#include "text.h"
using namespace biblia;
namespace {
Place chapterAfter(const Bible& b, Place p) { ++p.chapter; if (p.chapter >= (int)b.books()[p.book].chapters.size()) p = {p.book + 1, 0, 0}; return p; }
// Every chapter is read, none is left out between two days, in the same order.
void whole(const Bible& b) {
    for (int plan = 0; plan < PLANS; ++plan) {
        Place next = {plan == 0 ? 0 : 46, 0, 0};
        for (int day = 0; day < planDays(plan); ++day) {
            const Portion t = portion(b, plan, day);
            CHECK(b.valid(t.from) && b.valid(t.to)); CHECK(within(t, t.from) && within(t, t.to)); CHECK(!label(b, t).empty());
            CHECK((t.from.book == next.book && t.from.chapter == next.chapter) || (t.from.verse > 0 && chapterAfter(b, {t.from.book, t.from.chapter, 0}) == next));
            next = chapterAfter(b, t.to);
        }
        EQ(next.book, plan == 2 ? 50 : 73); EQ(next.chapter, 0);
    }
}
}
TEST(plans_read_everything) {
    EQ(planDays(0), 365); EQ(planDays(1), 90); EQ(planDays(2), 30);
    whole(bible());
    EQ(label(bible(), portion(bible(), 0, -5)), label(bible(), portion(bible(), 0, 0))); CHECK(portion(bible(), 0, 999).to.book == 72);
}
TEST(plans_in_every_translation) {
    for (std::string id : {"la", "en", "de", "fr", "es", "pl"}) {
        std::ifstream f("data/bible-" + id + ".dat", std::ios::binary); std::stringstream s; s << f.rdbuf();
        Bible b; CHECK(b.load(s.str())); whole(b);
    }
}
TEST(plan_is_stored) {
    State s; CHECK(s.plan < 0); s.plan = 1; s.planDone[1] = 12; s.planDone[0] = 3; s.planDay = 740000; s.opened = s.inPlan = s.planBegun = true; s.planAt = {49, 2, 15};
    s = loadState(saveState(s, bible()), bible());
    EQ(s.plan, 1); EQ(s.planDone[1], 12); EQ(s.planDone[0], 3); EQ(s.planDone[2], 0); EQ(s.planDay, 740000); CHECK(s.inPlan && s.planBegun && s.planAt == (Place{49, 2, 15}));
    s = loadState(R"({"version":1,"plan":9,"planDone":[9999,-3,"a",7],"inPlan":true,"planAt":7})", bible());
    CHECK(s.plan < 0); EQ(s.planDone[0], 365); EQ(s.planDone[1], 0); EQ(s.planDone[2], 0); CHECK(!s.inPlan && !s.planBegun);
}
