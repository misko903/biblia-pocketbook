// The notes to verses: writing one, its screen and the marks at the edge of the page.
#include "app.h"
#include "i18n.h"

namespace biblia {

// As the other marks: of a verse that this translation does not have it belongs to the nearest one.
const Place* App::noteOf(const Place& p) const {
    for (const auto& n : state_.notes)
        if (nearest(n.first) == p) return &n.first;
    return nullptr;
}

// p is a key of state_.notes, or a verse that has none.
void App::openNote(const Place& p) {
    noteAt_ = p;
    noteFrom_ = screen_;
    notePage_ = 0;
    open(Screen::Note);
}

void App::writeNote(const Place& p) {
    noteAt_ = p;
    writing_ = true;
    window_ = Window::None;
    const auto old = state_.notes.find(p);
    pf::keyboard(std::string(T("note")) + "  " + label(bible_, nearest(p), true), old == state_.notes.end() ? "" : old->second);
}

void App::noteTyped(const std::string& words) {
    const bool had = state_.notes.count(noteAt_);
    if (had && words.find_first_not_of(" \r\n\t") == std::string::npos) return askNoteDelete();
    state_.setNote(noteAt_, words);
    notePage_ = 0;
    draw(true);
    save();
}

void App::askNoteDelete() {
    say(T("note_delete_ask"), "note_delete", [this] {
        state_.notes.erase(noteAt_);
        window_ = Window::None;
        if (screen_ == Screen::Note) screen_ = noteFrom_;
        draw(false);
        save();
    });
}

void App::drawNote() {
    const Place p = nearest(noteAt_);
    const auto note = state_.notes.find(noteAt_);
    header(label(bible_, p, true), false);
    const int left = u(56), w = pf::width() - 2 * left, size = 38, line = u(size * 4 / 3);
    int y = paragraph(left + u(30), u(160), w - u(30), std::string(bible_.verse(p)), 30, 5);
    pf::fill(left, u(134), u(6), y - u(154), 120);
    y += u(40);
    const int low = bottom() - u(130), arrows = low - u(50), fit = std::max(1, (arrows - u(60) - y) / line);
    const std::vector<std::string> lines = wrapped(note == state_.notes.end() ? "" : note->second, size, w, false);
    notePages_ = (static_cast<int>(lines.size()) + fit - 1) / fit;
    notePage_ = std::min(notePage_, notePages_ - 1);
    for (int i = notePage_ * fit; i < std::min(static_cast<int>(lines.size()), (notePage_ + 1) * fit); ++i, y += line) text(left, y, lines[i], size, LEFT, w);
    if (notePages_ > 1) {
        if (notePage_ > 0) arrow(u(80), arrows, -1, [this] { turn(-1); });
        if (notePage_ + 1 < notePages_) arrow(pf::width() - u(80), arrows, 1, [this] { turn(1); });
        text(pf::width() / 2, arrows, std::to_string(notePage_ + 1) + " / " + std::to_string(notePages_), 30, CENTER, u(300));
    }
    const int n = noteFrom_ == Screen::Marks ? 3 : 2, x = u(40), part = (pf::width() - 2 * x + u(12)) / n;
    button({x, low, part - u(12), u(100)}, T("note_edit"), [this] { writeNote(noteAt_); }, false, 32, Icon::Marker);
    button({x + part, low, part - u(12), u(100)}, T("note_delete"), [this] { askNoteDelete(); }, false, 32, Icon::Close);
    if (n > 2) button({x + 2 * part, low, part - u(12), u(100)}, T("note_read"), [this, p] { lookAt(p); draw(false); save(); }, false, 32, Icon::Book);
}

// Beside the line where the verse begins on this page; the next one goes lower when two begin on one line.
void App::drawNoteMarks() {
    struct Mark { int y; Place note; };
    std::vector<Mark> marks;
    for (const auto& n : state_.notes) {
        const Place p = nearest(n.first);
        if (p.book != state_.place.book || p.chapter != state_.place.chapter) continue;
        const auto& pieces = pages_[page_].pieces;
        const auto first = std::find_if(pieces.begin(), pieces.end(), [&](const Piece& k) { return k.verse == p.verse; });
        if (first != pieces.end()) marks.push_back({top() + first->y, n.first});
    }
    const int n = static_cast<int>(marks.size());
    if (!n) return;
    const int step = std::min(u(50), (bottom() - top()) / n);
    std::stable_sort(marks.begin(), marks.end(), [](const Mark& a, const Mark& b) { return a.y < b.y; });
    for (int i = 1; i < n; ++i) marks[i].y = std::max(marks[i].y, marks[i - 1].y + step);
    for (int i = n - 1, lowest = bottom() - step / 2; i >= 0; --i, lowest -= step) marks[i].y = std::min(marks[i].y, lowest);
    for (int i = 0; i < n; ++i) {
        const int y = marks[i].y;
        drawIcon(Icon::Note, pf::width() - u(28), y, std::min(u(42), step), 0, 255);
        const int from = std::max(y - step, i ? (y + marks[i - 1].y) / 2 : 0), to = std::min(y + step, i + 1 < n ? (y + marks[i + 1].y) / 2 : bottom());
        const Place note = marks[i].note;
        buttons_.push_back({{pf::width() - u(100), from, u(100), to - from}, [this, note] { openNote(note); }});
    }
}

}  // namespace biblia
