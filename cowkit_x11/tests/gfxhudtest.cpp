/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11/graphics (0.37.35.08): the graphics options of Forrest Cowcat's Qt port of Consed
 * (performance display, HDR switch, shadows, anti-aliasing, vertical sync) for windows shown by
 * cowkit_x11 or by cowkit_motif's XPresenter. His design; no Consed code is used. No Qt, no X.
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
// gfxhudtest.cpp -- CowKit 0.37.35.08, requested by Forrest Cowcat: graphics/gfxhud.h without a window: the picture
// is untouched with every option off, comes back whole when they are switched off again, and the clicks
// do what Consed's do.  Last line: "GFXHUDTEST RESULT: PASS" or FAIL.
#include "../graphics/gfxhud.h"
#include "../graphics/gfxscene.h"   // 0.39.22: FXAA

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>

using namespace cowkit::graphics;

static int bad = 0;
static void check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    bad += !ok;
}

static const int W = 400, H = 300, v_w = 320, v_h = 240;   // the picture, the view in it
static std::vector<uint32_t> picture()
{
    std::vector<uint32_t> p(size_t(W) * H);
    uint32_t r = 12345;
    for (uint32_t& v : p) {
        r = r * 1664525u + 1013904223u;
        v = (r >> 8) & 0xffffffu;
    }
    return p;
}
static bool same(const uint32_t* a, const std::vector<uint32_t>& b, const Rect* but = nullptr)
{
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            if (but && x >= but->x && y >= but->y && x < but->x + but->w && y < but->y + but->h)
                continue;
            if ((a[y * W + x] ^ b[size_t(y * W + x)]) & 0xffffffu)
                return false;
        }
    return true;
}
// a point of the performance display's triangle (the HDR switch is off)
static bool triangle(View& v, int& tx, int& ty)
{
    for (int y = 0; y < v_h; ++y)
        for (int x = v_w - 1; x >= 0; --x)
            if (v.motion(x, y), v.hovering()) {
                tx = x;
                ty = y;
                return true;
            }
    return false;
}

// a look at it: gfxhudtest <folder> writes pictures there
static void show(View&, Composer& c, const std::vector<uint32_t>&, const std::vector<Placed>& views, const char* dir, const char* name)
{
    if (!dir)
        return;
    const std::vector<uint32_t> gray(size_t(W) * H, 0x305070u);
    const uint32_t* o = c.compose(gray.data(), W, H, W, nullptr, -1, views, false);
    if (std::FILE* f = std::fopen((std::string(dir) + "/" + name + ".ppm").c_str(), "wb")) {
        std::fprintf(f, "P6 %d %d 255\n", W, H);
        for (int i = 0; i < W * H; ++i) {
            const unsigned char q[3] = { (unsigned char)(o[i] >> 16), (unsigned char)(o[i] >> 8), (unsigned char)o[i] };
            std::fwrite(q, 1, 3, f);
        }
        std::fclose(f);
    }
}

int main(int argc, char** argv)
{
    std::vector<uint32_t> p = picture();
    const Rect at{ 40, 30, v_w, v_h };
    View v;
    std::vector<Placed> views{ { &v, at } };
    Composer c;
    int frames = 0, menus = 0, floats = 0;
    v.onFrame = [&] { ++frames; };
    v.onMenu = [&](int, int) { ++menus; };
    v.onFloat = [&](bool on) { floats += on ? 1 : -1; };
    v.setSize(at.w, at.h);
    v.setApi("Test");
    v.setHdrState(false, "No HDR in a test.");

    // everything off: Consed's defaults are the program's business
    check(!options().hud && !options().hdrSwitch, "all options off at the start");
    check(!v.visible() && !v.running(), "nothing to lay over the picture");
    check(same(c.compose(p.data(), W, H, W, nullptr, -1, views, false), p) && c.all(), "all off: the picture as it is");
    check(same(c.compose(p.data(), W, H, W, nullptr, 0, views, false), p) && !c.all() && c.changed().empty(),
          "nothing changed: nothing to show");
    check(!v.press(1, at.w - 8, 8) && !v.press(3, at.w - 40, 20), "all off: the mouse is the picture's");

    // names, the keeper
    std::string kept;
    setKeeper([&](const std::string& n, const std::string& x) { kept = n + "=" + x; });
    check(!setOption("nonsense", "on") && !setOption("aa", "fxaa"), "unknown names and values are refused");
    setOption("shadows", "off");
    check(kept.empty() && !options().shadows, "setOption does not keep");
    changeOption("shadows", "on");
    check(kept == "shadows=on" && options().shadows, "changeOption keeps");

    // 0.39.22: FXAA
    {
        setOption("fxaa", "on");
        check(gpuDrawing.on && fxaaOn(), "FXAA chosen while the program runs: the shapes are followed from now on");
        const int w = 60, h = 40;
        Scene s(v_w, v_h);
        std::vector<uint32_t> q(size_t(W) * H, 0xffffffu);
        const Scene::Clips all{ { 0, 0, v_w, v_h } };
        ScenePen pen;
        const Rect white{ 0, 0, v_w, v_h };
        pen.rgb = 0xffffff;
        s.rects(&white, 1, pen, all);
        pen.rgb = 0;
        int line[4] = { 5, 5, 5 + w, 5 + h };
        s.lines(line, 2, pen, all);
        auto dot = [&](int x, int y) { q[size_t(at.y + y) * W + size_t(at.x + x)] = 0; };
        for (int x = 0; x <= w; ++x)                  // a staircase, as X draws the line
            dot(5 + x, 5 + (x * h + w / 2) / w);
        for (int y = 0; y < 30; ++y)                  // an upright line
            dot(80, 5 + y);
        std::vector<uint8_t> ink(9 * 9, 0);           // a letter's slanted stroke
        for (int k = 0; k < 9; ++k) {
            ink[size_t(k) * 9 + size_t(k)] = 1;
            dot(90 + k, 10 + k);
        }
        s.mask(90, 10, 9, 9, ink.data(), pen, all);
        std::vector<Placed> one{ { &v, at, &s } };
        Composer f;
        const uint32_t* first = f.compose(q.data(), W, H, W, nullptr, -1, one, false);
        const std::vector<uint32_t> whole(first, first + W * H);
        const Rect stairs{ at.x + 2, at.y + 2, w + 8, h + 8 };
        int gray = 0, other = 0;
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
                if ((whole[size_t(y) * W + size_t(x)] & 0xffffffu) != q[size_t(y) * W + size_t(x)])
                    ++(x >= stairs.x && x < stairs.x + stairs.w && y >= stairs.y && y < stairs.y + stairs.h ? gray : other);
        check(gray > 40, "FXAA: the slanted line is smoothed");
        check(other == 0, "FXAA: text and an upright line stay as drawn");
        // a small change: the same picture as all of it anew
        for (int k = 0; k < 6; ++k) {
            const uint32_t old = q[size_t(at.y + 5 + 14 + k) * W + size_t(at.x + 5 + 21 + k)];
            q[size_t(at.y + 5 + 14 + k) * W + size_t(at.x + 5 + 21 + k)] = old ? 0u : 0xffffffu;
        }
        const Rect part{ at.x + 26, at.y + 19, 6, 6 };
        const uint32_t* a = f.compose(q.data(), W, H, W, &part, 1, one, false);
        const std::vector<uint32_t> little(a, a + W * H);
        Composer g;
        check(same(g.compose(q.data(), W, H, W, nullptr, -1, one, false), little), "FXAA: a small change gives the whole picture's pixels");
        // the slanted line: covered by a rectangle it is no longer there, and text over it stays sharp
        std::vector<uint8_t> m;
        const Rect all1{ 0, 0, v_w, v_h };
        auto marks = [&](const Rect& r) { s.slanted(r, m); return int(std::count(m.begin(), m.end(), uint8_t(1))); };
        check(marks(all1) > 2 * w && marks(all1) < 8 * w, "FXAA: the pixels beside the slanted line, and no others");
        check(marks({ 70, 0, 100, 60 }) == 0, "FXAA: none for text and an upright line");
        const Rect box{ 5, 5, 30, 40 };
        pen.rgb = 0xffffff;
        s.rects(&box, 1, pen, all);
        check(marks(box) == 0 && marks({ 40, 5, 30, 40 }) > 20, "FXAA: a rectangle takes its part of the line away");
        pen.rgb = 0;
        std::vector<uint8_t> block(9 * 9, 1);
        s.mask(40, 25, 9, 9, block.data(), pen, all);
        check(marks({ 39, 24, 11, 11 }) == 0, "FXAA: text over the line stays sharp");
        setOption("fxaa", "off");
        check(same(f.compose(q.data(), W, H, W, nullptr, 0, one, false), q) && f.all(), "FXAA off: as drawn again, all of it");
        check(!gpuDrawing.on, "FXAA off: the shapes are no longer followed");
    }

    // the performance display
    setOption("hud", "on");
    check(frames > 0 && v.visible() && v.ticking() && !v.running(), "on: it wants a frame now and then");
    v.frame();
    const uint32_t* out = c.compose(p.data(), W, H, W, nullptr, 0, views, false);
    check(!same(out, p) && same(out, p, &at), "it is in its view and nowhere else");
    bool covered = !c.changed().empty();
    for (const Rect& r : c.changed())
        covered = covered && r.x >= at.x && r.y >= at.y && r.x + r.w <= at.x + at.w && r.y + r.h <= at.y + at.h;
    check(c.all() || covered, "the changed parts are in the view");
    int tx = 0, ty = 0;
    check(triangle(v, tx, ty), "its triangle is there");
    auto wait = [&] {   // a single click counts when no second one came
        std::this_thread::sleep_for(std::chrono::milliseconds(700));
        for (int i = 0; i < 3; ++i) {
            v.frame();
            c.compose(p.data(), W, H, W, nullptr, 0, views, false);
        }
    };
    check(v.press(1, tx, ty) && v.release(1, tx, ty), "a click on it is not the picture's");
    wait();
    check(v.mode() == View::Hidden, "one click hides");
    wait();
    check(!v.running() && !v.ticking(), "hidden: no frames");
    triangle(v, tx, ty);
    v.press(1, tx, ty), v.release(1, tx, ty);
    wait();
    check(v.mode() == View::Shown, "one click shows");
    wait();
    triangle(v, tx, ty);
    v.press(1, tx, ty), v.release(1, tx, ty), v.press(1, tx, ty), v.release(1, tx, ty);
    check(v.mode() == View::Floating && floats == 1, "a double click floats it");
    check(v.floatImage().w > 20 && v.floatImage().h > 20, "the floating picture");
    setOption("hud", "off");
    check(v.mode() != View::Floating && floats == 0, "switched off: the small window goes");
    setOption("hud", "on");
    wait();
    triangle(v, tx, ty);
    check(v.press(3, tx, ty) && menus == 1, "a right click asks for the menu");
    setOption("hud", "off");
    out = c.compose(p.data(), W, H, W, nullptr, 0, views, false);
    check(same(out, p), "switched off: the picture is whole again");
    check(!v.visible(), "and nothing lies over it");

    // the dirty parts: as composing it all
    setOption("hud", "on");
    v.frame();
    c.compose(p.data(), W, H, W, nullptr, -1, views, false);
    Rect d[2] = { { 10, 10, 60, 50 }, { 200, 100, 150, 150 } };
    for (const Rect& r : d)
        for (int y = r.y; y < r.y + r.h; ++y)
            for (int x = r.x; x < r.x + r.w; ++x)
                p[size_t(y * W + x)] ^= 0x3f7f1fu;
    std::vector<uint32_t> part(c.compose(p.data(), W, H, W, d, 2, views, false), c.compose(p.data(), W, H, W, nullptr, 0, views, false) + W * H);
    Composer whole;
    check(same(whole.compose(p.data(), W, H, W, nullptr, -1, views, false), part), "parts and whole give the same");
    setOption("hud", "off");

    // folded to one column, and back
    setOption("hud", "on");
    v.frame();
    c.compose(p.data(), W, H, W, nullptr, -1, views, false);
    triangle(v, tx, ty);
    int ax = -1;
    for (int x = tx - 40; x > 0 && ax < 0; --x)
        if (v.motion(x, 30), v.hovering())
            ax = x;
    check(ax > 0 && !v.running(), "its left edge has the arrow");
    const int wide = v.floatImage().w;
    show(v, c, p, views, argc > 1 ? argv[1] : nullptr, "wide");
    check(v.press(1, ax - 4, 30) && v.release(1, ax - 4, 30) && v.narrow() && v.running(), "a click on it folds the display");
    std::this_thread::sleep_for(std::chrono::milliseconds(160));
    c.compose(p.data(), W, H, W, nullptr, 0, views, false);
    show(v, c, p, views, argc > 1 ? argv[1] : nullptr, "moving");
    wait();
    wait();
    const int thin = v.floatImage().w;
    check(!v.running() && thin < wide - 20, "it is narrower then");
    for (int x = tx - 20; x > 0; --x)
        if (v.motion(x, 30), v.hovering())
            break;
    show(v, c, p, views, argc > 1 ? argv[1] : nullptr, "narrow");
    v.narrowOrWiden();
    wait();
    wait();
    check(v.floatImage().w == wide, "and wide again");

    // whose frames count
    View w;
    w.setSize(v_w, v_h);
    w.setApi("Test");
    w.frame(false);
    check(w.ticking() && !w.running(), "shown: numbers now and then, no frame at every refresh");
    setOption("hud", "off");
    check(!w.ticking(), "off: not even that");

    // HDR: the marks, the switch, the notice
    setOption("hdrswitch", "on");
    v.setHdrState(true, "");
    check(v.hdrOn(), "HDR where the display has it");
    out = c.compose(p.data(), W, H, W, nullptr, -1, views, true);
    const int in = (at.y + at.h / 2) * W + at.x + at.w / 2;
    check(out[in] >> 24 == 255 && out[0] >> 24 == 0, "the view may shine, the rest of the window not");
    check(out[(at.y + at.h - 3) * W + at.x + 1] >> 24 == 0, "its switch not either");
    check(v.press(1, 1, at.h - 2) && !v.hdrOn(), "a click in the corner: off");
    v.release(1, 1, at.h - 2);
    v.setHdrState(false, "No HDR in a test.");
    v.press(1, 1, at.h - 2);
    check(v.running(), "without HDR: the notice says why");
    // 0.39.05: its title in the program's own colour where the program keeps the place (setSpot); elsewhere as it was
    for (const bool spot : { false, true }) {
        View n;
        n.setSize(v_w, v_h);
        n.setApi("Test");
        if (spot)
            n.setSpot({ 0, 0, 150, 40 }, 30, 60, 0xffff00, 0x00ff00);
        n.setHdrState(false, "No HDR in a test.");
        n.clickHdr(10, 20);
        for (int i = 0; i < 4; ++i)
            wait(), n.frame(false);
        std::vector<View::Layer> layers;
        n.layers(layers);
        int program = 0, own = 0;
        for (const View::Layer& l : layers)
            for (const uint32_t px : l.image->px)
                program += px == 0xffffff00u, own += px == 0xffffd678u;
        check(spot ? program > 20 && own == 0 : program == 0 && own > 20,
              spot ? "the notice's title in the colour of the program's lines" : "the notice's title in its own yellow");
    }
    setOption("hdrswitch", "off");

    gpuLoad();   // whatever it is, it does not fail
    std::printf("GFXHUDTEST RESULT: %s\n", bad ? "FAIL" : "PASS");
    return bad != 0;
}
