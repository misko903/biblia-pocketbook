#include "fold.h"
#include "reference.h"
#include "test.h"
#include "text.h"
using namespace biblia;
namespace {
RefResult parse(const std::string& s) { Place p; return parseReference(bible(), s, p); }
std::string at(const std::string& s) {
    Place p;
    if (parseReference(bible(), s, p) != RefResult::Ok) return "no";
    return std::to_string(p.book) + " " + std::to_string(p.chapter) + " " + std::to_string(p.verse);
}
}
TEST(folding) {
    EQ(fold("Žalmy ĽŔÔ"), "zalmy lro"); EQ(fold("áäčďéíĺľňóôŕšťúýž ÁÄČĎÉÍĹĽŇÓÔŔŠŤÚÝŽ"), "aacdeillnoorstuyz aacdeillnoorstuyz");
    EQ(fold("„Boh“ 3"), "„boh“ 3"); EQ(fold("\xC5"), "\xC5");  // a cut letter
}
TEST(references) {
    EQ(at("Jn 3,16"), "49 2 15"); EQ(at("jn3:16"), "49 2 15"); EQ(at("  Jn  3 , 16 "), "49 2 15"); EQ(at("Ján 3"), "49 2 0");
    EQ(at("1 Kor 13,4-7"), "52 12 3"); EQ(at("1. Korinťanom 13"), "52 12 0"); EQ(at("1kor 13,4.7"), "52 12 3");
    EQ(at("z 23"), "20 22 0"); EQ(at("Žalm 23"), "20 22 0"); EQ(at("Zjv"), "72 0 0"); EQ(at("Jób 3"), "19 2 0"); EQ(at("mat 5"), "46 4 0");
    EQ(at("1 Jn 4,8"), "68 3 7"); EQ(at("Matúš"), "46 0 0"); EQ(at("Nár 1,1"), "28 0 0");
}
TEST(references_out_of_range) {
    for (const char* s : {"Jn 99", "Jn 3,999", "Jn 0", "Jn 3,0", "Jn 99999999999", "Jn 3,99999999999"}) CHECK(parse(s) == RefResult::OutOfRange);
}
TEST(not_references) {
    for (const char* s : {"", " ", "láska", "mat", "3", "3,16", "Boh 3", "ko 3", "Jn 3 láska", "Jn 3,", "1", "4 Kor 1", "Jn -3"}) CHECK(parse(s) == RefResult::NotReference);
}
