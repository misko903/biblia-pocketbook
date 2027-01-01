// A new version of the application: which one there is, its check and its installation, as in brogue-pocketbook.
// No network here.
#pragma once
#include <string>
namespace biblia {
extern const char* const PROJECT;      // the address of the source code
extern const char* const RELEASES;     // where the list of versions is
struct Release { std::string version, url, sha256; };
int compareVersions(const std::string& a, const std::string& b);  // like 0.10.2; negative when a is older
// The newest release with a package in the answer of RELEASES; false: none, or not such an answer.
bool newestRelease(const std::string& json, Release& out);
std::string sha256File(const std::string& path);  // empty when it cannot be read
// Unpacks the package over the application: nothing is replaced until every file is unpacked. root is the storage of the
// reader. The previous programs stay as *.old until confirmUpdate; if the new one does not start, assets/biblia.app
// returns the old ones.
bool installPackage(const std::string& zip, const std::string& root, std::string& error);
void confirmUpdate(const std::string& directory);
}  // namespace biblia
