// The reading plans: which chapters belong to which day.
#pragma once
#include <string>
#include "bible.h"
namespace biblia {
constexpr int PLANS = 3;  // the whole Bible, the New Testament, the Gospels
int planDays(int plan);
struct Portion { Place from, to; };  // from a verse to the end of a chapter
Portion portion(const Bible& b, int plan, int day);  // days are counted from 0
bool within(const Portion& t, const Place& p);
std::string label(const Bible& b, const Portion& t);  // "Genezis 1 – 3", "Gn 50 – Ex 2"
}
