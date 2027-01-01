// The reading plan: its choice, the reading of the day and its card on the home screen.
#include <algorithm>

#include "app.h"
#include "i18n.h"

namespace biblia {

namespace {
const char* const NAMES[PLANS] = {"plan_bible", "new_testament", "plan_gospels"};
std::string days(int plan, int day) { return std::to_string(day) + " / " + std::to_string(planDays(plan)); }
}  // namespace

int App::drawToday(int y) {
    const int plan = state_.plan, done = state_.planDone[plan], all = planDays(plan), today = pf::now().day;
    const bool finished = done >= all, read = today && state_.planDay == today && done > 0;
    const Rect r = {u(40), y, pf::width() - u(80), u(192)}, b = {r.x + r.w - u(330), y + u(26), u(300), u(84)};
    const int x = r.x + u(40), w = b.x - u(20) - x;
    box(r, 34, 3);
    text(x, y + u(42), finished ? T(NAMES[plan]) : read ? T("plan_today") : T("plan") + std::string("  ") + days(plan, done + 1), 28, LEFT, w);
    text(x, y + u(90), finished ? T("plan_finished") : label(bible_, portion(bible_, plan, done)), 38, LEFT, w, true);
    const Rect bar = {x, y + u(142), r.w - u(80), u(18)};
    box(bar, 9, 2);
    if (done) box({bar.x, bar.y, std::max(bar.h, static_cast<int>(static_cast<long long>(bar.w) * done / all)), bar.h}, 9, 0, 0);
    if (read) button(b, T("plan_undo"), [this, done] { movePlan(done - 1, false); }, false, 30, Icon::Return);
    else if (finished) button(b, T("plan_choose"), [this] { open(Screen::Plan); }, false, 30);
    else button(b, T("plan_read"), [this, done] { movePlan(done + 1, true); }, true, 30, Icon::Check);
    buttons_.push_back({r, [this, finished] { finished ? open(Screen::Plan) : readPlan(); }});
    return r.y + r.h + u(24);
}

void App::readPlan() {
    const Portion today = portion(bible_, state_.plan, state_.planDone[state_.plan]);
    if (!state_.planBegun || !within(today, state_.planAt)) state_.planAt = today.from;
    if (state_.opened && !state_.away && !state_.inPlan) state_.origin = state_.place, state_.originWord = state_.word, state_.away = true;
    state_.planBegun = state_.inPlan = true;
    list_ = screen_;
    go(state_.planAt, false);
    draw(false);
    save();
}

void App::askPlanRead() {
    say(T("plan_ask"), "plan_read", [this] {
        screen_ = Screen::Home;
        movePlan(state_.planDone[state_.plan] + 1, true);
    });
}

void App::leavePlan() {
    state_.planBegun = false;
    if (!state_.inPlan) return;
    state_.inPlan = false;
    if (state_.away) state_.place = state_.origin, state_.word = state_.originWord, state_.away = false;
    marked_ = -1;
    list_ = Screen::Reading;
    layout();
}

void App::movePlan(int day, bool read) {
    leavePlan();
    window_ = Window::None;
    state_.planDone[state_.plan] = std::max(0, std::min(day, planDays(state_.plan)));
    state_.planDay = read ? pf::now().day : 0;
    draw(false);
    save();
}

void App::drawPlan() {
    header(T("plan"), false);
    const int left = u(40), w = pf::width() - 2 * left, row = u(144);
    int y = u(124);
    for (int i = 0; i < PLANS; ++i) {
        const Rect r = {left, y, w, row - u(10)};
        const bool chosen = i == state_.plan;
        if (chosen) box(r, 30, 3, 225);
        else if (i) pf::fill(left + u(36), y - u(6), w - u(72), 1, 150);
        text(left + u(36), y + u(45), T(NAMES[i]), 38, LEFT, w - u(150), true);
        const std::string length = std::to_string(planDays(i)) + " " + T("plan_days");
        text(left + u(36), y + u(95), state_.planDone[i] ? length + "  ·  " + T("plan_read") + " " + days(i, state_.planDone[i]) : length, 28, LEFT, w - u(150));
        if (chosen) drawIcon(Icon::Check, left + w - u(66), y + r.h / 2, u(54), 0, 225);
        buttons_.push_back({r, [this, i, chosen] {
            if (chosen) return open(Screen::Home);
            leavePlan();
            state_.plan = i;
            state_.planDay = 0;
            draw(false);
            save();
        }});
        y += row;
    }
    y += u(50);
    if (state_.plan < 0) {
        paragraph(left, y, w, T("plan_note"), 32);
        return;
    }
    const int plan = state_.plan, done = state_.planDone[plan], all = planDays(plan), middle = left + w / 2, side = u(160);
    text(left, y, T("plan_day"), 34, LEFT, w, true);
    y += u(40);
    button({left, y, side, u(104)}, "−", [this, done] { movePlan(done - 1, false); }, false, 48);
    button({left + w - side, y, side, u(104)}, "+", [this, done] { movePlan(done + 1, false); }, false, 48);
    text(middle, y + u(28), days(plan, std::min(done + 1, all)), 32, CENTER, w - 2 * side - u(40));
    text(middle, y + u(78), done >= all ? T("plan_finished") : label(bible_, portion(bible_, plan, done)), 36, CENTER, w - 2 * side - u(40), true);
    paragraph(left, y + u(170), w, T("plan_note"), 32);
    const int half = w / 2 - u(8), low = bottom() - u(130);
    button({left, low, half, u(100)}, T("plan_again"), [this] {
        say(T("plan_again_ask"), "plan_again", [this] { movePlan(0, false); });
    }, false, 34, Icon::Update);
    button({left + w - half, low, half, u(100)}, T("plan_off"), [this] {
        leavePlan();
        state_.plan = -1;
        draw(false);
        save();
    }, false, 34, Icon::Close);
}

}  // namespace biblia
