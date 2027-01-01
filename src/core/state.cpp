#include "state.h"

#include <algorithm>
#include <memory>

#include "cJSON.h"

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

void State::setNote(const Place& p, const std::string& text) {
    std::string t = text;
    for (char& c : t)
        if (static_cast<unsigned char>(c) < ' ') c = ' ';
    const size_t a = t.find_first_not_of(' ');
    if (a == std::string::npos) notes.erase(p);
    else notes[p] = t.substr(a, t.find_last_not_of(' ') - a + 1);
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
    if (s.opened) cJSON_AddStringToObject(root.get(), "place", storedPlace(b, s.place).c_str());
    if (s.away) cJSON_AddStringToObject(root.get(), "origin", storedPlace(b, s.origin).c_str());
    if (s.opened && s.word) cJSON_AddNumberToObject(root.get(), "word", s.word);
    if (s.away && s.originWord) cJSON_AddNumberToObject(root.get(), "originWord", s.originWord);
    if (s.day) cJSON_AddNumberToObject(root.get(), "day", s.day);
    if (s.plan >= 0) cJSON_AddNumberToObject(root.get(), "plan", s.plan + 1);
    if (std::any_of(s.planDone, s.planDone + PLANS, [](int n) { return n > 0; })) cJSON_AddItemToObject(root.get(), "planDone", cJSON_CreateIntArray(s.planDone, PLANS));
    if (s.planDay) cJSON_AddNumberToObject(root.get(), "planDay", s.planDay);
    if (s.inPlan) cJSON_AddBoolToObject(root.get(), "inPlan", true);
    if (s.planBegun) cJSON_AddStringToObject(root.get(), "planAt", storedPlace(b, s.planAt).c_str());
    if (s.verseHidden) cJSON_AddBoolToObject(root.get(), "verseHidden", true);
    if (s.panelShown) cJSON_AddBoolToObject(root.get(), "panelShown", true);
    cJSON_AddNumberToObject(root.get(), "font", s.fontSize);
    cJSON_AddNumberToObject(root.get(), "spacing", s.spacing);
    const auto add = [&](const char* key, const std::string& text) {
        cJSON* a = cJSON_GetObjectItemCaseSensitive(root.get(), key);
        if (!a) a = cJSON_AddArrayToObject(root.get(), key);
        cJSON_AddItemToArray(a, cJSON_CreateString(text.c_str()));
    };
    for (const Place& p : s.bookmarks) add("bookmarks", storedPlace(b, p));
    for (const Place& p : s.highlights) add("highlights", storedPlace(b, p));
    if (!s.notes.empty()) {
        cJSON* all = cJSON_AddArrayToObject(root.get(), "notes");
        for (const auto& n : s.notes) {
            cJSON* one = cJSON_CreateObject();
            cJSON_AddStringToObject(one, "verse", storedPlace(b, n.first).c_str());
            cJSON_AddStringToObject(one, "text", n.second.c_str());
            cJSON_AddItemToArray(all, one);
        }
    }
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
    const auto place = [&](const cJSON* v, Place& p) { return cJSON_IsString(v) && readStoredPlace(b, v->valuestring, p); };
    const auto number = [&](const char* key, int count, int& out) {
        if (cJSON_IsNumber(item(key))) out = std::max(0, std::min(item(key)->valueint, count - 1));
    };
    s.opened = place(item("place"), s.place);
    s.away = s.opened && place(item("origin"), s.origin);
    if (s.opened) s.place = placeIn(b, s.place, b.info().vulgate);  // the nearest verse
    if (s.away) s.origin = placeIn(b, s.origin, b.info().vulgate);
    if (s.opened) number("word", 10000, s.word);
    if (s.away) number("originWord", 10000, s.originWord);
    number("day", 1000000, s.day);
    const cJSON* plan = item("plan");
    if (cJSON_IsNumber(plan) && plan->valueint >= 1 && plan->valueint <= PLANS) s.plan = plan->valueint - 1;
    for (int i = 0; i < PLANS; ++i) {
        const cJSON* done = cJSON_GetArrayItem(item("planDone"), i);
        if (cJSON_IsNumber(done)) s.planDone[i] = std::max(0, std::min(done->valueint, planDays(i)));
    }
    number("planDay", 1000000, s.planDay);
    s.planBegun = s.plan >= 0 && place(item("planAt"), s.planAt);
    if (s.planBegun) s.planAt = placeIn(b, s.planAt, b.info().vulgate);
    s.inPlan = s.planBegun && s.opened && cJSON_IsTrue(item("inPlan"));
    s.verseHidden = cJSON_IsTrue(item("verseHidden"));
    s.panelShown = cJSON_IsTrue(item("panelShown"));
    number("font", State::FONTS, s.fontSize);
    number("spacing", State::SPACINGS, s.spacing);
    const cJSON* v = nullptr;
    Place p;
    cJSON_ArrayForEach(v, item("bookmarks")) if (place(v, p) && !s.bookmarked(p)) s.bookmarks.push_back(p);
    cJSON_ArrayForEach(v, item("highlights")) if (place(v, p)) s.highlights.insert(p);
    cJSON_ArrayForEach(v, item("notes")) {
        const cJSON* words = cJSON_GetObjectItemCaseSensitive(v, "text");
        if (cJSON_IsString(words) && place(cJSON_GetObjectItemCaseSensitive(v, "verse"), p)) s.setNote(p, words->valuestring);
    }
    cJSON_ArrayForEach(v, item("searches")) if (cJSON_IsString(v) && s.searches.size() < State::SEARCHES) s.searches.push_back(v->valuestring);
    return s;
}

}  // namespace biblia
