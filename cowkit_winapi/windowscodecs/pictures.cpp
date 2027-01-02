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
// PNG: each row with the filter None, Sub or Up (the one that leaves the smallest numbers), deflate with fixed Huffman codes and
// matches from chains of a hash table (0.39.31; before: "Up" where it helped, the one last place).
// JPEG: baseline, 4:4:4, the tables of the standard's annex K.
#include "pictures.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <utility>
namespace yours {
namespace {
using Bytes = std::vector<unsigned char>;
struct LowFirst { // deflate's bits
    Bytes &to;
    uint32_t held = 0;
    int n = 0;
    void put(unsigned v, int bits) {
        held |= v << n;
        for (n += bits; n >= 8; n -= 8, held >>= 8)
            to.push_back(static_cast<unsigned char>(held));
    }
    void code(unsigned v, int bits) { // Huffman codes begin with their highest bit
        unsigned r = 0;
        for (int i = 0; i < bits; ++i)
            r |= (v >> i & 1) << (bits - 1 - i);
        put(r, bits);
    }
    void letter(unsigned v) {
        if (v < 144) code(48 + v, 8);
        else if (v < 256) code(400 + v - 144, 9);
        else if (v < 280) code(v - 256, 7);
        else code(192 + v - 280, 8);
    }
};
// (CowKit 0.39.31, requested by Forrest Cowcat: one PNG writer in CowKit, with what each of the two had.  From cowkit_x11's
// writer of 0.39.27: the earlier places with the same three bytes as a chain, 48 of them looked at, in place of the one last
// place; the row filter chosen of None, Sub and Up; sums by table and in runs.  From here: the codes worked out, not looked up.)
void deflate(const Bytes &in, Bytes &out) {
    out.push_back(0x78);
    out.push_back(0x01);
    LowFirst b{out};
    b.put(1, 1);
    b.put(1, 2);
    const size_t n = in.size();
    std::vector<int32_t> head(1 << 15, -1), prev(n, -1);
    auto hashAt = [&](size_t i) { return ((uint32_t(in[i]) << 10) ^ (uint32_t(in[i + 1]) << 5) ^ uint32_t(in[i + 2])) & 0x7fffu; };
    for (size_t i = 0; i < n;) {
        size_t len = 0, back = 0;
        if (i + 3 <= n) {
            const size_t most = std::min<size_t>(258, n - i);
            int looked = 0;
            for (int32_t c = head[hashAt(i)]; c >= 0 && i - size_t(c) <= 32768 && looked < 48; c = prev[size_t(c)], ++looked) {
                size_t l = 0;
                while (l < most && in[size_t(c) + l] == in[i + l])
                    ++l;
                if (l > len) {
                    len = l;
                    back = i - size_t(c);
                    if (l == most)
                        break;
                }
            }
        }
        size_t step = 1;
        if (len < 3) {
            b.letter(in[i]);
        } else {
            // length and distance: a code for each power of two in four (two) parts, and the rest in plain bits
            if (len == 258)
                b.letter(285);
            else {
                const unsigned v = unsigned(len - 3);
                int e = 0;
                while (v >> (e + 3))
                    ++e;
                b.letter(257 + unsigned(e) * 4 + (v >> e));
                b.put(v & ((1u << e) - 1), e);
            }
            const unsigned d = unsigned(back - 1);
            int e = 0;
            while (d >> (e + 2))
                ++e;
            b.code(unsigned(e) * 2 + (d >> e), 5);
            b.put(d & ((1u << e) - 1), e);
            step = len;
        }
        for (size_t k = 0; k < step; ++k, ++i)
            if (i + 3 <= n) {
                const uint32_t h = hashAt(i);
                prev[i] = head[h];
                head[h] = int32_t(i);
            }
    }
    b.letter(256);
    b.put(0, 7);
    uint32_t p = 1, q = 0;
    for (size_t i = 0; i < n;) { // 5552 bytes are the most before the sums must be reduced
        for (const size_t end = std::min(n, i + 5552); i < end; ++i) {
            p += in[i];
            q += p;
        }
        p %= 65521;
        q %= 65521;
    }
    for (auto v : {q >> 8, q, p >> 8, p})
        out.push_back(static_cast<unsigned char>(v));
}
void four(Bytes &to, uint32_t v) {
    for (int s = 24; s >= 0; s -= 8)
        to.push_back(static_cast<unsigned char>(v >> s));
}
void chunk(Bytes &to, const char *name, const Bytes &data) {
    static uint32_t table[256];
    if (!table[1])
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t c = i;
            for (int k = 0; k < 8; ++k)
                c = c >> 1 ^ (c & 1 ? 0xedb88320u : 0);
            table[i] = c;
        }
    four(to, uint32_t(data.size()));
    const size_t from = to.size();
    to.insert(to.end(), name, name + 4);
    to.insert(to.end(), data.begin(), data.end());
    uint32_t c = ~0u;
    for (size_t i = from; i < to.size(); ++i)
        c = table[(c ^ to[i]) & 0xff] ^ c >> 8;
    four(to, ~c);
}
// row(y, to): the w * 3 bytes of row y as red, green, blue.  Each row goes as it is, as the steps from the pixel before
// (Sub) or as the steps from the row above (Up): the one that leaves the smallest numbers
template <class Row> Bytes pngFrom(unsigned w, unsigned h, Row row) {
    Bytes out{0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'}, head, packed;
    four(head, w);
    four(head, h);
    for (int v : {8, 2, 0, 0, 0})
        head.push_back(static_cast<unsigned char>(v));
    const size_t wide = size_t(w) * 3;
    Bytes raw((wide + 1) * h), now(wide), above(wide, 0), tried(wide);
    for (unsigned y = 0; y < h; ++y) {
        row(y, now.data());
        unsigned char *to = raw.data() + (wide + 1) * y;
        unsigned long least = ~0ul;
        for (int filter = 0; filter < 3; ++filter) {
            unsigned long sum = 0;
            for (size_t k = 0; k < wide; ++k) {
                unsigned char v = now[k];
                if (filter == 1)
                    v = static_cast<unsigned char>(v - (k >= 3 ? now[k - 3] : 0));
                else if (filter == 2)
                    v = static_cast<unsigned char>(v - above[k]);
                tried[k] = v;
                sum += v < 128 ? v : 256u - v;
            }
            if (sum < least) {
                least = sum;
                to[0] = static_cast<unsigned char>(filter);
                std::memcpy(to + 1, tried.data(), wide);
            }
        }
        above.swap(now);
    }
    deflate(raw, packed);
    chunk(out, "IHDR", head);
    chunk(out, "IDAT", packed);
    chunk(out, "IEND", {});
    return out;
}
} // namespace
Bytes pngOf(const unsigned char *bgr, unsigned w, unsigned h, size_t stride) {
    return pngFrom(w, h, [&](unsigned y, unsigned char *to) {
        const unsigned char *r = bgr + y * stride;
        for (unsigned x = 0; x < w; ++x, r += 3, to += 3)
            to[0] = r[2], to[1] = r[1], to[2] = r[0];
    });
}
Bytes pngOfPixels(const uint32_t *xrgb, unsigned w, unsigned h, size_t stride) {
    return pngFrom(w, h, [&](unsigned y, unsigned char *to) {
        const uint32_t *r = xrgb + y * stride;
        for (unsigned x = 0; x < w; ++x, to += 3)
            to[0] = static_cast<unsigned char>(r[x] >> 16), to[1] = static_cast<unsigned char>(r[x] >> 8), to[2] = static_cast<unsigned char>(r[x]);
    });
}
namespace {
const unsigned char zigzag[64]{0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
                               35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};
const unsigned char light[64]{16, 11, 10, 16, 24, 40, 51, 61, 12, 12, 14, 19, 26, 58, 60, 55, 14, 13, 16, 24, 40, 57, 69, 56, 14, 17, 22, 29, 51, 87, 80, 62,
                              18, 22, 37, 56, 68, 109, 103, 77, 24, 35, 55, 64, 81, 104, 113, 92, 49, 64, 78, 87, 103, 121, 120, 101, 72, 92, 95, 98, 112, 100, 103, 99};
const unsigned char colours[16]{17, 18, 24, 47, 18, 21, 26, 66, 24, 26, 56, 99, 47, 66, 99, 99}; // the corner, 99 elsewhere
struct Codes {
    unsigned char lengths[16];
    Bytes symbols;
    unsigned code[256]{};
    int bits[256]{};
    void make() {
        unsigned c = 0;
        size_t at = 0;
        for (int n = 1; n <= 16; ++n, c <<= 1)
            for (int i = 0; i < lengths[n - 1]; ++i, ++c)
                code[symbols[at]] = c, bits[symbols[at++]] = n;
    }
};
// One table for the steps of the mean and one for the rest, for light and colour alike: a few bytes more in the picture,
// 400 fewer numbers here
Codes meanCodes() {
    Codes c{{0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0}, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}, {}, {}};
    c.make();
    return c;
}
Codes restCodes() {
    Codes c{{0, 2, 1, 3, 3, 2, 4, 3, 5, 5, 4, 4, 0, 0, 1, 0x7d},
            {0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31, 0x41, 0x06, 0x13, 0x51, 0x61, 0x07, 0x22, 0x71, 0x14, 0x32, 0x81, 0x91, 0xa1, 0x08, 0x23, 0x42, 0xb1, 0xc1,
             0x15, 0x52, 0xd1, 0xf0, 0x24, 0x33, 0x62, 0x72, 0x82}, {}, {}};
    for (int run = 0; run < 16; ++run) // the long ones, in the order of their numbers
        for (int size = 1; size <= 10; ++size)
            if (const auto s = static_cast<unsigned char>(run << 4 | size); std::find(c.symbols.begin(), c.symbols.end(), s) == c.symbols.end())
                c.symbols.push_back(s);
    c.make();
    return c;
}
struct HighFirst {
    Bytes &to;
    uint32_t held = 0;
    int n = 0;
    void put(unsigned v, int bits) {
        held = held << bits | (v & ((1u << bits) - 1));
        for (n += bits; n >= 8; n -= 8) {
            to.push_back(static_cast<unsigned char>(held >> (n - 8)));
            if (to.back() == 0xff)
                to.push_back(0);
        }
    }
};
int sizeOf(int v) {
    int n = 0;
    for (v = std::abs(v); v; v >>= 1)
        ++n;
    return n;
}
} // namespace
Bytes jpegOf(const unsigned char *bgr, unsigned w, unsigned h, size_t stride, int quality) {
    const int scale = quality < 50 ? 5000 / std::max(1, quality) : 200 - 2 * std::min(100, quality);
    unsigned char q[2][64];
    for (int i = 0; i < 64; ++i) {
        const int c = i % 8 < 4 && i / 8 < 4 ? colours[i / 8 * 4 + i % 8] : 99;
        q[0][i] = static_cast<unsigned char>(std::clamp((light[i] * scale + 50) / 100, 1, 255));
        q[1][i] = static_cast<unsigned char>(std::clamp((c * scale + 50) / 100, 1, 255));
    }
    static const Codes mean = meanCodes(), rest = restCodes();
    Bytes out{0xff, 0xd8, 0xff, 0xe0, 0, 16, 'J', 'F', 'I', 'F', 0, 1, 1, 0, 0, 1, 0, 1, 0, 0};
    auto add = [&](std::initializer_list<int> v) {
        for (int x : v)
            out.push_back(static_cast<unsigned char>(x));
    };
    for (int t = 0; t < 2; ++t) {
        add({0xff, 0xdb, 0, 67, t});
        for (auto z : zigzag)
            out.push_back(q[t][z]);
    }
    add({0xff, 0xc0, 0, 17, 8, int(h >> 8), int(h), int(w >> 8), int(w), 3, 1, 0x11, 0, 2, 0x11, 1, 3, 0x11, 1});
    for (auto t : {&mean, &rest}) {
        const int n = 19 + int(t->symbols.size());
        add({0xff, 0xc4, n >> 8, n, t == &rest ? 0x10 : 0});
        out.insert(out.end(), t->lengths, t->lengths + 16);
        out.insert(out.end(), t->symbols.begin(), t->symbols.end());
    }
    add({0xff, 0xda, 0, 12, 3, 1, 0, 2, 0, 3, 0, 0, 63, 0});
    float wave[8][8];
    for (int u = 0; u < 8; ++u)
        for (int x = 0; x < 8; ++x)
            wave[u][x] = float((u ? 0.5 : 0.35355339) * std::cos((2 * x + 1) * u * 3.14159265358979 / 16));
    HighFirst b{out};
    int before[3]{};
    for (unsigned y = 0; y < h; y += 8)
        for (unsigned x = 0; x < w; x += 8)
            for (int k = 0; k < 3; ++k) {
                float in[8][8], half[8][8];
                for (unsigned j = 0; j < 8; ++j)
                    for (unsigned i = 0; i < 8; ++i) {
                        const auto p = bgr + std::min(y + j, h - 1) * stride + std::min(x + i, w - 1) * 3;
                        const float B = p[0], G = p[1], R = p[2];
                        in[j][i] = k == 0 ? 0.299f * R + 0.587f * G + 0.114f * B - 128 : k == 1 ? -0.168736f * R - 0.331264f * G + 0.5f * B : 0.5f * R - 0.418688f * G - 0.081312f * B;
                    }
                for (int j = 0; j < 8; ++j)
                    for (int u = 0; u < 8; ++u) {
                        float s = 0;
                        for (int i = 0; i < 8; ++i)
                            s += in[j][i] * wave[u][i];
                        half[j][u] = s;
                    }
                int c[64];
                for (int z = 0; z < 64; ++z) {
                    const int u = zigzag[z] % 8, v = zigzag[z] / 8;
                    float s = 0;
                    for (int j = 0; j < 8; ++j)
                        s += half[j][u] * wave[v][j];
                    c[z] = int(std::lround(s / q[k > 0][zigzag[z]]));
                }
                const int step = c[0] - std::exchange(before[k], c[0]);
                int n = sizeOf(step), run = 0;
                b.put(mean.code[n], mean.bits[n]);
                b.put(unsigned(step < 0 ? step - 1 : step), n);
                for (int z = 1; z < 64; ++z) {
                    if (!c[z]) {
                        ++run;
                        continue;
                    }
                    for (; run > 15; run -= 16)
                        b.put(rest.code[0xf0], rest.bits[0xf0]);
                    n = sizeOf(c[z]);
                    b.put(rest.code[run << 4 | n], rest.bits[run << 4 | n]);
                    b.put(unsigned(c[z] < 0 ? c[z] - 1 : c[z]), n);
                    run = 0;
                }
                if (run)
                    b.put(rest.code[0], rest.bits[0]);
            }
    b.put(127, 7);
    add({0xff, 0xd9});
    return out;
}
// ---- reading a PNG (CowKit 0.39.18): inflate (RFC 1951) and the five filters (PNG, section 9).  Every length is checked:
// the file may be anything
namespace {
struct BitsIn {
    const unsigned char *p, *end;
    uint32_t have = 0;
    int n = 0;
    bool bad = false;
    unsigned get(int want) {
        while (n < want) {
            if (p == end) {
                bad = true;
                return 0;
            }
            have |= uint32_t(*p++) << n;
            n += 8;
        }
        const unsigned v = have & ((1u << want) - 1);
        have >>= want;
        n -= want;
        return v;
    }
};
struct CodesIn { // canonical Huffman codes: how many of each length, and the symbols in order
    int count[16]{}, symbol[288]{};
    void make(const unsigned char *lengths, int n) {
        std::fill(count, count + 16, 0);
        for (int k = 0; k < n; ++k)
            ++count[lengths[k]];
        count[0] = 0;
        int at[16]{};
        for (int k = 1; k < 15; ++k)
            at[k + 1] = at[k] + count[k];
        for (int k = 0; k < n; ++k)
            if (lengths[k])
                symbol[at[lengths[k]]++] = k;
    }
    int read(BitsIn &b) const {
        int code = 0, first = 0, index = 0;
        for (int k = 1; k < 16; ++k) {
            code |= int(b.get(1));
            if (code - count[k] < first)
                return symbol[index + code - first];
            index += count[k];
            first = (first + count[k]) << 1;
            code <<= 1;
            if (b.bad)
                return -1;
        }
        return -1;
    }
};
bool inflate(BitsIn &b, std::vector<unsigned char> &out, size_t most) {
    for (bool last = false; !last;) {
        last = b.get(1);
        const unsigned type = b.get(2);
        if (b.bad || type == 3)
            return false;
        if (type == 0) {
            b.get(b.n % 8);
            const unsigned len = b.get(16), not_ = b.get(16);
            if (b.bad || (len ^ 0xffff) != not_ || out.size() + len > most)
                return false;
            for (unsigned k = 0; k < len; ++k)
                out.push_back(static_cast<unsigned char>(b.get(8)));
            if (b.bad)
                return false;
            continue;
        }
        unsigned char lengths[320]{};
        int nl = 288, nd = 30;
        if (type == 1) {
            for (int k = 0; k < 288; ++k)
                lengths[k] = static_cast<unsigned char>(k < 144 ? 8 : k < 256 ? 9 : k < 280 ? 7 : 8);
            std::fill(lengths + 288, lengths + 318, static_cast<unsigned char>(5));
        } else {
            nl = int(b.get(5)) + 257;
            nd = int(b.get(5)) + 1;
            const int nc = int(b.get(4)) + 4;
            static const unsigned char order[]{16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
            unsigned char small[19]{};
            for (int k = 0; k < nc; ++k)
                small[order[k]] = static_cast<unsigned char>(b.get(3));
            if (b.bad || nl > 286 || nd > 30)
                return false;
            CodesIn c;
            c.make(small, 19);
            for (int k = 0; k < nl + nd;) {
                const int s = c.read(b);
                if (s < 0 || (s == 16 && k == 0))
                    return false;
                if (s < 16) {
                    lengths[k++] = static_cast<unsigned char>(s);
                    continue;
                }
                const unsigned char again = s == 16 ? lengths[k - 1] : static_cast<unsigned char>(0);
                int many = s == 16 ? 3 + int(b.get(2)) : s == 17 ? 3 + int(b.get(3)) : 11 + int(b.get(7));
                if (b.bad || k + many > nl + nd)
                    return false;
                while (many-- > 0)
                    lengths[k++] = again;
            }
        }
        CodesIn literal, distance;
        literal.make(lengths, nl);
        distance.make(lengths + nl, nd);
        for (;;) {
            int s = literal.read(b);
            if (s < 0 || b.bad)
                return false;
            if (s < 256) {
                if (out.size() >= most)
                    return false;
                out.push_back(static_cast<unsigned char>(s));
                continue;
            }
            if (s == 256)
                break;
            s -= 257;
            if (s > 28)
                return false;
            static const short base[]{3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
                                      31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
            static const char more[]{0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
            size_t len = size_t(base[s]) + b.get(more[s]);
            const int d = distance.read(b);
            if (d < 0 || d > 29)
                return false;
            const int extra = d < 4 ? 0 : d / 2 - 1;
            const size_t back = (d < 4 ? size_t(d) : size_t(2 + d % 2) << extra) + 1 + b.get(extra);
            if (b.bad || back > out.size() || out.size() + len > most)
                return false;
            while (len-- > 0)
                out.push_back(out[out.size() - back]);
        }
    }
    return true;
}
} // namespace
bool pngRead(const unsigned char *p, size_t n, int &w, int &h, std::vector<uint32_t> &out) {
    static const unsigned char sign[]{0x89, 'P', 'N', 'G', 13, 10, 26, 10};
    if (n < 33 || !std::equal(sign, sign + 8, p))
        return false;
    const auto word = [](const unsigned char *q) { return uint32_t(q[0]) << 24 | uint32_t(q[1]) << 16 | uint32_t(q[2]) << 8 | q[3]; };
    std::vector<unsigned char> packed, clear;
    std::vector<uint32_t> colours;
    uint32_t W = 0, H = 0;
    int kind = -1;
    for (size_t at = 8; at + 12 <= n;) {
        const uint32_t len = word(p + at);
        if (len > n - at - 12)
            return false;
        const unsigned char *d = p + at + 8;
        const auto is = [&](const char *name) { return std::equal(name, name + 4, reinterpret_cast<const char *>(p + at + 4)); };
        if (is("IHDR") && len >= 13) {
            W = word(d);
            H = word(d + 4);
            kind = d[9];
            if (!W || !H || W > 4096 || H > 4096 || d[8] != 8 || d[12]) // 16 bits, 1 to 4 bits, interlaced: NOT PORTED YET
                return false;
        } else if (is("PLTE")) {
            for (uint32_t k = 0; k + 2 < len; k += 3)
                colours.push_back(0xff000000u | uint32_t(d[k]) << 16 | uint32_t(d[k + 1]) << 8 | d[k + 2]);
        } else if (is("tRNS")) {
            clear.assign(d, d + len);
        } else if (is("IDAT")) {
            packed.insert(packed.end(), d, d + len);
        } else if (is("IEND")) {
            break;
        }
        at += size_t(len) + 12;
    }
    const size_t each = kind == 0 || kind == 3 ? 1 : kind == 2 ? 3 : kind == 4 ? 2 : kind == 6 ? 4 : 0;
    if (!each || packed.size() < 6)
        return false;
    const size_t row = size_t(W) * each;
    std::vector<unsigned char> raw;
    BitsIn b{packed.data() + 2, packed.data() + packed.size()};
    if (!inflate(b, raw, (row + 1) * H) || raw.size() != (row + 1) * H)
        return false;
    out.assign(size_t(W) * H, 0);
    std::vector<unsigned char> none(row, static_cast<unsigned char>(0));
    const unsigned char *up = none.data();
    for (uint32_t y = 0; y < H; ++y) {
        unsigned char *r = raw.data() + (row + 1) * y;
        const int filter = *r++;
        for (size_t x = 0; x < row; ++x) {
            const int a = x >= each ? r[x - each] : 0, u = up[x], c = x >= each ? up[x - each] : 0;
            int v = 0;
            if (filter == 1)
                v = a;
            else if (filter == 2)
                v = u;
            else if (filter == 3)
                v = (a + u) / 2;
            else if (filter == 4) {
                const int e = a + u - c, ea = e > a ? e - a : a - e, eu = e > u ? e - u : u - e, ec = e > c ? e - c : c - e;
                v = ea <= eu && ea <= ec ? a : eu <= ec ? u : c;
            }
            r[x] = static_cast<unsigned char>(r[x] + v);
        }
        up = r;
        for (uint32_t x = 0; x < W; ++x) {
            const unsigned char *q = r + size_t(x) * each;
            uint32_t v;
            if (kind == 3) {
                v = *q < colours.size() ? colours[*q] : 0xff000000u;
                if (*q < clear.size())
                    v = (v & 0xffffff) | uint32_t(clear[*q]) << 24;
            } else if (kind == 0 || kind == 4)
                v = (kind == 4 ? uint32_t(q[1]) : 255u) << 24 | uint32_t(q[0]) * 0x10101u;
            else
                v = (kind == 6 ? uint32_t(q[3]) : 255u) << 24 | uint32_t(q[0]) << 16 | uint32_t(q[1]) << 8 | q[2];
            out[size_t(y) * W + x] = v;
        }
    }
    w = int(W);
    h = int(H);
    return true;
}
} // namespace yours
