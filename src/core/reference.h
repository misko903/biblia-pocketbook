#pragma once
#include <string>
#include "bible.h"
namespace biblia {
enum class RefResult { NotReference, OutOfRange, Ok };
// "Jn 3,16", "1 Kor 13", "Žalm 23": the abbreviation of a book or the beginning of its name, accents do not matter.
RefResult parseReference(const Bible& b, const std::string& text, Place& out);
}
