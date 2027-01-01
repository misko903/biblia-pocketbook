// The verse of the day.
#pragma once
#include <vector>
#include "bible.h"
namespace biblia {
struct Passage {
    Place place;
    int verses = 1;
};
extern const std::vector<const char*> DAILY;  // the chosen places, in the Slovak way
bool passage(const Bible& b, const std::string& text, Passage& out);  // "Iz 43,18-19" where the translation has it
Passage dailyPassage(const Bible& b, long day);  // the same all day; all of them come before one comes again
std::string label(const Bible& b, const Passage& p);
std::string words(const Bible& b, const Passage& p);
}
