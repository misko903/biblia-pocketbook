#pragma once
#include <string>
#include <string_view>
namespace biblia {
std::string fold(std::string_view utf8);  // small letters without accents, everything else stays
}
