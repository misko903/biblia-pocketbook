#pragma once
#include <string>
#include "bible.h"
namespace biblia {
// Name: only a book was written; "mal" may as well be a word to look for.
enum class RefResult { NotReference, OutOfRange, Name, Ok };
// "Jn 3,16", "1 Kor 13", "Žalm 23": the abbreviation of a book or the beginning of its name, accents do not matter.
RefResult parseReference(const Bible& b, const std::string& text, Place& out);
}
