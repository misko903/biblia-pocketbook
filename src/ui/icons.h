// Icons and round corners with smooth edges, computed in the size that is needed; no pictures in the package.
#pragma once
namespace biblia {
enum class Icon { None, Home, Check, Book, List, Search, Bookmark, Marker, Settings, Update, Back, Next, Close, Return, Clock, Info, Up, Down, Calendar, Note };
void drawIcon(Icon icon, int x, int y, int size, int grey, int background);  // the middle is in x, y
// The rectangle with corners of the given radius, a line of the given thickness inside of its edge; outside is what is around it.
void drawBox(int x, int y, int w, int h, int radius, int thick, int line, int inside, int outside);
}  // namespace biblia
