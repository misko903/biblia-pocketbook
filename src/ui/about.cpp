// About the application and its new versions.
#include <strings.h>

#include <cstdio>

#include "app.h"
#include "files.h"
#include "i18n.h"
#include "qr.h"
#include "update.h"

namespace biblia {

void App::drawAbout() {
    header(T("about"), false);
    const int x = u(60), w = pf::width() - 2 * x;
    int y = u(170);
    drawIcon(Icon::Book, x + u(40), y, u(80), 0, 255);
    text(x + u(104), y, std::string(T("title")) + " " + pf::version(), 44, LEFT, w - u(104), true);
    y = paragraph(x, y + u(80), w, T("about_app"), 32) + u(30);
    text(x, y, T("about_text"), 36, LEFT, w, true);
    y = paragraph(x, y + u(60), w, T("about_translation"), 32) + u(10);
    y = paragraph(x, y, w, std::string(T("about_rights")) + " Spolok svätého Vojtecha, Trnava", 32) + u(10);
    y = paragraph(x, y, w, std::string(T("about_edition")) + " Peter Michalík, Zdenko Podobný, Viliam Púčik (spell.linux.sk/biblia-sk)", 32) + u(30);
    y = paragraph(x, y, w,
                  "“Spolok Svätého Vojtecha, Trnava is owner of the publishing rights for texts of old testament and new testament in "
                  "Slovak catholic translation. We grant permission for using this texts of Bible in computer viewing programms, "
                  "internet online bibles and mobile devices, and publishing this installation files on the internet.”", 28) + u(30);
    text(x, y, "GitHub", 36, LEFT, w, true);
    y = paragraph(x, y + u(60), w, T("about_source"), 32);
    text(x, y, std::string(PROJECT).substr(8), 32, LEFT, w);
    static QrCode code;
    if (code.size || makeQr(PROJECT, code)) {
        const int dot = u(8), left = (pf::width() - dot * code.size) / 2, top = y + u(70);
        for (int j = 0; j < code.size; ++j)
            for (int i = 0; i < code.size; ++i)
                if (code.at(i, j)) pf::fill(left + i * dot, top + j * dot, dot, dot, 0);
    }
}

// The window with a text; action is its button besides the one that closes it.
void App::say(const std::string& words, const char* action, std::function<void()> run) {
    note_ = words;
    noteAction_ = action;
    noteRun_ = std::move(run);
    window_ = Window::Note;
    draw(false);
}

// Only when it is asked for: otherwise the application never uses the network. Both wait for the answer; busy_ keeps the
// taps that come meanwhile, also from the window for the choice of a network, from starting anything.
void App::lookForUpdate() {
    if (busy_) return;
    busy_ = true;
    say(T("update_searching"));
    const std::string path = dir() + "/update.list";
    std::string list, error;
    const bool online = pf::connect();
    Release newest;
    const bool found = online && pf::download(RELEASES, path, error) && readFile(path, list) && newestRelease(list, newest);
    std::remove(path.c_str());
    busy_ = false;
    logLine("update: " + (found ? "newest " + newest.version : !online ? "no connection" : "no list " + error));
    if (!online) return say(T("update_offline"));
    if (!found) return say(T("update_failed"));
    if (compareVersions(newest.version, pf::version()) <= 0) return say(std::string(T("update_newest")) + " " + pf::version());
    say(std::string(T("update_found")) + " " + newest.version, "update_install", [this, newest] { install(newest.url, newest.sha256); });
}

void App::install(const std::string& url, const std::string& sha256) {
    if (busy_) return;
    busy_ = true;
    store();
    say(T("update_loading"));
    const std::string path = dir() + "/update.download";  // in system, and not .zip: no book for the reader
    std::string error;
    bool ok = pf::download(url, path, error);
    if (ok && strcasecmp(sha256File(path).c_str(), sha256.c_str())) {
        ok = false;
        error = "damaged";
    }
    ok = ok && installPackage(path, pf::storage(), error);
    std::remove(path.c_str());
    busy_ = false;
    logLine(ok ? "update: installed" : "update: " + error);
    if (!ok) return say(T("update_failed"));
    say(T("update_done"), "update_end", [this] { home(); });
}

}  // namespace biblia
