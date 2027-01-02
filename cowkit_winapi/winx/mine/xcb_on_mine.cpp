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
// xcb_on_mine.cpp: the xcb functions that YOURS calls, carried out by MINE (cowkit_x11, a libX11 without an X server), under the names
// libxcb has (CowKit 0.39.16, requested by Forrest Cowcat, tier 5c: Win32 -> X -> Win32 in one program).  Only what xcb/window.cpp,
// winx/screen.cpp and their like use; MINE carries every request out at once, so a cookie's answer is there before it is asked for.
#include "xcb_names.h"
#ifdef _WIN32
#define _XCB_WINDEFS_H // xcb.h would bring Windows' headers
#define XCB_EXTERN extern
struct iovec {
    void *iov_base;
    int iov_len;
};
#endif
#include <xcb/xcb.h>
#include <xcb/xcbext.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <cowkit_x11.h>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <string>
#include <vector>
#ifndef _WIN32
extern "C" int yoursWantsText(unsigned long); // winx/screen.cpp
#endif
struct xcb_connection_t {
    Display *d = nullptr;
    unsigned count = 1; // a request's number; an event has the number of the last request before it
    std::deque<xcb_generic_event_t *> events;
    std::map<unsigned, std::vector<uint8_t>> answers;
    std::map<uint32_t, XID> ids; // the program chooses its names itself (xcb_generate_id), Xlib gives them
    std::map<uint32_t, GC> gcs;
    std::map<uint32_t, uint32_t> names; // Xlib's -> the program's, for windows
    uint32_t next = 0x00a00001;
    xcb_setup_t setup{};
    xcb_screen_t screen{};
    XID id(uint32_t n) const {
        auto i = ids.find(n);
        return i == ids.end() ? n : i->second;
    }
    uint32_t name(XID x) const {
        auto i = names.find(uint32_t(x));
        return i == names.end() ? uint32_t(x) : i->second;
    }
    unsigned cookie() { return count = count % 0x7fffffff + 1; }
    template <class T> T *answer(unsigned n, const T &head, const void *more = nullptr, size_t size = 0) {
        auto &v = answers[n];
        v.resize(sizeof head + size);
        std::memcpy(v.data(), &head, sizeof head);
        if (size)
            std::memcpy(v.data() + sizeof head, more, size);
        return nullptr;
    }
    void *take(unsigned n) {
        auto i = answers.find(n);
        if (i == answers.end())
            return nullptr;
        auto p = std::malloc(i->second.size() + 4);
        if (p)
            std::memcpy(p, i->second.data(), i->second.size());
        answers.erase(i);
        return p;
    }
    void read();
};
namespace {
std::vector<xcb_connection_t *> connections;
template <class T> T *fresh(int type, const XEvent &e, unsigned count) {
    auto r = static_cast<T *>(std::calloc(1, sizeof(T) + sizeof(xcb_generic_event_t)));
    if (r) {
        r->response_type = uint8_t(type | (e.xany.send_event ? 0x80 : 0));
        r->sequence = uint16_t(count);
    }
    return r;
}
template <class T, class E> void place(T *r, const xcb_connection_t &c, const E &e) {
    r->time = uint32_t(e.time);
    r->root = uint32_t(e.root);
    r->event = c.name(e.window);
    r->child = c.name(e.subwindow);
    r->root_x = int16_t(e.x_root);
    r->root_y = int16_t(e.y_root);
    r->event_x = int16_t(e.x);
    r->event_y = int16_t(e.y);
    r->state = uint16_t(e.state);
}
xcb_generic_event_t *translated(const xcb_connection_t &c, const XEvent &e) {
    const auto n = c.count;
    auto any = [](auto *p) { return reinterpret_cast<xcb_generic_event_t *>(p); };
    switch (e.type) {
    case KeyPress:
    case KeyRelease: {
        auto r = fresh<xcb_key_press_event_t>(e.type, e, n);
        if (r) {
            place(r, c, e.xkey);
            r->detail = uint8_t(e.xkey.keycode);
        }
        return any(r);
    }
    case ButtonPress:
    case ButtonRelease: {
        auto r = fresh<xcb_button_press_event_t>(e.type, e, n);
        if (r) {
            place(r, c, e.xbutton);
            r->detail = uint8_t(e.xbutton.button);
        }
        return any(r);
    }
    case MotionNotify: {
        auto r = fresh<xcb_motion_notify_event_t>(e.type, e, n);
        if (r)
            place(r, c, e.xmotion);
        return any(r);
    }
    case EnterNotify:
    case LeaveNotify: {
        auto r = fresh<xcb_leave_notify_event_t>(e.type, e, n);
        if (r) {
            place(r, c, e.xcrossing);
            r->detail = uint8_t(e.xcrossing.detail);
            r->mode = uint8_t(e.xcrossing.mode);
        }
        return any(r);
    }
    case FocusIn:
    case FocusOut: {
        auto r = fresh<xcb_focus_in_event_t>(e.type, e, n);
        if (r) {
            r->event = c.name(e.xfocus.window);
            r->detail = uint8_t(e.xfocus.detail);
            r->mode = uint8_t(e.xfocus.mode);
        }
        return any(r);
    }
    case Expose: {
        auto r = fresh<xcb_expose_event_t>(e.type, e, n);
        if (r) {
            r->window = c.name(e.xexpose.window);
            r->x = uint16_t(e.xexpose.x);
            r->y = uint16_t(e.xexpose.y);
            r->width = uint16_t(e.xexpose.width);
            r->height = uint16_t(e.xexpose.height);
            r->count = uint16_t(e.xexpose.count);
        }
        return any(r);
    }
    case ConfigureNotify: {
        auto r = fresh<xcb_configure_notify_event_t>(e.type, e, n);
        if (r) {
            r->event = c.name(e.xconfigure.event);
            r->window = c.name(e.xconfigure.window);
            r->x = int16_t(e.xconfigure.x);
            r->y = int16_t(e.xconfigure.y);
            r->width = uint16_t(e.xconfigure.width);
            r->height = uint16_t(e.xconfigure.height);
        }
        return any(r);
    }
    case ClientMessage: {
        auto r = fresh<xcb_client_message_event_t>(e.type, e, n);
        if (r) {
            r->window = c.name(e.xclient.window);
            r->type = uint32_t(e.xclient.message_type);
            r->format = uint8_t(e.xclient.format);
            for (int k = 0; k < 5; ++k)
                r->data.data32[k] = uint32_t(e.xclient.data.l[k]);
        }
        return any(r);
    }
    // CowKit 0.39.18: the clipboard's (on Linux; on Windows YOURS uses Windows' own)
    case PropertyNotify: {
        auto r = fresh<xcb_property_notify_event_t>(e.type, e, n);
        if (r) {
            r->window = c.name(e.xproperty.window);
            r->atom = uint32_t(e.xproperty.atom);
            r->time = uint32_t(e.xproperty.time);
            r->state = uint8_t(e.xproperty.state);
        }
        return any(r);
    }
    case SelectionClear: {
        auto r = fresh<xcb_selection_clear_event_t>(e.type, e, n);
        if (r) {
            r->owner = c.name(e.xselectionclear.window);
            r->selection = uint32_t(e.xselectionclear.selection);
            r->time = uint32_t(e.xselectionclear.time);
        }
        return any(r);
    }
    case SelectionRequest: {
        auto r = fresh<xcb_selection_request_event_t>(e.type, e, n);
        if (r) {
            r->owner = c.name(e.xselectionrequest.owner);
            r->requestor = c.name(e.xselectionrequest.requestor);
            r->selection = uint32_t(e.xselectionrequest.selection);
            r->target = uint32_t(e.xselectionrequest.target);
            r->property = uint32_t(e.xselectionrequest.property);
            r->time = uint32_t(e.xselectionrequest.time);
        }
        return any(r);
    }
    case SelectionNotify: {
        auto r = fresh<xcb_selection_notify_event_t>(e.type, e, n);
        if (r) {
            r->requestor = c.name(e.xselection.requestor);
            r->selection = uint32_t(e.xselection.selection);
            r->target = uint32_t(e.xselection.target);
            r->property = uint32_t(e.xselection.property);
            r->time = uint32_t(e.xselection.time);
        }
        return any(r);
    }
    case MappingNotify:
        return any(fresh<xcb_mapping_notify_event_t>(e.type, e, n));
    }
    return nullptr; // MapNotify, ReparentNotify ...: nothing here asks for them
}
// xcb's list of values, in the order of the mask's bits
struct Values {
    const uint32_t *v;
    uint32_t mask;
    bool has(uint32_t bit, uint32_t &to) const {
        if (!(mask & bit))
            return false;
        int k = 0;
        for (uint32_t b = 1; b != bit; b <<= 1)
            k += (mask & b) != 0;
        to = v[k];
        return true;
    }
};
XSetWindowAttributes attributes(const xcb_connection_t &c, const Values &v, unsigned long &mask) {
    XSetWindowAttributes a{};
    uint32_t x = 0;
    mask = 0;
    if (v.has(XCB_CW_BIT_GRAVITY, x)) {
        a.bit_gravity = int(x);
        mask |= CWBitGravity;
    }
    if (v.has(XCB_CW_OVERRIDE_REDIRECT, x)) {
        a.override_redirect = x != 0;
        mask |= CWOverrideRedirect;
    }
    if (v.has(XCB_CW_EVENT_MASK, x)) {
        a.event_mask = long(x);
        mask |= CWEventMask;
    }
    if (v.has(XCB_CW_CURSOR, x)) {
        a.cursor = x ? c.id(x) : 0;
        mask |= CWCursor;
    }
    return a;
}
xcb_void_cookie_t done(xcb_connection_t *c) { return {c->cookie()}; }
} // namespace
void xcb_connection_t::read() {
    while (XPending(d)) {
        XEvent e;
        XNextEvent(d, &e);
        if (auto r = translated(*this, e))
            events.push_back(r);
    }
}
// What YOURS waits with, in place of the socket: until MINE has something, another thread's CowkitX11Wake, or the time is over
void yoursMineWait(xcb_connection_t *c, int ms) {
    c->read();
    if (c->events.empty())
        CowkitX11WaitForEvents(ms);
}
extern "C" {
xcb_connection_t *xcb_connect(const char *, int *which) {
    auto c = new xcb_connection_t;
    connections.push_back(c);
#ifndef _WIN32
    CowkitX11SetWantsText(yoursWantsText); // 0.39.21
#endif
    CowkitX11SetScale(1.0); // a Win32 program counts in the screen's pixels, or in Windows' of 96 dpi when it knows no scales
    c->d = XOpenDisplay(nullptr);
    if (which)
        *which = 0;
    if (!c->d)
        return c;
    const int s = DefaultScreen(c->d);
    int low = 8, high = 255;
    XDisplayKeycodes(c->d, &low, &high);
    c->setup.min_keycode = uint8_t(low);
    c->setup.max_keycode = uint8_t(high);
    c->setup.roots_len = 1;
    c->setup.image_byte_order = XCB_IMAGE_ORDER_LSB_FIRST;
    c->setup.bitmap_format_bit_order = XCB_IMAGE_ORDER_LSB_FIRST;
    c->setup.bitmap_format_scanline_unit = 8;
    c->setup.bitmap_format_scanline_pad = 8;
    c->screen.root = uint32_t(RootWindow(c->d, s));
    c->screen.width_in_pixels = uint16_t(DisplayWidth(c->d, s));
    c->screen.height_in_pixels = uint16_t(DisplayHeight(c->d, s));
    c->screen.root_depth = uint8_t(DefaultDepth(c->d, s));
    c->screen.root_visual = uint32_t(XVisualIDFromVisual(DefaultVisual(c->d, s)));
    return c;
}
int xcb_connection_has_error(xcb_connection_t *c) { return c && c->d ? 0 : XCB_CONN_ERROR; }
void xcb_disconnect(xcb_connection_t *c) {
    if (!c)
        return;
    for (auto e : c->events)
        std::free(e);
#ifdef _WIN32
    if (c->d)
        XCloseDisplay(c->d);
#endif // with Qt: YOURS says goodbye when the program ends, and by then Qt's own things are gone; its windows go with the program
    connections.erase(std::remove(connections.begin(), connections.end(), c), connections.end());
    delete c;
}
int xcb_flush(xcb_connection_t *c) { return c && c->d ? 1 : 0; }
int xcb_get_file_descriptor(xcb_connection_t *) { return -1; } // there is no wire
uint32_t xcb_generate_id(xcb_connection_t *c) { return c->next++; }
const xcb_setup_t *xcb_get_setup(xcb_connection_t *c) { return &c->setup; }
xcb_screen_iterator_t xcb_setup_roots_iterator(const xcb_setup_t *s) {
    for (auto c : connections)
        if (&c->setup == s)
            return {&c->screen, 1, 0};
    return {nullptr, 0, 0};
}
void xcb_screen_next(xcb_screen_iterator_t *) {}
xcb_generic_event_t *xcb_poll_for_event(xcb_connection_t *c) {
    if (c->events.empty())
        c->read();
    if (c->events.empty())
        return nullptr;
    auto e = c->events.front();
    c->events.pop_front();
    return e;
}
int xcb_poll_for_reply(xcb_connection_t *c, unsigned int n, void **reply, xcb_generic_error_t **error) {
    *reply = c->take(n);
    if (error)
        *error = nullptr;
    return 1;
}
void xcb_discard_reply(xcb_connection_t *c, unsigned int n) { c->answers.erase(n); }
// ---- windows
xcb_void_cookie_t xcb_create_window(xcb_connection_t *c, uint8_t, xcb_window_t w, xcb_window_t parent, int16_t x, int16_t y, uint16_t wide,
                                    uint16_t tall, uint16_t border, uint16_t, xcb_visualid_t, uint32_t mask, const void *list) {
    unsigned long m = 0;
    auto a = attributes(*c, {static_cast<const uint32_t *>(list), mask}, m);
    const auto real = XCreateWindow(c->d, c->id(parent), x, y, wide, tall, border, CopyFromParent, InputOutput, CopyFromParent, m, &a);
    c->ids[w] = real;
    c->names[uint32_t(real)] = w;
    return done(c);
}
xcb_void_cookie_t xcb_change_window_attributes(xcb_connection_t *c, xcb_window_t w, uint32_t mask, const void *list) {
    unsigned long m = 0;
    auto a = attributes(*c, {static_cast<const uint32_t *>(list), mask}, m);
    XChangeWindowAttributes(c->d, c->id(w), m, &a);
    return done(c);
}
xcb_void_cookie_t xcb_destroy_window(xcb_connection_t *c, xcb_window_t w) {
    const auto real = c->id(w);
    XDestroyWindow(c->d, real);
    c->read(); // what it still said
    c->names.erase(uint32_t(real));
    c->ids.erase(w);
    return done(c);
}
xcb_void_cookie_t xcb_map_window(xcb_connection_t *c, xcb_window_t w) {
    XMapWindow(c->d, c->id(w));
    return done(c);
}
xcb_void_cookie_t xcb_unmap_window(xcb_connection_t *c, xcb_window_t w) {
    XUnmapWindow(c->d, c->id(w));
    return done(c);
}
xcb_void_cookie_t xcb_configure_window(xcb_connection_t *c, xcb_window_t w, uint16_t mask, const void *list) {
    c->read(); // events from before this request keep an older number
    const auto r = done(c);
    const Values v{static_cast<const uint32_t *>(list), mask};
    XWindowChanges a{};
    uint32_t x = 0;
    if (v.has(XCB_CONFIG_WINDOW_X, x))
        a.x = int(x);
    if (v.has(XCB_CONFIG_WINDOW_Y, x))
        a.y = int(x);
    if (v.has(XCB_CONFIG_WINDOW_WIDTH, x))
        a.width = int(x);
    if (v.has(XCB_CONFIG_WINDOW_HEIGHT, x))
        a.height = int(x);
    if (v.has(XCB_CONFIG_WINDOW_STACK_MODE, x))
        a.stack_mode = int(x);
    XConfigureWindow(c->d, c->id(w), mask, &a);
    return r;
}
xcb_translate_coordinates_cookie_t xcb_translate_coordinates(xcb_connection_t *c, xcb_window_t from, xcb_window_t to, int16_t x, int16_t y) {
    int tx = 0, ty = 0;
    Window child = 0;
    xcb_translate_coordinates_reply_t r{};
    const auto n = c->cookie();
    if (XTranslateCoordinates(c->d, c->id(from), c->id(to), x, y, &tx, &ty, &child)) {
        r.dst_x = int16_t(tx);
        r.dst_y = int16_t(ty);
        r.child = c->name(child);
        c->answer(n, r);
    }
    return {n};
}
xcb_translate_coordinates_reply_t *xcb_translate_coordinates_reply(xcb_connection_t *c, xcb_translate_coordinates_cookie_t k, xcb_generic_error_t **) {
    return static_cast<xcb_translate_coordinates_reply_t *>(c->take(k.sequence));
}
// ---- atoms, properties, messages
xcb_intern_atom_cookie_t xcb_intern_atom(xcb_connection_t *c, uint8_t only, uint16_t size, const char *s) {
    xcb_intern_atom_reply_t r{};
    r.atom = uint32_t(XInternAtom(c->d, std::string(s, size).c_str(), only));
    const auto n = c->cookie();
    c->answer(n, r);
    return {n};
}
xcb_intern_atom_reply_t *xcb_intern_atom_reply(xcb_connection_t *c, xcb_intern_atom_cookie_t k, xcb_generic_error_t **) {
    return static_cast<xcb_intern_atom_reply_t *>(c->take(k.sequence));
}
xcb_void_cookie_t xcb_change_property(xcb_connection_t *c, uint8_t mode, xcb_window_t w, xcb_atom_t property, xcb_atom_t type, uint8_t format,
                                      uint32_t size, const void *data) {
    std::vector<long> wide; // Xlib takes values of 32 bits as long
    if (format == 32) {
        auto p = static_cast<const uint32_t *>(data);
        for (uint32_t k = 0; k < size; ++k)
            wide.push_back(long(type == XCB_ATOM_WINDOW ? c->id(p[k]) : p[k]));
        data = wide.data();
    }
    XChangeProperty(c->d, c->id(w), property, type, format, mode, static_cast<const unsigned char *>(data), int(size));
    return done(c);
}
xcb_get_property_cookie_t xcb_get_property(xcb_connection_t *c, uint8_t gone, xcb_window_t w, xcb_atom_t property, xcb_atom_t type, uint32_t from,
                                           uint32_t size) {
    Atom is = 0;
    int format = 0;
    unsigned long n = 0, left = 0;
    unsigned char *data = nullptr;
    const auto k = c->cookie();
    if (property == XInternAtom(c->d, "_NET_WM_STATE", False)) { // a window manager would keep it there
        xcb_get_property_reply_t r{};
        uint32_t v[2]{};
        switch (CowkitX11WindowState(c->id(w), "")) {
        case 1:
            v[r.value_len++] = uint32_t(XInternAtom(c->d, "_NET_WM_STATE_HIDDEN", False));
            break;
        case 2:
            v[r.value_len++] = uint32_t(XInternAtom(c->d, "_NET_WM_STATE_MAXIMIZED_HORZ", False));
            v[r.value_len++] = uint32_t(XInternAtom(c->d, "_NET_WM_STATE_MAXIMIZED_VERT", False));
        }
        r.format = 32;
        r.type = type;
        c->answer(k, r, v, r.value_len * 4);
        return {k};
    }
    if (XGetWindowProperty(c->d, c->id(w), property, long(from), long(size), gone, type, &is, &format, &n, &left, &data) == Success) {
        xcb_get_property_reply_t r{};
        r.format = uint8_t(format);
        r.type = uint32_t(is);
        r.value_len = uint32_t(n);
        r.bytes_after = uint32_t(left);
        std::vector<uint8_t> v;
        if (format == 32) {
            for (unsigned long j = 0; j < n; ++j) {
                const auto x = uint32_t(reinterpret_cast<const long *>(data)[j]);
                const auto b = reinterpret_cast<const uint8_t *>(&x);
                v.insert(v.end(), b, b + 4);
            }
        } else if (data)
            v.assign(data, data + n * size_t(format / 8));
        c->answer(k, r, v.data(), v.size());
        if (data)
            XFree(data);
    }
    return {k};
}
xcb_get_property_reply_t *xcb_get_property_reply(xcb_connection_t *c, xcb_get_property_cookie_t k, xcb_generic_error_t **) {
    return static_cast<xcb_get_property_reply_t *>(c->take(k.sequence));
}
void *xcb_get_property_value(const xcb_get_property_reply_t *r) { return const_cast<xcb_get_property_reply_t *>(r + 1); }
int xcb_get_property_value_length(const xcb_get_property_reply_t *r) { return int(r->value_len) * (r->format / 8); }
// To the root window they are wishes for the window manager, which is Windows here
xcb_void_cookie_t xcb_send_event(xcb_connection_t *c, uint8_t, xcb_window_t to, uint32_t, const char *event) {
    auto e = reinterpret_cast<const xcb_client_message_event_t *>(event);
    if (to == c->screen.root && (e->response_type & 0x7f) == XCB_CLIENT_MESSAGE) {
        const auto w = c->id(e->window);
        if (e->type == XInternAtom(c->d, "_NET_ACTIVE_WINDOW", False))
            CowkitX11WindowState(w, "raise");
        else if (e->type == XInternAtom(c->d, "WM_CHANGE_STATE", False))
            CowkitX11WindowState(w, "minimize");
        else if (e->type == XInternAtom(c->d, "_NET_WM_STATE", False) &&
                 e->data.data32[1] == XInternAtom(c->d, "_NET_WM_STATE_MAXIMIZED_HORZ", False))
            CowkitX11WindowState(w, e->data.data32[0] ? "maximize" : "restore");
    } else if ((e->response_type & 0x7f) == XCB_SELECTION_NOTIFY) {
        auto s = reinterpret_cast<const xcb_selection_notify_event_t *>(event);
        XEvent x{};
        x.xselection.type = SelectionNotify;
        x.xselection.display = c->d;
        x.xselection.requestor = c->id(s->requestor);
        x.xselection.selection = s->selection;
        x.xselection.target = s->target;
        x.xselection.property = s->property;
        x.xselection.time = s->time;
        XSendEvent(c->d, c->id(to), False, 0, &x);
    }
    return done(c);
}
xcb_void_cookie_t xcb_delete_property(xcb_connection_t *c, xcb_window_t w, xcb_atom_t property) {
    XDeleteProperty(c->d, c->id(w), property);
    return done(c);
}
xcb_void_cookie_t xcb_set_selection_owner(xcb_connection_t *c, xcb_window_t w, xcb_atom_t selection, xcb_timestamp_t time) {
    XSetSelectionOwner(c->d, selection, w ? c->id(w) : 0, time);
    return done(c);
}
xcb_get_selection_owner_cookie_t xcb_get_selection_owner(xcb_connection_t *c, xcb_atom_t selection) {
    xcb_get_selection_owner_reply_t r{};
    r.owner = c->name(XGetSelectionOwner(c->d, selection));
    const auto n = c->cookie();
    c->answer(n, r);
    return {n};
}
xcb_get_selection_owner_reply_t *xcb_get_selection_owner_reply(xcb_connection_t *c, xcb_get_selection_owner_cookie_t k, xcb_generic_error_t **) {
    return static_cast<xcb_get_selection_owner_reply_t *>(c->take(k.sequence));
}
xcb_void_cookie_t xcb_convert_selection(xcb_connection_t *c, xcb_window_t w, xcb_atom_t selection, xcb_atom_t target, xcb_atom_t property,
                                        xcb_timestamp_t time) {
    XConvertSelection(c->d, selection, target, property, c->id(w), time);
    return done(c);
}
uint32_t xcb_get_maximum_request_length(xcb_connection_t *) { return 0x3fffffff; } // there are no requests
// ---- input
xcb_get_input_focus_cookie_t xcb_get_input_focus(xcb_connection_t *c) { return {c->cookie()}; } // only asked to know that the rest is done
xcb_void_cookie_t xcb_set_input_focus(xcb_connection_t *c, uint8_t back, xcb_window_t w, xcb_timestamp_t time) {
    XSetInputFocus(c->d, c->id(w), back, time);
    return done(c);
}
xcb_grab_pointer_cookie_t xcb_grab_pointer(xcb_connection_t *c, uint8_t own, xcb_window_t w, uint16_t mask, uint8_t p, uint8_t k, xcb_window_t in,
                                           xcb_cursor_t shape, xcb_timestamp_t time) {
    xcb_grab_pointer_reply_t r{};
    r.status = uint8_t(XGrabPointer(c->d, c->id(w), own, mask, p, k, in ? c->id(in) : 0, shape ? c->id(shape) : 0, time));
    const auto n = c->cookie();
    c->answer(n, r);
    return {n};
}
xcb_grab_pointer_reply_t *xcb_grab_pointer_reply(xcb_connection_t *c, xcb_grab_pointer_cookie_t k, xcb_generic_error_t **) {
    return static_cast<xcb_grab_pointer_reply_t *>(c->take(k.sequence));
}
xcb_void_cookie_t xcb_ungrab_pointer(xcb_connection_t *c, xcb_timestamp_t time) {
    XUngrabPointer(c->d, time);
    return done(c);
}
xcb_get_keyboard_mapping_cookie_t xcb_get_keyboard_mapping(xcb_connection_t *c, xcb_keycode_t first, uint8_t count) {
    int per = 0;
    const auto n = c->cookie();
    if (auto all = XGetKeyboardMapping(c->d, first, count, &per)) {
        xcb_get_keyboard_mapping_reply_t r{};
        r.keysyms_per_keycode = uint8_t(per);
        r.length = uint32_t(per) * count;
        std::vector<uint32_t> v;
        for (int k = 0; k < per * int(count); ++k)
            v.push_back(uint32_t(all[k]));
        c->answer(n, r, v.data(), v.size() * 4);
        XFree(all);
    }
    return {n};
}
xcb_get_keyboard_mapping_reply_t *xcb_get_keyboard_mapping_reply(xcb_connection_t *c, xcb_get_keyboard_mapping_cookie_t k, xcb_generic_error_t **) {
    return static_cast<xcb_get_keyboard_mapping_reply_t *>(c->take(k.sequence));
}
xcb_keysym_t *xcb_get_keyboard_mapping_keysyms(const xcb_get_keyboard_mapping_reply_t *r) {
    return reinterpret_cast<xcb_keysym_t *>(const_cast<xcb_get_keyboard_mapping_reply_t *>(r + 1));
}
int xcb_get_keyboard_mapping_keysyms_length(const xcb_get_keyboard_mapping_reply_t *r) { return int(r->length); }
xcb_void_cookie_t xcb_bell(xcb_connection_t *c, int8_t percent) {
    XBell(c->d, percent);
    return done(c);
}
// ---- pictures and cursors
xcb_void_cookie_t xcb_create_pixmap(xcb_connection_t *c, uint8_t depth, xcb_pixmap_t p, xcb_drawable_t d, uint16_t w, uint16_t h) {
    c->ids[p] = XCreatePixmap(c->d, c->id(d), w, h, depth);
    return done(c);
}
xcb_void_cookie_t xcb_free_pixmap(xcb_connection_t *c, xcb_pixmap_t p) {
    XFreePixmap(c->d, c->id(p));
    c->ids.erase(p);
    return done(c);
}
xcb_void_cookie_t xcb_create_gc(xcb_connection_t *c, xcb_gcontext_t g, xcb_drawable_t d, uint32_t, const void *) {
    c->gcs[g] = XCreateGC(c->d, c->id(d), 0, nullptr);
    return done(c);
}
xcb_void_cookie_t xcb_free_gc(xcb_connection_t *c, xcb_gcontext_t g) {
    if (auto i = c->gcs.find(g); i != c->gcs.end()) {
        XFreeGC(c->d, i->second);
        c->gcs.erase(i);
    }
    return done(c);
}
xcb_void_cookie_t xcb_put_image(xcb_connection_t *c, uint8_t format, xcb_drawable_t d, xcb_gcontext_t g, uint16_t w, uint16_t h, int16_t x, int16_t y,
                                uint8_t left, uint8_t depth, uint32_t, const uint8_t *data) {
    const auto gc = c->gcs.find(g);
    if (gc == c->gcs.end())
        return done(c);
    const int s = DefaultScreen(c->d);
    const bool bits = depth == 1;
    auto i = XCreateImage(c->d, DefaultVisual(c->d, s), depth, bits ? XYBitmap : format, left,
                          reinterpret_cast<char *>(const_cast<uint8_t *>(data)), w, h, bits ? 8 : 32, bits ? (w + 7) / 8 : w * 4);
    if (!i)
        return done(c);
    i->byte_order = LSBFirst;
    i->bitmap_bit_order = LSBFirst;
    i->bitmap_unit = bits ? 8 : 32;
    XInitImage(i);
    if (bits) { // the bits themselves, 1 for 1
        XSetForeground(c->d, gc->second, 1);
        XSetBackground(c->d, gc->second, 0);
    }
    XPutImage(c->d, c->id(d), gc->second, i, 0, 0, x, y, w, h);
    i->data = nullptr; // the caller's
    XDestroyImage(i);
    return done(c);
}
xcb_void_cookie_t xcb_create_cursor(xcb_connection_t *c, xcb_cursor_t k, xcb_pixmap_t picture, xcb_pixmap_t mask, uint16_t fr, uint16_t fg,
                                    uint16_t fb, uint16_t br, uint16_t bg, uint16_t bb, uint16_t x, uint16_t y) {
    XColor f{}, b{};
    f.red = fr;
    f.green = fg;
    f.blue = fb;
    b.red = br;
    b.green = bg;
    b.blue = bb;
    c->ids[k] = XCreatePixmapCursor(c->d, c->id(picture), c->id(mask), &f, &b, x, y);
    return done(c);
}
xcb_void_cookie_t xcb_open_font(xcb_connection_t *c, xcb_font_t, uint16_t, const char *) { return done(c); } // only "cursor", below
xcb_void_cookie_t xcb_close_font(xcb_connection_t *c, xcb_font_t) { return done(c); }
xcb_void_cookie_t xcb_create_glyph_cursor(xcb_connection_t *c, xcb_cursor_t k, xcb_font_t, xcb_font_t, uint16_t glyph, uint16_t, uint16_t, uint16_t,
                                          uint16_t, uint16_t, uint16_t, uint16_t) {
    c->ids[k] = XCreateFontCursor(c->d, glyph);
    return done(c);
}
xcb_void_cookie_t xcb_free_cursor(xcb_connection_t *c, xcb_cursor_t k) {
    XFreeCursor(c->d, c->id(k));
    c->ids.erase(k);
    return done(c);
}
} // extern "C"
