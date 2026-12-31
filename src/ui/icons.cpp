#include "icons.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <tuple>
#include <vector>

#include "platform.h"

namespace biblia {

namespace {
// Lines in a square of 100: M move, L line, Q curve (its handle, its end), Z back to the beginning, O circle (middle, radius).
const char* path(Icon icon) {
    switch (icon) {
        case Icon::Book: return "M50 28 Q34 17 9 20 L9 78 Q34 75 50 85 Q66 75 91 78 L91 20 Q66 17 50 28 L50 85";
        case Icon::Search: return "O43 43 30 M65 65 L90 90";
        case Icon::Bookmark: return "M25 11 L75 11 L75 89 L50 68 L25 89 Z";
        case Icon::Marker: return "M13 87 L18 66 L68 16 L84 32 L34 82 Z M57 27 L73 43";
        case Icon::Settings: return "M10 30 L50 30 M76 30 L90 30 O63 30 13 M10 70 L24 70 M50 70 L90 70 O37 70 13";
        case Icon::Back: return "M64 14 L28 50 L64 86";
        case Icon::Next: return "M36 14 L72 50 L36 86";
        case Icon::Close: return "M20 20 L80 80 M80 20 L20 80";
        case Icon::Return: return "M34 16 L12 38 L34 60 M12 38 L62 38 Q88 38 88 61 Q88 84 62 84 L42 84";
        case Icon::Clock: return "O50 50 38 M50 27 L50 51 L66 61";
        case Icon::Info: return "O50 50 38 M50 47 L50 70 M50 30 L50 31";
        default: return "";
    }
}

struct Point { double x, y; };
struct Line { Point a, b; };

std::vector<Line> lines(const char* p) {
    std::vector<Line> out;
    Point at = {0, 0}, start = at;
    const auto number = [&p] {
        char* end;
        const double v = std::strtod(p, &end);
        p = end;
        return v;
    };
    const auto to = [&](Point q) { out.push_back({at, q}); at = q; };
    const auto point = [&] { const double x = number(); return Point{x, number()}; };
    while (*p) {
        switch (*p++) {
            case 'M': at = start = point(); break;
            case 'L': to(point()); break;
            case 'Z': to(start); break;
            case 'Q': {
                const Point a = at, b = point(), c = point();
                for (int i = 1; i <= 12; ++i) {
                    const double t = i / 12.0, s = 1 - t;
                    to({s * s * a.x + 2 * s * t * b.x + t * t * c.x, s * s * a.y + 2 * s * t * b.y + t * t * c.y});
                }
                break;
            }
            case 'O': {
                const Point m = point();
                const double r = number();
                at = {m.x + r, m.y};
                for (int i = 1; i <= 36; ++i) to({m.x + r * std::cos(i * 0.17453293), m.y + r * std::sin(i * 0.17453293)});
                break;
            }
            default: break;  // spaces
        }
    }
    return out;
}

double distance(const Line& l, double x, double y) {
    const double dx = l.b.x - l.a.x, dy = l.b.y - l.a.y, length = dx * dx + dy * dy;
    const double t = length > 0 ? std::max(0.0, std::min(1.0, ((x - l.a.x) * dx + (y - l.a.y) * dy) / length)) : 0;
    return std::hypot(x - l.a.x - t * dx, y - l.a.y - t * dy);
}

double share(double v) { return std::max(0.0, std::min(1.0, v)); }  // how much of a point is covered
}  // namespace

void drawIcon(Icon icon, int x, int y, int size, int grey, int background) {
    if (icon == Icon::None || size <= 0) return;
    static std::map<std::tuple<Icon, int, int, int>, std::vector<unsigned char>> drawn;
    std::vector<unsigned char>& image = drawn[std::make_tuple(icon, size, grey, background)];
    if (image.empty()) {
        const std::vector<Line> all = lines(path(icon));
        const double scale = size / 100.0, half = std::max(1.0, 3.1 * scale);
        for (int j = 0; j < size; ++j)
            for (int i = 0; i < size; ++i) {
                double d = 1000;
                for (const Line& l : all) d = std::min(d, distance(l, (i + 0.5) / scale, (j + 0.5) / scale));
                image.push_back(static_cast<unsigned char>(background + (grey - background) * share(half - d * scale + 0.5) + 0.5));
            }
    }
    pf::image(x - size / 2, y - size / 2, size, size, image);
}

void drawBox(int x, int y, int w, int h, int r, int t, int line, int inside, int outside) {
    r = std::max(0, std::min(r, std::min(w, h) / 2));
    pf::fill(x + r, y, w - 2 * r, h, inside);
    pf::fill(x, y + r, r, h - 2 * r, inside);
    pf::fill(x + w - r, y + r, r, h - 2 * r, inside);
    if (t > 0) {
        pf::fill(x + r, y, w - 2 * r, t, line);
        pf::fill(x + r, y + h - t, w - 2 * r, t, line);
        pf::fill(x, y + r, t, h - 2 * r, line);
        pf::fill(x + w - t, y + r, t, h - 2 * r, line);
    }
    if (!r) return;
    static std::map<std::tuple<int, int, int, int, int>, std::vector<unsigned char>> drawn;
    for (int c = 0; c < 4; ++c) {
        std::vector<unsigned char>& corner = drawn[std::make_tuple(r, t, line, inside, outside * 4 + c)];
        if (corner.empty())
            for (int j = 0; j < r; ++j)
                for (int i = 0; i < r; ++i) {
                    const double d = std::hypot((c & 1 ? i : r - 1 - i) + 0.5, (c & 2 ? j : r - 1 - j) + 0.5);
                    const double in = share(r - t - d + 0.5), box = share(r - d + 0.5);
                    const double colour = t > 0 ? line + (inside - line) * in : inside;
                    corner.push_back(static_cast<unsigned char>(outside + (colour - outside) * box + 0.5));
                }
        pf::image(c & 1 ? x + w - r : x, c & 2 ? y + h - r : y, r, r, corner);
    }
}

}  // namespace biblia
