#pragma once
#include <string>
bool fileExists(const std::string& path);
bool readFile(const std::string& path, std::string& out, size_t most = static_cast<size_t>(-1));
bool writeFile(const std::string& path, const std::string& text);  // whole or not at all
bool moveFile(const std::string& from, const std::string& to);  // over the one that is there
void makeDirs(const std::string& path);
void logLine(const std::string& text);
