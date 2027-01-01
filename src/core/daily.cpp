#include "daily.h"

#include <algorithm>
#include <cstdlib>

namespace biblia {

const std::vector<const char*> DAILY = {
    "Gn 1,27", "Gn 28,15", "Ex 14,14", "Ex 20,2-3", "Nm 6,24-26", "Dt 6,4-5", "Dt 31,6", "Joz 1,9", "1 Sam 16,7", "2 Sam 22,31",
    "1 Krn 16,34", "Neh 8,10", "Tob 12,8", "Jób 19,25", "Jób 42,2", "Ž 4,9", "Ž 16,8", "Ž 16,11", "Ž 18,3", "Ž 19,2", "Ž 23,1-3", "Ž 23,4",
    "Ž 25,4-5", "Ž 27,1", "Ž 27,14", "Ž 32,8", "Ž 34,9", "Ž 34,19", "Ž 37,4-5", "Ž 42,2", "Ž 46,2", "Ž 46,11", "Ž 51,12", "Ž 55,23",
    "Ž 62,2", "Ž 63,2", "Ž 73,26", "Ž 84,11", "Ž 86,5", "Ž 90,12", "Ž 91,1-2", "Ž 91,11", "Ž 100,5", "Ž 103,1-2", "Ž 103,8", "Ž 118,24",
    "Ž 119,105", "Ž 121,1-2", "Ž 126,5", "Ž 127,1", "Ž 130,5", "Ž 133,1", "Ž 136,1", "Ž 139,14", "Ž 139,23-24", "Ž 143,8", "Ž 145,18",
    "Ž 147,3", "Prís 3,5-6", "Prís 4,23", "Prís 15,1", "Prís 16,3", "Prís 16,9", "Prís 17,17", "Prís 18,10", "Kaz 3,1", "Pies 8,7",
    "Múd 3,1", "Múd 11,24", "Sir 2,1", "Sir 6,14", "Sir 28,2", "Iz 7,14", "Iz 9,5", "Iz 12,2", "Iz 26,3", "Iz 30,15", "Iz 40,8", "Iz 40,31",
    "Iz 41,10", "Iz 43,1", "Iz 43,18-19", "Iz 49,15", "Iz 53,5", "Iz 54,10", "Iz 55,6", "Iz 55,8-9", "Iz 58,7", "Iz 61,1", "Jer 1,5",
    "Jer 17,7", "Jer 29,11", "Jer 31,3", "Ez 36,26", "Dan 3,52", "Oz 6,6", "Joel 2,13", "Mich 6,8", "Nah 1,7", "Hab 3,18", "Sof 3,17",
    "Zach 9,9", "Mal 3,20", "Mt 4,4", "Mt 5,3", "Mt 5,8", "Mt 5,9", "Mt 5,14", "Mt 5,16", "Mt 5,44", "Mt 6,21", "Mt 6,33", "Mt 6,34",
    "Mt 7,7", "Mt 7,12", "Mt 11,28", "Mt 11,29-30", "Mt 16,24", "Mt 18,20", "Mt 19,26", "Mt 22,37-39", "Mt 25,40", "Mt 28,20", "Mk 1,15",
    "Mk 8,36", "Mk 9,23", "Mk 10,45", "Mk 11,24", "Mk 12,30", "Lk 1,37", "Lk 1,38", "Lk 1,46-47", "Lk 2,10-11", "Lk 2,14", "Lk 6,36",
    "Lk 6,38", "Lk 9,23", "Lk 11,28", "Lk 12,34", "Lk 15,7", "Lk 19,10", "Lk 23,42-43", "Jn 1,1", "Jn 1,14", "Jn 1,29", "Jn 3,16",
    "Jn 4,14", "Jn 6,35", "Jn 6,68", "Jn 8,12", "Jn 8,32", "Jn 10,10", "Jn 10,11", "Jn 11,25", "Jn 13,34", "Jn 14,1", "Jn 14,6", "Jn 14,27",
    "Jn 15,5", "Jn 15,12", "Jn 15,13", "Jn 16,33", "Jn 20,29", "Jn 21,17", "Sk 1,8", "Sk 2,42", "Sk 4,12", "Sk 20,35", "Rim 5,5", "Rim 5,8",
    "Rim 8,28", "Rim 8,31", "Rim 8,38-39", "Rim 10,9", "Rim 12,2", "Rim 12,12", "Rim 12,21", "Rim 15,13", "1 Kor 1,18", "1 Kor 2,9",
    "1 Kor 3,16", "1 Kor 10,13", "1 Kor 13,4-5", "1 Kor 13,13", "1 Kor 15,57", "1 Kor 16,13-14", "2 Kor 4,18", "2 Kor 5,17", "2 Kor 9,7",
    "2 Kor 12,9", "Gal 2,20", "Gal 5,22-23", "Gal 6,2", "Gal 6,9", "Ef 2,8", "Ef 3,20", "Ef 4,32", "Ef 6,10", "Flp 1,6", "Flp 2,3",
    "Flp 4,4", "Flp 4,6", "Flp 4,7", "Flp 4,13", "Kol 3,2", "Kol 3,13", "Kol 3,14", "Kol 3,23", "1 Sol 5,16-18", "1 Tim 4,12", "2 Tim 1,7",
    "2 Tim 3,16", "2 Tim 4,7", "Hebr 4,12", "Hebr 4,16", "Hebr 11,1", "Hebr 12,1-2", "Hebr 13,8", "Jak 1,5", "Jak 1,17", "Jak 1,22",
    "Jak 4,8", "1 Pt 2,9", "1 Pt 3,15", "1 Pt 5,7", "2 Pt 3,9", "1 Jn 1,9", "1 Jn 3,1", "1 Jn 3,18", "1 Jn 4,7", "1 Jn 4,16", "1 Jn 4,19",
    "1 Jn 5,14", "Zjv 3,20", "Zjv 21,4", "Zjv 21,5",
};

bool passage(const Bible& b, const std::string& text, Passage& out) {
    const size_t dash = text.find('-'), comma = text.find(',');
    Place p;
    if (!readStoredPlace(b, text.substr(0, dash), p)) return false;
    out.place = placeIn(b, p, b.info().vulgate);
    const int count = dash == std::string::npos ? 1 : std::atoi(text.c_str() + dash + 1) - std::atoi(text.c_str() + comma + 1) + 1;
    const int rest = static_cast<int>(b.books()[out.place.book].chapters[out.place.chapter].size()) - out.place.verse;
    out.verses = std::max(1, std::min(count, rest));
    return true;
}

Passage dailyPassage(const Bible& b, long day) {
    const long n = static_cast<long>(DAILY.size());
    Passage p;
    passage(b, DAILY[(day % n + n) % n * 97 % n], p);  // neighbours in the list are not neighbours in time
    return p;
}

std::string label(const Bible& b, const Passage& p) {
    return label(b, p.place, true) + (p.verses > 1 ? "-" + std::to_string(p.place.verse + p.verses) : "");
}

std::string words(const Bible& b, const Passage& p) {
    std::string out;
    for (int i = 0; i < p.verses; ++i) out += (i ? " " : "") + std::string(b.verse({p.place.book, p.place.chapter, p.place.verse + i}));
    return out;
}

}  // namespace biblia
