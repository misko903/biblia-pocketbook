// The real text, loaded once for all tests.
#pragma once
#include <fstream>
#include <sstream>
#include "bible.h"
inline const biblia::Bible& bible() {
    static biblia::Bible b;
    if (b.books().empty()) {
        std::ifstream f("data/bible.dat", std::ios::binary);
        std::stringstream s;
        s << f.rdbuf();
        b.load(s.str());
    }
    return b;
}
