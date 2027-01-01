#include "desktop.h"
#include "i18n.h"
#include "test.h"
using namespace biblia;
TEST(languages_are_complete) {
    EQ((int)languages().size(), 15);
    for (auto& l : languages()) EQ((int)textCount(l), (int)textCount("en"));
    EQ(setLang("sk_SK"), "sk"); EQ(std::string(T("title")), "Biblia"); EQ(setLang("CZ"), "cs"); EQ(setLang("ja"), "en");
}
TEST(menu_entry) {
    const std::string v = R"({"applications":{"PB_Chess":{"path":"x"},"UR_biblia":{}},"view":{"groups":[{"title":"@General","apps":["PB_Calc"]},{"title":"@Games","apps":["PB_Chess"]},{"title":"@User","apps":["UR_biblia"]}]}})";
    std::string a, b; CHECK(addMenuEntry(v, "Biblia", a)); CHECK(a.find("UR_biblia") == std::string::npos);
    const size_t at = a.find("U_biblia", a.find("@General")); CHECK(at != std::string::npos && at < a.find("@Games")); CHECK(a.find("PB_Chess") != std::string::npos);
    CHECK(!addMenuEntry(a, "Biblia", b)); CHECK(addMenuEntry(a, "Bible", b)); CHECK(!addMenuEntry("{}", "x", b)); CHECK(!addMenuEntry("", "x", b));
}
