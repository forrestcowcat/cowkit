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
// Pens other than the plain ones (CowKit 0.39.12): ExtCreatePen's wide lines with their ends and corners, dashes and dots.
// A wide line is one shape, filled once: where its pieces lie over each other R2_XORPEN does not undo itself.
#include "../core/drawing.h"
#include "pen.h"
#include <cmath>
namespace yours {
namespace {
struct Dot {
    double x, y;
};
using Shape = std::vector<Dot>;
void add(std::vector<Shape> &all, Shape s) { // all turn the same way
    double area = 0;
    for (size_t i = 0; i < s.size(); ++i) {
        auto &a = s[i], &b = s[(i + 1) % s.size()];
        area += a.x * b.y - b.x * a.y;
    }
    if (area < 0)
        std::reverse(s.begin(), s.end());
    if (area != 0)
        all.push_back(std::move(s));
}
void circle(std::vector<Shape> &all, Dot c, double r) {
    Shape s;
    const int n = std::max(12, std::min(64, int(r * 4)));
    for (int i = 0; i < n; ++i)
        s.push_back({c.x + r * std::cos(i * 6.283185307179586 / n), c.y + r * std::sin(i * 6.283185307179586 / n)});
    add(all, s);
}
void corner(std::vector<Shape> &all, Dot a, Dot m, Dot b, double r, DWORD join) {
    if (join == PS_JOIN_ROUND)
        return circle(all, m, r);
    double ux = m.x - a.x, uy = m.y - a.y, vx = b.x - m.x, vy = b.y - m.y;
    const double u = std::hypot(ux, uy), v = std::hypot(vx, vy);
    ux /= u, uy /= u, vx /= v, vy /= v;
    const double turn = ux * vy - uy * vx, along = ux * vx + uy * vy;
    if (std::fabs(turn) < 1e-9)
        return;
    const double side = turn > 0 ? -r : r; // the outside of the corner
    const Dot p{m.x - uy * side, m.y + ux * side}, q{m.x - vy * side, m.y + vx * side};
    if (join == PS_JOIN_MITER && 2 / (1 + along) <= 100) { // the miter limit of GDI: 10
        const double t = side / (1 + along);
        add(all, {m, p, {m.x - (uy + vy) * t, m.y + (ux + vx) * t}, q});
    } else
        add(all, {m, p, q});
}
void wide(std::vector<Shape> &all, const std::vector<Dot> &p, const Stroke &s) {
    const double r = s.width / 2.;
    const bool ring = p.size() > 3 && p.front().x == p.back().x && p.front().y == p.back().y;
    for (size_t i = 0; i + 1 < p.size(); ++i) {
        Dot a = p[i], b = p[i + 1];
        const double l = std::hypot(b.x - a.x, b.y - a.y), x = (b.x - a.x) / l * r, y = (b.y - a.y) / l * r;
        if (s.cap == PS_ENDCAP_SQUARE && !ring) {
            if (!i)
                a = {a.x - x, a.y - y};
            if (i + 2 == p.size())
                b = {b.x + x, b.y + y};
        }
        add(all, {{a.x - y, a.y + x}, {b.x - y, b.y + x}, {b.x + y, b.y - x}, {a.x + y, a.y - x}});
        if (i + 2 < p.size())
            corner(all, p[i], p[i + 1], p[i + 2], r, s.join);
        else if (ring)
            corner(all, p[i], p[0], p[1], r, s.join);
    }
    if (s.cap == PS_ENDCAP_ROUND && !ring) {
        circle(all, p.front(), r);
        circle(all, p.back(), r);
    }
}
void fill(HDC h, const std::vector<Shape> &all, COLORREF ink) { // each row's stretches, by the middles of the pixels
    double top = 1e9, bottom = -1e9;
    for (auto &s : all)
        for (auto &d : s) {
            top = std::min(top, d.y);
            bottom = std::max(bottom, d.y);
        }
    std::vector<std::pair<double, int>> cuts;
    for (int y = std::max(-32768, int(std::floor(top))); y < bottom && y < 32768; ++y) {
        const double m = y + 0.5;
        cuts.clear();
        for (auto &s : all)
            for (size_t i = 0; i < s.size(); ++i) {
                auto &a = s[i], &b = s[(i + 1) % s.size()];
                if ((a.y <= m) != (b.y <= m))
                    cuts.push_back({a.x + (m - a.y) * (b.x - a.x) / (b.y - a.y), a.y < b.y ? 1 : -1});
            }
        std::sort(cuts.begin(), cuts.end());
        int turns = 0;
        double from = 0;
        for (auto &c : cuts) {
            if (!turns)
                from = c.first;
            turns += c.second;
            const int x0 = int(std::ceil(from - 0.5)), x1 = int(std::ceil(c.first - 0.5));
            if (!turns && x1 > x0)
                span(h, {x0, y, x1, y + 1}, ink);
        }
    }
}
// Cuts the way into its dashes; the pattern goes on around the corners
std::vector<std::vector<Dot>> cut(const std::vector<Dot> &p, const std::vector<int> &dash) {
    std::vector<std::vector<Dot>> out;
    size_t k = 0;
    double left = dash[0];
    std::vector<Dot> now{p[0]};
    for (size_t i = 0; i + 1 < p.size(); ++i) {
        const double l = std::hypot(p[i + 1].x - p[i].x, p[i + 1].y - p[i].y);
        double at = 0;
        while (l - at > left) {
            at += left;
            const Dot d{p[i].x + (p[i + 1].x - p[i].x) * at / l, p[i].y + (p[i + 1].y - p[i].y) * at / l};
            if (!(k & 1)) {
                now.push_back(d);
                out.push_back(now);
            }
            now = {d};
            k = (k + 1) % dash.size();
            left = dash[k];
        }
        left -= l - at;
        now.push_back(p[i + 1]);
    }
    if (!(k & 1) && now.size() > 1)
        out.push_back(now);
    return out;
}
} // namespace
bool strokeLines(HDC h, const Stroke &s, const POINT *points, int n, COLORREF ink) {
    // an integer is the middle of its pixel for a wide line, a thin one is drawn from pixel to pixel
    const double half = s.width > 1 ? 0.5 : 0;
    std::vector<Dot> p;
    for (int i = 0; i < n; ++i) {
        const Dot d{points[i].x + half, points[i].y + half};
        if (p.empty() || d.x != p.back().x || d.y != p.back().y)
            p.push_back(d);
    }
    if (p.size() < 2) {
        if (s.width > 1 && s.cap != PS_ENDCAP_FLAT) {
            std::vector<Shape> one;
            const double r = s.width / 2.;
            if (s.cap == PS_ENDCAP_ROUND)
                circle(one, p[0], r);
            else
                add(one, {{p[0].x - r, p[0].y - r}, {p[0].x + r, p[0].y - r}, {p[0].x + r, p[0].y + r}, {p[0].x - r, p[0].y + r}});
            fill(h, one, ink);
        }
        return true;
    }
    std::vector<std::vector<Dot>> ways;
    if (s.dash.empty())
        ways.push_back(p);
    else
        ways = cut(p, s.dash);
    if (s.width > 1) {
        std::vector<Shape> all;
        for (auto &w : ways)
            wide(all, w, s);
        fill(h, all, ink);
        return true;
    }
    for (auto &w : ways)
        for (size_t i = 0; i + 1 < w.size(); ++i)
            thin(h, {LONG(std::lround(w[i].x)), LONG(std::lround(w[i].y)), LONG(std::lround(w[i + 1].x)), LONG(std::lround(w[i + 1].y))});
    return true;
}
} // namespace yours
