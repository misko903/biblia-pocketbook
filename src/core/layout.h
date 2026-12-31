// Breaks a chapter into lines and pages.
#pragma once
#include <functional>
#include <string>
#include <string_view>
#include <vector>
namespace biblia {
struct Piece {  // a word or the number of a verse; y is the middle of the line
    int x, y, w;
    std::string text;
    int verse;
    bool number;
};
struct Page {
    std::vector<Piece> pieces;
    int firstVerse = 0, lastVerse = 0;
};
struct LayoutSpec { int width, height, lineHeight, space, title; };  // title: left free at the top of the first page
using Measure = std::function<int(const std::string& word, bool number)>;
std::vector<Page> layoutChapter(const std::vector<std::string_view>& verses, const LayoutSpec& spec, const Measure& measure);  // at least one page
int pageOfVerse(const std::vector<Page>& pages, int verse);  // where the verse begins
}
