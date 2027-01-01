#include "update.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <vector>
#ifdef _WIN32
#include <io.h>
#define fsync _commit
#else
#include <unistd.h>
#endif

#include "../../third_party/miniz/miniz.h"
#include "cJSON.h"

namespace fs = std::filesystem;

namespace biblia {

const char* const PROJECT = "https://github.com/misko903/biblia-pocketbook";
const char* const RELEASES = "https://api.github.com/repos/misko903/biblia-pocketbook/releases?per_page=10";

namespace {
const char* const PACKAGE = "biblia-pocketbook.zip";
const std::string TOP = "applications/", OWN = TOP + "biblia/";
const char* const PROGRAMS[] = {"biblia", "biblia-allwinner", "biblia-rk3566"};  // the first one starts one of the others
const size_t MAX_FILES = 200, MAX_BYTES = 64 * 1024 * 1024;

std::string member(const cJSON* o, const char* name) {
    const char* s = cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(o, name));
    return s ? s : "";
}
bool begins(const std::string& s, const std::string& with) { return s.compare(0, with.size(), with) == 0; }

bool rename(const std::string& from, const std::string& to) {
    std::error_code e;
    fs::rename(from, to, e);
    return !e;
}
bool exists(const std::string& path) {
    std::error_code e;
    return fs::exists(path, e);
}
void remove(const std::string& path) {
    std::error_code e;
    fs::remove(path, e);
}

bool write(const std::string& path, const void* data, size_t size) {
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    bool ok = std::fwrite(data, 1, size, f) == size;
    ok = std::fflush(f) == 0 && fsync(fileno(f)) == 0 && ok;
    ok = std::fclose(f) == 0 && ok;
    std::error_code e;
    if (ok) fs::permissions(path, fs::perms(0755), e);  // the storage of the reader does not know them
    return ok;
}

// The previous programs, if there are any, stand in for the new ones again.
void returnPrograms(const std::string& own) {
    for (int i = 2; i >= 0; --i)
        if (exists(own + PROGRAMS[i] + ".old")) rename(own + PROGRAMS[i] + ".old", own + PROGRAMS[i]);
}

bool keepPrograms(const std::string& own) {
    for (const char* p : PROGRAMS) remove(own + p + ".old");  // those of an update long ago must not come back
    for (const char* p : PROGRAMS)
        if (exists(own + p) && !rename(own + p, own + p + ".old")) return false;
    return true;
}
}  // namespace

int compareVersions(const std::string& first, const std::string& second) {
    const char *a = first.c_str(), *b = second.c_str();
    for (int i = 0; i < 3; ++i) {
        char *endA, *endB;
        const long x = std::strtol(a, &endA, 10), y = std::strtol(b, &endB, 10);
        if (x != y) return x < y ? -1 : 1;
        a = *endA == '.' ? endA + 1 : "";
        b = *endB == '.' ? endB + 1 : "";
    }
    return 0;
}

bool newestRelease(const std::string& json, Release& out) {
    cJSON* all = cJSON_Parse(json.c_str());
    bool found = false;
    const cJSON *r, *a;
    cJSON_ArrayForEach(r, all) {
        std::string tag = member(r, "tag_name");
        if (begins(tag, "v")) tag.erase(0, 1);
        if (tag.empty() || tag[0] < '0' || tag[0] > '9' || cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(r, "draft"))) continue;
        if (found && compareVersions(tag, out.version) <= 0) continue;
        cJSON_ArrayForEach(a, cJSON_GetObjectItemCaseSensitive(r, "assets")) {
            const std::string url = member(a, "browser_download_url"), digest = member(a, "digest");
            // without a digest the download could not be checked
            if (member(a, "name") != PACKAGE || !begins(url, std::string(PROJECT) + "/") || !begins(digest, "sha256:") || digest.size() != 7 + 64) continue;
            out = {tag, url, digest.substr(7)};
            found = true;
        }
    }
    cJSON_Delete(all);
    return found;
}

// --- SHA-256 ----------------------------------------------------------------------------------

static uint32_t rotr(uint32_t x, int n) { return x >> n | x << (32 - n); }

static void shaBlock(uint32_t h[8], const uint8_t *p) {
    static const uint32_t K[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
    uint32_t w[64], v[8];
    for (int i = 0; i < 16; i++) w[i] = (uint32_t)p[4 * i] << 24 | (uint32_t)p[4 * i + 1] << 16 | (uint32_t)p[4 * i + 2] << 8 | p[4 * i + 3];
    for (int i = 16; i < 64; i++) {
        const uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ w[i - 15] >> 3;
        const uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ w[i - 2] >> 10;
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    memcpy(v, h, sizeof v);
    for (int i = 0; i < 64; i++) {
        const uint32_t s1 = rotr(v[4], 6) ^ rotr(v[4], 11) ^ rotr(v[4], 25);
        const uint32_t t1 = v[7] + s1 + ((v[4] & v[5]) ^ (~v[4] & v[6])) + K[i] + w[i];
        const uint32_t s0 = rotr(v[0], 2) ^ rotr(v[0], 13) ^ rotr(v[0], 22);
        const uint32_t t2 = s0 + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
        memmove(v + 1, v, 7 * sizeof *v);
        v[4] += t1;
        v[0] = t1 + t2;
    }
    for (int i = 0; i < 8; i++) h[i] += v[i];
}

static bool sha256(const char* path, char out[65]) {
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    uint8_t b[128];
    uint64_t total = 0;
    size_t n;
    while ((n = fread(b, 1, 64, f)) == 64) { shaBlock(h, b); total += 64; }
    const bool ok = !ferror(f);
    fclose(f);
    total = (total + n) * 8;
    memset(b + n, 0, sizeof b - n);
    b[n] = 0x80;
    const size_t end = n < 56 ? 64 : 128;
    for (int i = 0; i < 8; i++) b[end - 1 - i] = (uint8_t)(total >> (8 * i));
    shaBlock(h, b);
    if (end == 128) shaBlock(h, b + 64);
    for (int i = 0; i < 8; i++) sprintf(out + 8 * i, "%08x", (unsigned)h[i]);
    return ok;
}

std::string sha256File(const std::string& path) {
    char out[65];
    return sha256(path.c_str(), out) ? out : "";
}

// --- installation -----------------------------------------------------------------------------

bool installPackage(const std::string& path, const std::string& root, std::string& error) {
    mz_zip_archive zip;
    std::memset(&zip, 0, sizeof zip);
    if (!mz_zip_reader_init_file(&zip, path.c_str(), 0)) {
        error = "the package cannot be read";
        return false;
    }
    std::vector<std::string> targets;
    bool ok = true, program = false;
    mz_uint64 bytes = 0;
    for (mz_uint i = 0; ok && i < mz_zip_reader_get_num_files(&zip); ++i) {
        mz_zip_archive_file_stat st;
        const bool known = mz_zip_reader_file_stat(&zip, i, &st);
        const std::string name = known ? st.m_filename : "";
        // only its own files
        if ((name != TOP && name != TOP + "biblia.app" && !begins(name, OWN)) || name.find("..") != std::string::npos ||
            name.find('\\') != std::string::npos || targets.size() == MAX_FILES || (bytes += st.m_uncomp_size) > MAX_BYTES) {
            error = "the package has an unexpected content";
            ok = false;
            break;
        }
        if (st.m_is_directory) continue;
        const std::string target = root + "/" + name;
        std::error_code e;
        fs::create_directories(fs::path(target).parent_path(), e);
        size_t size = 0;
        void* data = mz_zip_reader_extract_to_heap(&zip, i, &size, 0);
        targets.push_back(target);
        ok = (data || !st.m_uncomp_size) && write(target + ".new", data, size);
        if (!ok) error = name + (data ? " cannot be written" : " is damaged");
        mz_free(data);
        if (name == OWN + PROGRAMS[0]) program = true;
    }
    mz_zip_reader_end(&zip);
    if (ok && !program) {
        error = "the package has no program";
        ok = false;
    }
    const std::string own = root + "/" + OWN, pending = own + "update.pending";
    if (ok && (!keepPrograms(own) || !write(pending, "", 0))) {
        error = "the previous version cannot be kept";
        returnPrograms(own);
        ok = false;
    }
    // from here on the launcher returns the old programs when anything goes wrong
    for (const std::string& target : targets) {
        if (!ok) {
            remove(target + ".new");
        } else if (!rename(target + ".new", target)) {
            error = target + " cannot be replaced";
            ok = false;
            remove(target + ".new");
            returnPrograms(own);
            remove(pending);
        }
    }
#ifndef _WIN32
    sync();
#endif
    return ok;
}

void confirmUpdate(const std::string& directory) {
    for (const char* name : {"update.pending", "update.tried", "biblia.old", "biblia-allwinner.old", "biblia-rk3566.old"})  // in this order
        remove(directory + "/" + name);
}

}  // namespace biblia
