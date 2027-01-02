/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * YOURS (cowkit_winapi), requested by Forrest Cowcat. Source-level Win32 subset.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 * and associated documentation files, to deal in the software without restriction, subject to
 * the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
 */
// fonts_android.cpp: which file has a font, on Android (CowKit 0.39.21, requested by Forrest Cowcat).  No fontconfig there; the system's
// fonts are files in /system/fonts, readable by every app.  YOURS_FONT_DIR: another folder (tests on Linux).
#include "../../xcb/platform.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <unistd.h>
namespace yours::platform {
namespace {
std::string folder() {
    auto own = std::getenv("YOURS_FONT_DIR");
    return own && *own ? own : "/system/fonts";
}
const std::vector<std::string> &files() { // .ttf, .otf, .ttc, sorted
    static const std::vector<std::string> all = [] {
        std::vector<std::string> v;
        if (auto d = opendir(folder().c_str())) {
            while (auto e = readdir(d)) {
                const std::string n = e->d_name;
                if (n.size() > 4 && (!n.compare(n.size() - 4, 4, ".ttf") || !n.compare(n.size() - 4, 4, ".otf") || !n.compare(n.size() - 4, 4, ".ttc")))
                    v.push_back(n);
            }
            closedir(d);
        }
        std::sort(v.begin(), v.end());
        return v;
    }();
    return all;
}
bool there(const std::string &n) { return std::binary_search(files().begin(), files().end(), n); }
bool have(const std::string &n, const char *part) { return n.find(part) != n.npos; }
std::string plain(const std::string &s) { // "Courier New" -> "couriernew"
    std::string o;
    for (char c : s)
        if (c >= 'A' && c <= 'Z')
            o += char(c + 32);
        else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))
            o += c;
    return o;
}
} // namespace
bool findFont(const std::string &name, bool bold, bool italic, FontFile &out) {
    const auto want = plain(name);
    // what Windows' names mean: letters of one width, letters with serifs, the others
    static const char *const mono[] = {"DroidSansMono", "RobotoMono", "NotoSansMono", "CutiveMono", nullptr};
    static const char *const serif[] = {"NotoSerif", "DroidSerif", "SourceSansPro", nullptr};
    static const char *const sans[] = {"Roboto", "RobotoStatic", "NotoSans", "DroidSans", "SamsungOne", nullptr};
    const bool fixed = want.find("mono") != want.npos || want.find("courier") != want.npos || want.find("consol") != want.npos ||
                       want == "terminal" || want == "fixedsys";
    const bool feet = want.find("times") != want.npos || want.find("georgia") != want.npos || want == "serif";
    std::vector<std::string> families;
    for (auto &f : files()) // the font itself, when the system has it
        if (!want.empty() && plain(f.substr(0, f.find_first_of("-."))) == want)
            families.push_back(f.substr(0, f.find_first_of("-.")));
    for (auto list : {fixed ? mono : feet ? serif : sans, sans})
        for (auto p = list; *p; ++p)
            families.push_back(*p);
    const char *const style = bold ? italic ? "-BoldItalic" : "-Bold" : italic ? "-Italic" : "-Regular";
    for (auto &f : families)
        for (std::string s : {std::string(style), std::string("-Regular"), std::string()})
            for (auto end : {".ttf", ".otf", ".ttc"})
                if (there(f + s + end)) {
                    out.file = folder() + "/" + f + s + end;
                    out.bold = have(s, "Bold");
                    out.italic = have(s, "Italic");
                    return true;
                }
    for (auto &f : files())
        if (have(f, "-Regular") && !have(f, "Emoji") && !have(f, "Symbols")) {
            out.file = folder() + "/" + f;
            return true;
        }
    return false;
}
std::string findEmoji() {
    for (auto n : {"NotoColorEmoji.ttf", "SamsungColorEmoji.ttf", "NotoColorEmojiLegacy.ttf"})
        if (there(n))
            return folder() + "/" + n;
    return {};
}
std::vector<std::string> fontNames() {
    std::vector<std::string> v;
    for (auto &f : files())
        v.push_back(f.substr(0, f.find_first_of("-.")));
    v.erase(std::unique(v.begin(), v.end()), v.end());
    return v;
}
} // namespace yours::platform
