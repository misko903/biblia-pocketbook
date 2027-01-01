// The translations. Each one has its own bookmarks and highlighted verses; the place, the letters and the searches go along.
#include "app.h"
#include "files.h"
#include "i18n.h"

namespace biblia {

namespace {
const char* const TEXTS[] = {"sk", "la", "en", "de", "fr", "es", "pl"};
}

std::string App::textFile(const std::string& id) {
    std::string path = pf::dataFile();
    return id == "sk" ? path : path.insert(path.rfind(".dat") == std::string::npos ? path.size() : path.rfind(".dat"), "-" + id);
}

std::string App::stateFile() const { return dir() + (text_ == "sk" ? "/state.cfg" : "/state-" + text_ + ".cfg"); }

bool App::loadText(const std::string& id) {
    std::string text;
    if (!readFile(textFile(id), text) || !bible_.load(std::move(text))) return false;
    text_ = id;
    search_.forget();
    for (auto& w : widths_) w.clear();
    return true;
}

void App::chooseText() {
    std::string id;
    if (readFile(dir() + "/text.cfg", id)) id = id.substr(0, id.find('\n'));
    else if (!fileExists(dir() + "/state.cfg")) id = pf::language().substr(0, 2);
    if (id == "cs" || id == "cz") id = "sk";  // there is no free Czech one
    text_ = fileExists(dir() + "/text.cfg") || fileExists(dir() + "/state.cfg") ? "sk" : "en";
    for (const char* known : TEXTS)
        if (id == known) text_ = id;
}

void App::changeText(const std::string& id) {
    if (id == text_) return back();
    store();
    const State old = state_;
    const std::string before = text_;
    const bool vulgate = bible_.info().vulgate;
    if (!loadText(id)) {
        logLine("the text " + id + " cannot be read");
        loadText(before);
        return say(T("text_missing"));
    }
    loadStored();
    state_.fontSize = old.fontSize;
    state_.spacing = old.spacing;
    state_.searches = old.searches;
    state_.opened = old.opened;
    state_.away = old.away;
    state_.place = placeIn(bible_, old.place, vulgate);
    state_.origin = placeIn(bible_, old.origin, vulgate);
    chosen_ = placeIn(bible_, chosen_, vulgate);
    query_.clear();
    message_.clear();
    found_ = Found();
    book_ = -1;
    marked_ = -1;
    listPage_ = 0;
    list_ = Screen::Reading;
    store();
    if (!writeFile(dir() + "/text.cfg", id + "\n")) logLine("cannot write the chosen text");
    if (!state_.opened) return open(Screen::Books);
    go(state_.place, false);
    draw(true);
}

void App::drawTexts() {
    header(T("translation"), false);
    const int left = u(60), w = pf::width() - 2 * left, row = u(140);
    int y = u(130);
    for (const char* known : TEXTS) {
        std::string beginning;
        if (!readFile(textFile(known), beginning, 4096)) continue;
        const TextInfo t = textInfo(beginning);
        if (t.id != known) continue;
        const bool chosen = t.id == text_;
        const Rect r = {left, y, w, row - u(20)};
        box(r, 16, chosen ? 0 : 3, chosen ? 0 : 255);
        text(left + u(36), y + u(40), t.language, 36, LEFT, w - u(72), true, chosen ? 255 : 0);
        text(left + u(36), y + u(84), t.title, 30, LEFT, w - u(72), false, chosen ? 255 : 0);
        const std::string id = t.id;
        buttons_.push_back({r, [this, id] { changeText(id); }});
        y += row;
    }
}

}  // namespace biblia
