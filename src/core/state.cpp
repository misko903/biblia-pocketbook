#include "state.h"

#include <algorithm>
#include <memory>

#include "cJSON.h"
#include "reference.h"

namespace biblia {

bool State::bookmarked(const Place& p) const { return std::find(bookmarks.begin(), bookmarks.end(), p) != bookmarks.end(); }

void State::toggleBookmark(const Place& p) {
    const auto it = std::find(bookmarks.begin(), bookmarks.end(), p);
    if (it != bookmarks.end()) bookmarks.erase(it);
    else bookmarks.insert(bookmarks.begin(), p);
}

void State::toggleHighlight(const Place& p) {
    if (!highlights.erase(p)) highlights.insert(p);
}

void State::remember(const std::string& query) {
    if (query.empty()) return;
    searches.erase(std::remove(searches.begin(), searches.end(), query), searches.end());
    searches.insert(searches.begin(), query);
    if (searches.size() > SEARCHES) searches.resize(SEARCHES);
}

std::string saveState(const State& s, const Bible& b) {
    std::unique_ptr<cJSON, void (*)(cJSON*)> root(cJSON_CreateObject(), cJSON_Delete);
    cJSON_AddNumberToObject(root.get(), "version", 1);
    if (s.opened) cJSON_AddStringToObject(root.get(), "place", label(b, s.place, true).c_str());
    if (s.away) cJSON_AddStringToObject(root.get(), "origin", label(b, s.origin, true).c_str());
    cJSON_AddNumberToObject(root.get(), "font", s.fontSize);
    cJSON_AddNumberToObject(root.get(), "spacing", s.spacing);
    const auto add = [&](const char* key, const std::string& text) {
        cJSON* a = cJSON_GetObjectItemCaseSensitive(root.get(), key);
        if (!a) a = cJSON_AddArrayToObject(root.get(), key);
        cJSON_AddItemToArray(a, cJSON_CreateString(text.c_str()));
    };
    for (const Place& p : s.bookmarks) add("bookmarks", label(b, p, true));
    for (const Place& p : s.highlights) add("highlights", label(b, p, true));
    for (const std::string& q : s.searches) add("searches", q);
    char* text = cJSON_Print(root.get());
    const std::string out = text ? text : "";
    cJSON_free(text);
    return out;
}

State loadState(const std::string& json, const Bible& b, bool* whole) {
    State s;
    std::unique_ptr<cJSON, void (*)(cJSON*)> root(cJSON_Parse(json.c_str()), cJSON_Delete);
    if (whole) *whole = cJSON_IsObject(root.get());
    if (!cJSON_IsObject(root.get())) return s;
    const auto item = [&](const char* key) { return cJSON_GetObjectItemCaseSensitive(root.get(), key); };
    const auto place = [&](const cJSON* v, Place& p) { return cJSON_IsString(v) && parseReference(b, v->valuestring, p) == RefResult::Ok; };
    const auto number = [&](const char* key, int count, int& out) {
        if (cJSON_IsNumber(item(key))) out = std::max(0, std::min(item(key)->valueint, count - 1));
    };
    s.opened = place(item("place"), s.place);
    s.away = s.opened && place(item("origin"), s.origin);
    number("font", State::FONTS, s.fontSize);
    number("spacing", State::SPACINGS, s.spacing);
    const cJSON* v = nullptr;
    Place p;
    cJSON_ArrayForEach(v, item("bookmarks")) if (place(v, p) && !s.bookmarked(p)) s.bookmarks.push_back(p);
    cJSON_ArrayForEach(v, item("highlights")) if (place(v, p)) s.highlights.insert(p);
    cJSON_ArrayForEach(v, item("searches")) if (cJSON_IsString(v) && s.searches.size() < State::SEARCHES) s.searches.push_back(v->valuestring);
    return s;
}

}  // namespace biblia
