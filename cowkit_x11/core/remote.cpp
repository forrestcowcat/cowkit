/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
 * input through a backend (Qt 6 in cowkit_x11/qt; a Win32 GDI one is planned). Written from
 * scratch; the libX11 source files that do not talk to an X server are compiled as they are, and
 * these files take the place of the ones that do, one file each, under the same names.
 * Its first use: porting Consed to Windows with its own Motif code unchanged (the Consed 29 Motif
 * line, tier 3b). Consed was written by David Gordon in Phil Green's group at the University of
 * Washington (Department of Genome Sciences). With thanks to the University of Washington, and
 * to Phil Green, David Gordon and Brent Ewing, whose permission to port Consed made all of this
 * possible. Consed first came to its author in Gerard McNeil's bioinformatics course at York
 * College, City University of New York -- a course its author then dropped.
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
// remote.cpp -- CowKit 0.39.27 (log.txt: 0.39.28), requested by Forrest Cowcat (2027-01-01: "缺的只有"导出控件树"和"存 PNG"这两样。  这你是不也能补一下了？"):
// what the program shows, written to files (CowkitX11SavePng, CowkitX11SaveWindows, CowkitX11SaveWidgets), and the program used
// from outside through a folder (COWKIT_X11_REMOTE): include/cowkit_x11.h says how.  No backend is asked for more than
// XGetImage asks (be::topSurface, be::getPixels), so every backend has it, with a screen or without one.
#include "cowx11.h"
#include "png.h"

#include "../include/cowkit_x11.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <deque>
#include <string>
#include <vector>

using namespace cowx11;

namespace {

// ---- JSON
std::string quoted(const std::string& bytes, bool utf8)
{
    std::string out = "\"";
    for (unsigned char c : bytes) {
        if (c == '"' || c == '\\') {
            out += '\\';
            out += char(c);
        } else if (c == '\n') {
            out += "\\n";
        } else if (c == '\t') {
            out += "\\t";
        } else if (c < 0x20 || c == 0x7f) {
            char b[8];
            snprintf(b, sizeof b, "\\u%04x", unsigned(c));
            out += b;
        } else if (c < 0x80 || utf8) {
            out += char(c);
        } else {   // Latin-1, as X's STRING
            out += char(0xc0 | (c >> 6));
            out += char(0x80 | (c & 0x3f));
        }
    }
    return out + "\"";
}

std::string hexId(unsigned long id)
{
    char b[32];
    snprintf(b, sizeof b, "\"0x%lx\"", id);
    return b;
}

std::string titleOf(const Win* w)
{
    static const Atom netWmName = internAtom("_NET_WM_NAME", false);
    auto it = w->props.find(netWmName);
    if (it != w->props.end() && it->second.format == 8)
        return quoted(std::string(it->second.data.begin(), it->second.data.end()), true);
    it = w->props.find(XA_WM_NAME);
    if (it != w->props.end() && it->second.format == 8)
        return quoted(std::string(it->second.data.begin(), it->second.data.end()), false);
    return "\"\"";
}

std::string classOf(const Win* w)   // WM_CLASS: the instance's name, 0, the class's name, 0
{
    auto it = w->props.find(XA_WM_CLASS);
    if (it == w->props.end() || it->second.format != 8)
        return "\"\"";
    std::string s(it->second.data.begin(), it->second.data.end());
    const size_t zero = s.find('\0');
    if (zero != std::string::npos && zero + 1 < s.size())
        s = s.substr(zero + 1);
    const size_t end = s.find('\0');
    if (end != std::string::npos)
        s.erase(end);
    return quoted(s, false);
}

void windowJson(std::string& out, const Win* w, int depth)
{
    int rx = 0, ry = 0;
    rootPosition(w, rx, ry);
    const std::string pad(size_t(depth) * 2, ' ');
    out += pad + "{\"id\": " + hexId(w->id);
    if (isTopLevel(w)) {
        out += ", \"title\": " + titleOf(w) + ", \"class\": " + classOf(w);
        const int state = w->top ? be::topState(w->top, -1) : 0;
        out += std::string(", \"state\": \"") + (state == 1 ? "minimized" : state == 2 ? "maximized" : "normal") + "\"";
        if (w->overrideRedirect)
            out += ", \"override_redirect\": true";   // a menu, a tooltip: no title bar
    }
    char b[160];
    snprintf(b, sizeof b, ", \"x\": %d, \"y\": %d, \"w\": %d, \"h\": %d, \"mapped\": %s, \"shown\": %s", rx, ry, w->w, w->h,
             w->mapped ? "true" : "false", viewable(w) ? "true" : "false");
    out += b;
    if (w->inputOnly)
        out += ", \"input_only\": true";
    if (!w->kids.empty()) {
        out += ", \"children\": [\n";
        bool first = true;
        for (Window k : w->kids)
            if (const Win* kid = win(k)) {
                if (!first)
                    out += ",\n";
                first = false;
                windowJson(out, kid, depth + 1);
            }
        out += "\n" + pad + "]";
    }
    out += "}";
}

bool writeText(const std::string& path, const std::string& text)
{
    FILE* f = openFile(path, "wb");
    if (!f)
        return false;
    const bool ok = fwrite(text.data(), 1, text.size(), f) == text.size();
    return fclose(f) == 0 && ok;
}

bool shownTop(const Win* t)
{
    return t && t->top && t->mapped && !t->inputOnly && be::topState(t->top, -1) != 1;
}

CowkitX11WidgetsWriter widgetsWriter = nullptr;

}  // namespace

extern "C" int CowkitX11SavePng(unsigned long window, const char* path)
{
    if (!g.dpy || !path || !*path)
        return 0;
    const Win* root = win(g.root);
    if (!root)
        return 0;
    if (window == 0 || window == g.root) {
        // the screen, and further where a shown window goes past its right or lower edge (a screen without a monitor is small)
        int W = root->w, H = root->h;
        for (Window k : root->kids) {
            const Win* t = win(k);
            if (!shownTop(t))
                continue;
            if (t->x + t->w > W)
                W = t->x + t->w;
            if (t->y + t->h > H)
                H = t->y + t->h;
        }
        if (W > 16384)
            W = 16384;
        if (H > 16384)
            H = 16384;
        if (W <= 0 || H <= 0)
            return 0;
        std::vector<uint32_t> screen(size_t(W) * size_t(H), 0x5a6978u);   // where no window is
        std::vector<uint32_t> px;
        for (Window k : root->kids) {
            const Win* t = win(k);
            if (!shownTop(t))
                continue;
            // the part of it that is on the screen
            const int x0 = t->x < 0 ? -t->x : 0, y0 = t->y < 0 ? -t->y : 0;
            const int x1 = t->x + t->w > W ? W - t->x : t->w, y1 = t->y + t->h > H ? H - t->y : t->h;
            if (x1 <= x0 || y1 <= y0)
                continue;
            const int w = x1 - x0, h = y1 - y0;
            px.assign(size_t(w) * size_t(h), 0);
            be::getPixels(be::topSurface(t->top), x0, y0, w, h, px.data());
            for (int y = 0; y < h; ++y)
                memcpy(&screen[size_t(t->y + y0 + y) * size_t(W) + size_t(t->x + x0)], &px[size_t(y) * size_t(w)], size_t(w) * sizeof(uint32_t));
        }
        for (uint32_t& p : screen)
            p &= 0xffffffu;
        return writePng(path, W, H, screen.data()) ? 1 : 0;
    }
    Win* w = win(window);
    Win* t = w ? topOf(w) : nullptr;
    if (!w || !t || !t->top || !viewable(w) || w->inputOnly)
        return 0;
    int ox = 0, oy = 0;
    originOnSurface(w, ox, oy);
    // the part of it that is inside its top-level window
    const int x0 = ox < 0 ? -ox : 0, y0 = oy < 0 ? -oy : 0;
    const int x1 = ox + w->w > t->w ? t->w - ox : w->w, y1 = oy + w->h > t->h ? t->h - oy : w->h;
    if (x1 <= x0 || y1 <= y0)
        return 0;
    const int pw = x1 - x0, ph = y1 - y0;
    std::vector<uint32_t> px(size_t(pw) * size_t(ph), 0);
    be::getPixels(be::topSurface(t->top), ox + x0, oy + y0, pw, ph, px.data());
    for (uint32_t& p : px)
        p &= 0xffffffu;
    return writePng(path, pw, ph, px.data()) ? 1 : 0;
}

extern "C" int CowkitX11SaveWindows(const char* path)
{
    if (!g.dpy || !path || !*path)
        return 0;
    const Win* root = win(g.root);
    if (!root)
        return 0;
    std::string out = "{\n";
    char b[200];
    snprintf(b, sizeof b, "\"screen\": {\"w\": %d, \"h\": %d},\n\"pointer\": {\"x\": %d, \"y\": %d},\n", root->w, root->h, g.rootX, g.rootY);
    out += b;
    out += "\"focus\": " + (win(g.focus) ? hexId(g.focus) : std::string("null")) + ",\n";
    out += "\"active\": " + (win(g.activeTop) ? hexId(g.activeTop) : std::string("null")) + ",\n";
    out += "\"shown_by\": " + quoted(be::presentInfo(), true) + ",\n";
    out += "\"stacking\": \"the last top-level window is on top\",\n\"windows\": [\n";
    bool first = true;
    for (Window k : root->kids)
        if (const Win* t = win(k)) {
            if (!first)
                out += ",\n";
            first = false;
            windowJson(out, t, 1);
        }
    out += "\n]\n}\n";
    return writeText(path, out) ? 1 : 0;
}

extern "C" void CowkitX11SetWidgetsWriter(CowkitX11WidgetsWriter writer)
{
    widgetsWriter = writer;
}

extern "C" int CowkitX11SaveWidgets(const char* path)
{
    if (!g.dpy || !path || !*path || !widgetsWriter)
        return 0;
    return widgetsWriter(g.dpy, path) ? 1 : 0;
}

// ---- the folder (COWKIT_X11_REMOTE)
namespace {

struct Command {
    std::string line;
    bool quiet;   // a part of click / doubleclick / text: no line of its own in the result
};

std::string folder;
bool asked = false, ready = false, pending = false;   // pending: commands were taken, their result is not written yet
std::deque<Command> commands;
std::string result;
std::string logged;   // 0.39.28: the same round for log.txt
std::chrono::steady_clock::time_point goOn;   // a "wait": nothing before this

std::string inFolder(const std::string& name)
{
    if (name.empty())
        return name;
    const bool absolute = name[0] == '/' || name[0] == '\\' || (name.size() > 1 && name[1] == ':');
    return absolute ? name : folder + "/" + name;
}

std::vector<std::string> words(const std::string& line)
{
    std::vector<std::string> w;
    size_t i = 0;
    while (i < line.size()) {
        while (i < line.size() && (line[i] == ' ' || line[i] == '\t'))
            ++i;
        size_t j = i;
        while (j < line.size() && line[j] != ' ' && line[j] != '\t')
            ++j;
        if (j > i)
            w.push_back(line.substr(i, j - i));
        i = j;
    }
    return w;
}

bool number(const std::string& s, long& v)
{
    if (s.empty())
        return false;
    char* end = nullptr;
    v = strtol(s.c_str(), &end, 0);
    return end && *end == 0;
}

void say(const Command& c, bool ok, const std::string& what)
{
    if (c.quiet && ok)
        return;
    result += (ok ? "ok " : "error ") + c.line + (what.empty() ? "" : ": " + what) + "\n";
    logged += c.quiet ? "# (its part " + c.line + ")\n" : c.line + "\n";
    logged += std::string(ok ? "# ok" : "# error") + (what.empty() ? "" : ": " + what) + "\n";
}

// 0.39.28, requested by Forrest Cowcat (2027-01-01: "加啊"): log.txt in the folder, never emptied by us: every round that was
// done, with its time and every command's answer.  The answers and times are lines that begin with #, which command.txt
// skips: a copy of log.txt (or a part of it) is a command.txt that does the same again.  COWKIT_X11_REMOTE_LOG=0: no log.
bool logWanted()
{
    static const bool wanted = environmentValue("COWKIT_X11_REMOTE_LOG") != "0";
    return wanted;
}

std::string clockText()
{
    const time_t t = time(nullptr);
    struct tm parts;
#ifdef _WIN32   // MSVC and MinGW-w64 (which has no localtime_r); Cygwin is the other side
    localtime_s(&parts, &t);
#else
    localtime_r(&t, &parts);
#endif
    char s[40];
    strftime(s, sizeof s, "%Y-%m-%d %H:%M:%S", &parts);
    return s;
}

void toLog(const std::string& text)
{
    if (!logWanted() || text.empty())
        return;
    if (FILE* f = openFile(folder + "/log.txt", "ab")) {
        fwrite(text.data(), 1, text.size(), f);
        fclose(f);
    }
}

// the modifiers named after a key's name
unsigned int modifiersOf(const std::vector<std::string>& w, size_t from, bool& good)
{
    unsigned int state = 0;
    for (size_t i = from; i < w.size(); ++i) {
        if (w[i] == "shift")
            state |= ShiftMask;
        else if (w[i] == "ctrl" || w[i] == "control")
            state |= ControlMask;
        else if (w[i] == "alt")
            state |= Mod1Mask;
        else
            good = false;
    }
    return state;
}

// a key's name to the keysym CowkitX11TestKey takes (the unshifted one of its key) and Shift where the character needs it
bool keyOf(const std::string& name, unsigned long& keysym, unsigned int& state)
{
    KeySym k = XStringToKeysym(name.c_str());
    if (k == NoSymbol && name.size() == 1)
        k = (unsigned char)name[0];
    if (k == NoSymbol)
        return false;
    bool shifted = false;
    if (!keycodeOf(k, shifted))
        return false;
    if (shifted)
        state |= ShiftMask;
    keysym = k;
    return true;
}

void pause(int ms)
{
    goOn = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
}

void one(const Command& c)
{
    const std::vector<std::string> w = words(c.line);
    const std::string& name = w[0];
    long a = 0, b = 0, button = 1;
    if (name == "screen" && w.size() == 2) {
        say(c, CowkitX11SavePng(0, inFolder(w[1]).c_str()) != 0, "");
    } else if (name == "png" && w.size() == 3 && number(w[2], a)) {
        say(c, CowkitX11SavePng((unsigned long)a, inFolder(w[1]).c_str()) != 0, "");
    } else if (name == "windows" && w.size() == 2) {
        say(c, CowkitX11SaveWindows(inFolder(w[1]).c_str()) != 0, "");
    } else if (name == "widgets" && w.size() == 2) {
        if (!widgetsWriter)
            say(c, false, "this program has no writer for its widgets (cowkit_x11/xm/widgets_xm.cpp)");
        else
            say(c, CowkitX11SaveWidgets(inFolder(w[1]).c_str()) != 0, "");
    } else if (name == "move" && w.size() == 3 && number(w[1], a) && number(w[2], b)) {
        CowkitX11TestMotion(int(a), int(b));
        say(c, true, "");
    } else if ((name == "press" || name == "release") && w.size() <= 2 && (w.size() == 1 || number(w[1], button)) && button >= 1 && button <= 5) {
        CowkitX11TestButton(int(button), name == "press");
        say(c, true, "");
    } else if ((name == "click" || name == "doubleclick") && (w.size() == 3 || w.size() == 4) && number(w[1], a) && number(w[2], b) &&
               (w.size() == 3 || number(w[3], button)) && button >= 1 && button <= 5) {
        const std::string n = std::to_string(button);
        std::vector<std::string> parts = { "move " + w[1] + " " + w[2], "wait 40", "press " + n, "wait 40", "release " + n, "wait 60" };
        if (name == "doubleclick")
            parts.insert(parts.end(), { "press " + n, "wait 40", "release " + n, "wait 60" });
        for (size_t i = parts.size(); i-- > 0; )
            commands.push_front({ parts[i], true });
        say(c, true, "");
    } else if ((name == "key" || name == "keydown" || name == "keyup") && w.size() >= 2) {
        bool good = true;
        unsigned int state = modifiersOf(w, 2, good);
        unsigned long keysym = 0;
        if (!good || !keyOf(w[1], keysym, state)) {
            say(c, false, "no such key or modifier");
        } else {
            if (name != "keyup")
                CowkitX11TestKey(keysym, state, 1);
            if (name != "keydown")
                CowkitX11TestKey(keysym, state, 0);
            say(c, true, "");
        }
    } else if (name == "text") {
        size_t at = c.line.find("text") + 4;
        if (at < c.line.size())
            ++at;   // the one blank after the word
        const std::string text = at <= c.line.size() ? c.line.substr(at) : std::string();
        int missing = 0;
        for (unsigned char ch : text) {
            unsigned long keysym = 0;
            unsigned int state = 0;
            bool shifted = false;
            if (ch == '\t')
                keysym = XK_Tab;
            else if (keycodeOf(ch, shifted))
                keysym = ch;   // Latin-1: the keysym is the character
            if (!keysym) {
                ++missing;
                continue;
            }
            if (shifted)
                state |= ShiftMask;
            CowkitX11TestKey(keysym, state, 1);
            CowkitX11TestKey(keysym, state, 0);
        }
        say(c, missing == 0, missing ? std::to_string(missing) + " characters have no key" : "");
    } else if (name == "wait" && w.size() == 2 && number(w[1], a) && a >= 0 && a <= 600000) {
        pause(int(a));
        say(c, true, "");
    } else if (name == "raise" && w.size() == 2 && number(w[1], a)) {
        const Win* t = win((unsigned long)a);
        if (t && t->top) {
            CowkitX11WindowState((unsigned long)a, "raise");
            say(c, true, "");
        } else {
            say(c, false, "no such top-level window");
        }
    } else if (name == "info" && w.size() == 1) {
        const Win* root = win(g.root);
        char s[160];
        snprintf(s, sizeof s, "screen %d %d pointer %d %d shown by ", root ? root->w : 0, root ? root->h : 0, g.rootX, g.rootY);
        say(c, true, std::string(s) + be::presentInfo());
    } else if (name == "end" && w.size() == 1) {
        CowkitX11TestEnd();
        say(c, true, "");
    } else {
        say(c, false, "not a command, or not its arguments (include/cowkit_x11.h)");
    }
}

void takeCommands()
{
    const std::string path = folder + "/command.txt";
    FILE* f = openFile(path, "rb");
    if (!f)
        return;
    std::string text;
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0)
        text.append(buf, n);
    fclose(f);
    if (text.empty() || text.back() != '\n')
        return;   // still being written: the next look
    if (remove(path.c_str()) != 0)
        return;   // (it is still open on the other side: Windows)
    remove((folder + "/result.txt").c_str());
    size_t i = 0;
    while (i < text.size()) {
        size_t j = text.find('\n', i);
        std::string line = text.substr(i, j - i);
        i = j + 1;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t'))
            line.pop_back();
        const size_t start = line.find_first_not_of(" \t");
        if (start == std::string::npos || line[start] == '#')
            continue;
        commands.push_back({ line.substr(start), false });
    }
    logged = "# " + clockText() + "\n";
    if (commands.empty())
        commands.push_back({ "wait 0", true });   // an empty file gets its (empty) result too
    result.clear();
    pending = true;
}

void finish()
{
    const std::string temp = folder + "/result.tmp", path = folder + "/result.txt";
    if (writeText(temp, result)) {
        remove(path.c_str());
        rename(temp.c_str(), path.c_str());
    }
    result.clear();
    toLog(logged);
    logged.clear();
    pending = false;
}

}  // namespace

extern "C" const char* CowkitX11RemoteFolder(void)
{
    if (!asked) {
        asked = true;
        folder = environmentValue("COWKIT_X11_REMOTE");
        while (folder.size() > 1 && (folder.back() == '/' || folder.back() == '\\'))
            folder.pop_back();
    }
    return folder.c_str();
}

namespace cowx11 {

// from CowkitX11WaitForEvents (core/api.cpp), between two waits, never inside an X call.  True: there is more to do soon
bool remoteWork()
{
    static bool inside = false;
    if (!*CowkitX11RemoteFolder() || !g.dpy || inside)
        return false;
    inside = true;
    if (!ready) {
        ready = true;
        remove((folder + "/result.txt").c_str());
        writeText(folder + "/ready.txt", std::string("cowkit_x11 remote 1\nshown by ") + be::presentInfo() + "\n");
        toLog("# " + clockText() + " cowkit_x11 remote 1 began, shown by " + be::presentInfo() + "\n");
    }
    if (commands.empty())
        takeCommands();
    while (!commands.empty() && std::chrono::steady_clock::now() >= goOn) {
        const Command c = commands.front();
        commands.pop_front();
        one(c);
        if (c.line.compare(0, 4, "wait") != 0 && c.line.compare(0, 6, "screen") != 0 && c.line.compare(0, 3, "png") != 0 &&
            c.line.compare(0, 7, "windows") != 0 && c.line.compare(0, 7, "widgets") != 0 && c.line.compare(0, 4, "info") != 0)
            break;   // after input the program has its turn before the next command
    }
    if (pending && commands.empty() && std::chrono::steady_clock::now() >= goOn)
        finish();
    inside = false;
    return pending;
}

}  // namespace cowx11
