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
// widgets_xm.cpp -- CowKit 0.39.27, requested by Forrest Cowcat (2027-01-01: "缺的只有"导出控件树"和"存 PNG"这两样。  这你是不也能补一下了？"):
// a Motif program's widgets as JSON, for CowkitX11SaveWidgets (include/cowkit_x11.h) and the "widgets" command of COWKIT_X11_REMOTE.
//
// Not part of the cowkit_x11 library: it needs the program's own Xt and Motif headers.  A program adds this one file to its
// sources (CMake: ${COWKIT_X11_XM_WIDGETS_SOURCE}); the file registers itself before main().  Nothing of the program changes.
// Xt's and Motif's own calls and resources only, so it is the same with any libXt and libXm.
//
// What is written: every top-level window of the program that is shown, bottom first (the last one is on top), and under it
// its widgets and gadgets:
//   name, class        XtName, the widget class's name (XmPushButton, XmPushButtonGadget, XmText ...)
//   x, y, w, h         on the screen: the coordinates CowkitX11TestMotion and the "click" command take
//   window             its X window, as in CowkitX11SaveWindows (gadgets have none)
//   shown, sensitive   it can be seen; it takes input
//   label              XmLabel and its kin (buttons, toggles, cascades)      set          toggles
//   value              XmText, XmTextField; the number of a scroll bar or scale (with min, max)
//   items, selected    XmList (selected: positions, the first is 1)
//   menu               a cascade button's menu: its items' names, labels, classes, before it is opened
//   title              shells
// Text is Latin-1 turned into UTF-8.
#include <X11/IntrinsicP.h>   // (the class name is in the class record: CoreP.h)
#include <X11/CoreP.h>
#include <X11/Shell.h>
#include <X11/StringDefs.h>
#include <Xm/XmAll.h>

#include <cowkit_x11.h>

#include <cstdio>
#include <cstring>
#include <string>

namespace {

std::string quoted(const char* bytes)
{
    std::string out = "\"";
    for (const unsigned char* p = reinterpret_cast<const unsigned char*>(bytes ? bytes : ""); *p; ++p) {
        const unsigned char c = *p;
        if (c == '"' || c == '\\') {
            out += '\\';
            out += static_cast<char>(c);
        } else if (c == '\n') {
            out += "\\n";
        } else if (c == '\t') {
            out += "\\t";
        } else if (c < 0x20 || c == 0x7f) {
            char b[8];
            snprintf(b, sizeof b, "\\u%04x", static_cast<unsigned>(c));
            out += b;
        } else if (c < 0x80) {
            out += static_cast<char>(c);
        } else {
            out += static_cast<char>(0xc0 | (c >> 6));
            out += static_cast<char>(0x80 | (c & 0x3f));
        }
    }
    return out + "\"";
}

std::string textOf(XmString s)
{
    if (!s)
        return "\"\"";
    char* t = static_cast<char*>(XmStringUnparse(s, nullptr, XmCHARSET_TEXT, XmCHARSET_TEXT, nullptr, 0, XmOUTPUT_ALL));
    const std::string out = quoted(t);
    if (t)
        XtFree(t);
    return out;
}

std::string labelOf(Widget w)
{
    XmString s = nullptr;
    XtVaGetValues(w, XmNlabelString, &s, nullptr);
    const std::string out = textOf(s);
    if (s)
        XmStringFree(s);
    return out;
}

bool hasLabel(Widget w)
{
    return XmIsLabel(w) || XmIsLabelGadget(w);
}

bool shown(Widget w)
{
    if (!XtIsManaged(w) && !XtIsShell(w))
        return false;
    Widget window = XtIsWidget(w) ? w : XtParent(w);   // a gadget is drawn in its parent's window
    if (!window || !XtIsRealized(window))
        return false;
    XWindowAttributes a;
    return XGetWindowAttributes(XtDisplay(window), XtWindow(window), &a) && a.map_state == IsViewable;
}

// a cascade button's menu before it is opened: what is in it, not where
void menuJson(std::string& out, Widget menu, int depth)
{
    WidgetList kids = nullptr;
    Cardinal n = 0;
    XtVaGetValues(menu, XmNchildren, &kids, XmNnumChildren, &n, nullptr);
    const std::string pad(static_cast<size_t>(depth) * 2, ' ');
    bool first = true;
    for (Cardinal i = 0; i < n; ++i) {
        Widget k = kids[i];
        if (!XtIsManaged(k))
            continue;
        if (!first)
            out += ",\n";
        first = false;
        out += pad + "{\"name\": " + quoted(XtName(k)) + ", \"class\": " + quoted(XtClass(k)->core_class.class_name);
        if (hasLabel(k))
            out += ", \"label\": " + labelOf(k);
        if (!XtIsSensitive(k))
            out += ", \"sensitive\": false";
        if (XmIsToggleButton(k))
            out += std::string(", \"set\": ") + (XmToggleButtonGetState(k) ? "true" : "false");
        else if (XmIsToggleButtonGadget(k))
            out += std::string(", \"set\": ") + (XmToggleButtonGadgetGetState(k) ? "true" : "false");
        if (XmIsCascadeButton(k) || XmIsCascadeButtonGadget(k)) {
            Widget sub = nullptr;
            XtVaGetValues(k, XmNsubMenuId, &sub, nullptr);
            if (sub && depth < 12) {
                out += ", \"menu\": [\n";
                menuJson(out, sub, depth + 1);
                out += "\n" + pad + "]";
            }
        }
        out += "}";
    }
}

void widgetJson(std::string& out, Widget w, int depth)
{
    const std::string pad(static_cast<size_t>(depth) * 2, ' ');
    Dimension width = 0, height = 0;
    XtVaGetValues(w, XtNwidth, &width, XtNheight, &height, nullptr);
    // where it is on the screen: asked of X, not of Xt (a shell's own x and y are the ones the program asked for, and a window
    // manager may have put the window elsewhere)
    int rx = 0, ry = 0;
    {
        Position gx = 0, gy = 0;
        Widget window = w;
        if (!XtIsWidget(w)) {   // a gadget: in its parent's window
            XtVaGetValues(w, XtNx, &gx, XtNy, &gy, nullptr);
            window = XtParent(w);
        }
        Window child = None;
        if (!window || !XtIsRealized(window) ||
            !XTranslateCoordinates(XtDisplay(window), XtWindow(window), DefaultRootWindow(XtDisplay(window)), gx, gy, &rx, &ry, &child)) {
            Position px = 0, py = 0;
            XtTranslateCoords(window ? window : w, gx, gy, &px, &py);
            rx = px;
            ry = py;
        }
    }
    const bool isShown = shown(w);
    char b[200];
    out += pad + "{\"name\": " + quoted(XtName(w)) + ", \"class\": " + quoted(XtClass(w)->core_class.class_name);
    snprintf(b, sizeof b, ", \"x\": %d, \"y\": %d, \"w\": %d, \"h\": %d, \"shown\": %s, \"sensitive\": %s", rx, ry,
             static_cast<int>(width), static_cast<int>(height), isShown ? "true" : "false",
             XtIsSensitive(w) ? "true" : "false");
    out += b;
    if (XtIsWidget(w) && XtIsRealized(w)) {
        snprintf(b, sizeof b, ", \"window\": \"0x%lx\"", static_cast<unsigned long>(XtWindow(w)));
        out += b;
    }
    if (XtIsWMShell(w)) {
        String title = nullptr;
        XtVaGetValues(w, XtNtitle, &title, nullptr);
        out += ", \"title\": " + quoted(title);
    }
    if (hasLabel(w))
        out += ", \"label\": " + labelOf(w);
    if (XmIsToggleButton(w))
        out += std::string(", \"set\": ") + (XmToggleButtonGetState(w) ? "true" : "false");
    else if (XmIsToggleButtonGadget(w))
        out += std::string(", \"set\": ") + (XmToggleButtonGadgetGetState(w) ? "true" : "false");
    if (XmIsText(w) || XmIsTextField(w)) {
        char* value = XmIsText(w) ? XmTextGetString(w) : XmTextFieldGetString(w);
        // (a text window can hold a whole file: the first 4000 bytes)
        std::string v = value ? value : "";
        const bool cut = v.size() > 4000;
        if (cut)
            v.erase(4000);
        out += ", \"value\": " + quoted(v.c_str());
        if (cut)
            out += ", \"value_cut\": true";
        Boolean editable = True;
        XtVaGetValues(w, XmNeditable, &editable, nullptr);
        if (!editable)
            out += ", \"editable\": false";
        if (value)
            XtFree(value);
    }
    if (XmIsScrollBar(w) || XmIsScale(w)) {
        int value = 0, minimum = 0, maximum = 0;
        XtVaGetValues(w, XmNvalue, &value, XmNminimum, &minimum, XmNmaximum, &maximum, nullptr);
        snprintf(b, sizeof b, ", \"value\": %d, \"min\": %d, \"max\": %d", value, minimum, maximum);
        out += b;
    }
    if (XmIsList(w)) {
        XmStringTable items = nullptr;
        int count = 0, top = 1, visible = 0;
        XtVaGetValues(w, XmNitems, &items, XmNitemCount, &count, XmNtopItemPosition, &top, XmNvisibleItemCount, &visible, nullptr);
        snprintf(b, sizeof b, ", \"item_count\": %d, \"top_item\": %d, \"visible_items\": %d, \"items\": [", count, top, visible);
        out += b;
        const int most = count < 500 ? count : 500;   // (a list of 90,000 reads: the first 500)
        for (int i = 0; i < most; ++i)
            out += (i ? ", " : "") + textOf(items[i]);
        out += "]";
        if (most < count)
            out += ", \"items_cut\": true";
        int* positions = nullptr;
        int selected = 0;
        out += ", \"selected\": [";
        if (XmListGetSelectedPos(w, &positions, &selected)) {
            for (int i = 0; i < selected; ++i) {
                snprintf(b, sizeof b, "%s%d", i ? ", " : "", positions[i]);
                out += b;
            }
            XtFree(reinterpret_cast<char*>(positions));
        }
        out += "]";
    }
    if (XmIsCascadeButton(w) || XmIsCascadeButtonGadget(w)) {
        Widget sub = nullptr;
        XtVaGetValues(w, XmNsubMenuId, &sub, nullptr);
        if (sub) {
            out += ", \"menu\": [\n";
            menuJson(out, sub, depth + 1);
            out += "\n" + pad + "]";
        }
    }
    if (XtIsComposite(w) && depth < 64) {
        WidgetList kids = nullptr;
        Cardinal n = 0;
        XtVaGetValues(w, XmNchildren, &kids, XmNnumChildren, &n, nullptr);
        bool first = true;
        for (Cardinal i = 0; i < n; ++i) {
            if (!XtIsManaged(kids[i]))
                continue;   // not laid out: it has no place
            out += first ? ", \"children\": [\n" : ",\n";
            first = false;
            widgetJson(out, kids[i], depth + 1);
        }
        if (!first)
            out += "\n" + pad + "]";
    }
    out += "}";
}

int writeWidgets(void* display, const char* path)
{
    Display* dpy = static_cast<Display*>(display);
    if (!dpy || !path)
        return 0;
    Window root = None, parent = None;
    Window* tops = nullptr;
    unsigned int n = 0;
    if (!XQueryTree(dpy, DefaultRootWindow(dpy), &root, &parent, &tops, &n))
        return 0;
    std::string out = "{\n\"stacking\": \"the last top-level window is on top\",\n\"windows\": [\n";
    bool first = true;
    for (unsigned int i = 0; i < n; ++i) {
        Widget w = XtWindowToWidget(dpy, tops[i]);
        if (!w || !shown(w))
            continue;   // not Xt's, or not on the screen now (a closed dialog, a menu that is not open)
        if (!first)
            out += ",\n";
        first = false;
        widgetJson(out, w, 1);
    }
    out += "\n]\n}\n";
    if (tops)
        XFree(tops);
#ifdef _MSC_VER
    FILE* f = nullptr;
    if (fopen_s(&f, path, "wb") != 0)
        f = nullptr;
#else
    FILE* f = fopen(path, "wb");
#endif
    if (!f)
        return 0;
    const bool ok = fwrite(out.data(), 1, out.size(), f) == out.size();
    return fclose(f) == 0 && ok ? 1 : 0;
}

struct Register {
    Register() { CowkitX11SetWidgetsWriter(writeWidgets); }
} registerIt;

}  // namespace
