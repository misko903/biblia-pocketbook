#include "fold.h"
namespace biblia {
std::string fold(std::string_view s) {
    // U+00C0 to U+017F; a space: stays as it is
    static const char plain[] =
        "aaaaaa ceeeeiiii nooooo ouuuuy  aaaaaa ceeeeiiii nooooo ouuuuy y"
        "aaaaaaccccccccddddeeeeeeeeeegggggggghhhhiiiiiiiiii  jjkk lllllll"
        "lllnnnnnnn  oooooo  rrrrrrssssssssttttttuuuuuuuuuuuuwwyyyzzzzzzs";
    static_assert(sizeof plain == 0x180 - 0xC0 + 1, "one letter for every code");
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        if (c >= 'A' && c <= 'Z') {
            out += static_cast<char>(c + 32);
        } else if (c >= 0xC3 && c <= 0xC5 && i + 1 < s.size()) {
            const char p = plain[((c & 31) << 6 | (static_cast<unsigned char>(s[i + 1]) & 63)) - 0xC0];
            const int code = ((c & 31) << 6 | (static_cast<unsigned char>(s[i + 1]) & 63));
            if (code == 0xC6 || code == 0xE6) out += "ae";
            else if (code == 0x152 || code == 0x153) out += "oe";
            else if (code == 0xDF) out += "ss";
            else if (p == ' ') out.append(s.substr(i, 2));
            else out += p;
            ++i;
        } else {
            out += static_cast<char>(c);
        }
    }
    return out;
}
}  // namespace biblia
