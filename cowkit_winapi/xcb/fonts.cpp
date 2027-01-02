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
// fonts.cpp: which file has a font (CowKit 0.39.21, requested by Forrest Cowcat: out of text.cpp, for systems without fontconfig)
#include "platform.h"
#include <fontconfig/fontconfig.h>
namespace yours::platform {
bool findFont(const std::string &name, bool bold, bool italic, FontFile &out) {
    auto p = FcPatternCreate();
    if (!name.empty())
        FcPatternAddString(p, FC_FAMILY, reinterpret_cast<const FcChar8 *>(name.c_str()));
    // Windows' dialog fonts and an empty name: the system's sans serif
    FcPatternAddString(p, FC_FAMILY, reinterpret_cast<const FcChar8 *>("sans-serif"));
    FcPatternAddInteger(p, FC_WEIGHT, bold ? FC_WEIGHT_BOLD : FC_WEIGHT_REGULAR);
    FcPatternAddInteger(p, FC_SLANT, italic ? FC_SLANT_ITALIC : FC_SLANT_ROMAN);
    FcPatternAddBool(p, FC_OUTLINE, FcTrue);
    FcConfigSubstitute(nullptr, p, FcMatchPattern);
    FcDefaultSubstitute(p);
    FcResult why{};
    auto m = FcFontMatch(nullptr, p, &why);
    FcPatternDestroy(p);
    if (!m)
        return false;
    FcChar8 *file{};
    int weight = FC_WEIGHT_REGULAR, lean = FC_SLANT_ROMAN;
    const bool ok = FcPatternGetString(m, FC_FILE, 0, &file) == FcResultMatch;
    if (ok)
        out.file = reinterpret_cast<const char *>(file);
    FcPatternGetInteger(m, FC_INDEX, 0, &out.index);
    FcPatternGetInteger(m, FC_WEIGHT, 0, &weight);
    FcPatternGetInteger(m, FC_SLANT, 0, &lean);
    FcPatternDestroy(m);
    out.bold = weight >= FC_WEIGHT_DEMIBOLD;
    out.italic = lean != FC_SLANT_ROMAN;
    return ok;
}
std::string findEmoji() {
    std::string s;
    auto p = FcNameParse(reinterpret_cast<const FcChar8 *>("emoji:color=true"));
    FcConfigSubstitute(nullptr, p, FcMatchPattern);
    FcDefaultSubstitute(p);
    FcResult why{};
    FcChar8 *file{};
    if (auto m = FcFontMatch(nullptr, p, &why)) {
        if (FcPatternGetString(m, FC_FILE, 0, &file) == FcResultMatch)
            s = reinterpret_cast<const char *>(file);
        FcPatternDestroy(m);
    }
    FcPatternDestroy(p);
    return s;
}
std::vector<std::string> fontNames() {
    std::vector<std::string> v;
    auto p = FcPatternCreate();
    auto o = FcObjectSetBuild(FC_FAMILY, nullptr);
    if (auto s = FcFontList(nullptr, p, o)) {
        for (int i = 0; i < s->nfont; ++i) {
            FcChar8 *name{};
            if (FcPatternGetString(s->fonts[i], FC_FAMILY, 0, &name) == FcResultMatch)
                v.push_back(reinterpret_cast<const char *>(name));
        }
        FcFontSetDestroy(s);
    }
    FcObjectSetDestroy(o);
    FcPatternDestroy(p);
    return v;
}
} // namespace yours::platform
