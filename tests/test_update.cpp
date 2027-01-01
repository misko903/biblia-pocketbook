#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>

#include "../third_party/miniz/miniz.h"
#include "test.h"
#include "update.h"
using namespace biblia;
namespace fs = std::filesystem;
static const std::string ROOT = "build/test-update", OWN = "applications/biblia/", NONE = "(none)";
static void put(const std::string& name, const std::string& s) { fs::create_directories(fs::path(ROOT + "/" + name).parent_path()); std::ofstream(ROOT + "/" + name, std::ios::binary) << s; }
static std::string get(const std::string& name) {
    std::ifstream f(ROOT + "/" + name, std::ios::binary);
    return f ? std::string(std::istreambuf_iterator<char>(f), {}) : NONE;
}
static void pack(const std::vector<std::pair<std::string, std::string>>& files) {
    fs::remove(ROOT + "/p");
    for (auto& f : files) mz_zip_add_mem_to_archive_file_in_place((ROOT + "/p").c_str(), f.first.c_str(), f.second.data(), f.second.size(), nullptr, 0, 6);
}
static std::string asset(const std::string& v, const std::string& host = PROJECT, const std::string& digest = "sha256:" + std::string(64, 'a')) {
    return R"({"tag_name":"v)" + v + R"(","assets":[{"name":"biblia-pocketbook.zip","digest":")" + digest + R"(","browser_download_url":")" + host + "/releases/download/v" + v + R"(/biblia-pocketbook.zip"}]})";
}
TEST(versions) {
    CHECK(compareVersions("0.2.0", "0.10.0") < 0); CHECK(compareVersions("1.0", "1.0.0") == 0); CHECK(compareVersions("0.2.1", "0.2.0") > 0); CHECK(compareVersions("0.1.0", "dev-1234567") > 0);
}
TEST(newest_release) {
    Release r;
    CHECK(newestRelease("[" + asset("0.2.0") + "," + asset("0.10.0") + R"(,{"tag_name":"v0.11.0","assets":[]},{"tag_name":"v2.0","draft":true}])", r));
    EQ(r.version, "0.10.0"); EQ(r.sha256, std::string(64, 'a')); CHECK(r.url.find("/v0.10.0/") != std::string::npos);
    for (const std::string& bad : {std::string("[]"), std::string("<html>"), std::string(R"({"message":"limit"})"), std::string(), "[" + asset("1.0", "https://example.com") + "]", "[" + asset("1.0", PROJECT, "") + "]"}) CHECK(!newestRelease(bad, r));
}
TEST(update_is_installed_whole_or_not_at_all) {
    fs::remove_all(ROOT);
    put("a", "abc"); EQ(sha256File(ROOT + "/a"), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    put("a", "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq"); EQ(sha256File(ROOT + "/a"), "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
    EQ(sha256File(ROOT + "/nothing"), "");
    put(OWN + "biblia", "one"); put(OWN + "biblia-rk3566", "rk one"); put(OWN + "bible.dat", "text one");
    std::string error;
    pack({{OWN + "biblia", "two"}, {OWN + "biblia-rk3566", "rk two"}, {OWN + "bible.dat", "text two"}, {"applications/biblia.app", "app"}});
    CHECK(installPackage(ROOT + "/p", ROOT, error)); EQ(error, "");
    EQ(get(OWN + "biblia"), "two"); EQ(get(OWN + "biblia.old"), "one"); EQ(get(OWN + "biblia-rk3566.old"), "rk one"); EQ(get(OWN + "bible.dat"), "text two");
    EQ(get("applications/biblia.app"), "app"); EQ(get(OWN + "update.pending"), ""); EQ(get(OWN + "biblia.new"), NONE);
    confirmUpdate(ROOT + "/" + OWN);
    for (const char* f : {"biblia.old", "biblia-rk3566.old", "update.pending"}) EQ(get(OWN + f), NONE);
    // refused ones change nothing
    const auto refused = [&] { CHECK(!installPackage(ROOT + "/p", ROOT, error)); EQ(get(OWN + "biblia"), "two"); EQ(get(OWN + "biblia.new"), NONE); EQ(get(OWN + "update.pending"), NONE); };
    for (const char* name : {"applications/../system/x", "applications/biblia/../../x", "applications/other.app", "system/x"}) { pack({{OWN + "biblia", "bad"}, {name, "x"}}); refused(); }
    pack({{OWN + "readme", "x"}}); refused(); EQ(get(OWN + "readme"), NONE);
    pack({{OWN + "biblia", std::string(5000, 'z') + "end"}});
    std::string whole = get("p"); put("p", whole.substr(0, whole.size() / 2)); refused();
    put("p", "no package"); refused();
}
