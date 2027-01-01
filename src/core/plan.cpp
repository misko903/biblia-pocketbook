#include "plan.h"

#include <algorithm>

namespace biblia {

namespace {
#include "plans.inc"
struct Plan { const unsigned char (*starts)[2]; int days, last; };  // last: its last book
template <int N> constexpr Plan plan(const unsigned char (&starts)[N][2], int last) { return {starts, N, last}; }
const Plan ALL[PLANS] = {plan(BIBLE, 72), plan(NEW_TESTAMENT, 72), plan(GOSPELS, 49)};

// Counted as in the Hebrew text; a chapter can begin inside of another one in this translation.
Place start(const Bible& b, const Plan& p, int day) { return placeIn(b, {p.starts[day][0], p.starts[day][1], 0}, false); }
}  // namespace

int planDays(int plan) { return ALL[plan].days; }

Portion portion(const Bible& b, int plan, int day) {
    const Plan& p = ALL[plan];
    day = std::max(0, std::min(day, p.days - 1));
    Portion t;
    t.from = start(b, p, day);
    if (day + 1 == p.days) {
        t.to = {p.last, static_cast<int>(b.books()[p.last].chapters.size()) - 1, 0};
    } else {
        t.to = start(b, p, day + 1);
        if (t.to.verse > 0) t.to.verse = 0;  // the next day goes on in the same chapter
        else if (t.to.chapter > 0) --t.to.chapter;
        else if (t.to.book > 0) --t.to.book, t.to.chapter = static_cast<int>(b.books()[t.to.book].chapters.size()) - 1;
    }
    if (t.to < Place{t.from.book, t.from.chapter, 0}) t.to = {t.from.book, t.from.chapter, 0};
    return t;
}

bool within(const Portion& t, const Place& p) { return !(p < t.from) && !(t.to < Place{p.book, p.chapter, 0}); }

std::string label(const Bible& b, const Portion& t) {
    if (t.from.book != t.to.book) return label(b, t.from, false) + " – " + label(b, t.to, false);
    const std::string first = b.books()[t.from.book].name + " " + std::to_string(t.from.chapter + 1);
    return t.from.chapter == t.to.chapter ? first : first + " – " + std::to_string(t.to.chapter + 1);
}

}  // namespace biblia
