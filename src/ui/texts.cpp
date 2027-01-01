// The translations: the choice of one and a verse in all of them. Everything stored is common to them.
#include <chrono>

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

bool App::loadText(const std::string& id) {
    std::string text;
    if (!readFile(textFile(id), text) || !bible_.load(std::move(text))) return false;
    text_ = id;
    search_.forget();
    for (auto& w : widths_) w.clear();
    return true;
}

void App::chooseText() {
    const std::string path = dir() + "/text.cfg";
    std::string id;
    const bool first = !fileExists(path) && !fileExists(dir() + "/state.cfg");
    if (readFile(path, id)) id = id.substr(0, id.find('\n'));
    else if (first) id = pf::language().substr(0, 2);
    if (id == "cs" || id == "cz") id = "sk";  // there is no free Czech one
    text_ = first ? "en" : "sk";
    for (const char* known : TEXTS)
        if (id == known) text_ = id;
    if (first) writeFile(path, text_ + "\n");  // the next time there will be a state
}

void App::changeText(const std::string& id) {
    if (id == text_) return back();
    const std::string before = text_, state = saveState(state_, bible_);
    if (!loadText(id)) {
        logLine("the text " + id + " cannot be read");
        loadText(before);
        return say(T("text_missing"));
    }
    state_ = loadState(state, bible_);
    chosen_ = Place();
    query_.clear();
    message_.clear();
    found_ = Found();
    book_ = -1;
    marked_ = -1;
    listPage_ = 0;
    list_ = Screen::Reading;
    const bool written = writeFile(dir() + "/text.cfg", id + "\n");
    if (state_.opened) {
        go(state_.place, false, state_.word);
        draw(false);
    } else {
        open(Screen::Books);
    }
    save(written);
}

// --- one verse in all of them ------------------------------------------------------------------

void App::compare(const Place& p) {
    compared_ = p;
    comparedFrom_ = screen_;
    const auto from = std::chrono::steady_clock::now();
    versions_ = {{text_, bible_.info().title, label(bible_, p, true), std::string(bible_.verse(p))}};
    for (const char* id : TEXTS) {
        std::string file;
        Version v;
        if (id == text_ || !readFile(textFile(id), file) || !oneVerse(file, p, bible_.info().vulgate, v.label, v.words)) continue;
        v.id = id;
        v.title = textInfo(file).title;
        versions_.push_back(v);
    }
    logLine("compare: " + std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - from).count()) + " ms");
    version_ = 0;
    open(Screen::Compare);
}

void App::drawCompare() {
    header(versions_[0].label, false);
    const int left = u(56), w = pf::width() - 2 * left, top = u(130), end = bottom() - u(90), size = 34;
    versionPages_ = {0};
    int y = top;
    for (int i = 0; i < static_cast<int>(versions_.size()); ++i) {
        const Version& v = versions_[i];
        const int height = u(74) + static_cast<int>(wrapped(v.words, size, w, false).size()) * u(size * 4 / 3) + u(14);
        if (y + height > end && y > top) {
            versionPages_.push_back(i);
            y = top;
        }
        if (versionPages_.back() == version_) {
            text(left, y + u(30), v.label + "  ·  " + v.title, 28, LEFT, w, true);
            paragraph(left, y + u(80), w, v.words, size);
            pf::fill(left, y + height - 1, w, 1, 120);
            const std::string id = v.id;
            buttons_.push_back({{0, y, pf::width(), height}, [this, id] {  // reads on in that translation
                if (comparedFrom_ == Screen::Home || !state_.opened) {
                    screen_ = Screen::Home;
                    lookAt(compared_);
                } else {
                    state_.place.verse = compared_.verse;
                    state_.word = 0;
                    go(state_.place, false);
                }
                if (id != text_) return changeText(id);
                draw(false);
                save();
            }});
        }
        y += height;
    }
    const int pages = static_cast<int>(versionPages_.size()), line = bottom() - u(46);
    if (pages < 2) return;
    const int page = static_cast<int>(std::find(versionPages_.begin(), versionPages_.end(), version_) - versionPages_.begin());
    if (page > 0) arrow(u(80), line, -1, [this] { turn(-1); });
    if (page + 1 < pages) arrow(pf::width() - u(80), line, 1, [this] { turn(1); });
    text(pf::width() / 2, line, std::to_string(page + 1) + " / " + std::to_string(pages), 30, CENTER, pf::width() - u(320));
}

void App::drawTexts() {
    header(T("translation"), false);
    const int left = u(40), w = pf::width() - 2 * left, row = u(166);
    int y = u(124);
    for (const char* known : TEXTS) {
        std::string beginning;
        if (!readFile(textFile(known), beginning, 4096)) continue;
        const TextInfo t = textInfo(beginning);
        if (t.id != known) continue;
        const Rect r = {left, y, w, row - u(10)};
        const bool chosen = t.id == text_;
        if (chosen) box(r, 30, 3, 225);
        else if (y > u(124)) pf::fill(left + u(36), y - u(6), w - u(72), 1, 150);
        text(left + u(36), y + u(32), t.abbr, 26, LEFT, w - u(150));
        text(left + u(36), y + u(77), t.title, 38, LEFT, w - u(150), true);
        text(left + u(36), y + u(122), t.language, 28, LEFT, w - u(150));
        if (chosen) drawIcon(Icon::Check, left + w - u(66), y + r.h / 2, u(54), 0, 225);
        const std::string id = t.id;
        buttons_.push_back({r, [this, id] { changeText(id); }});
        y += row;
    }
}

}  // namespace biblia
