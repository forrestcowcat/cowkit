/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
 * input through a backend (Qt 6 in cowkit_x11/qt; Win32 in cowkit_x11/win32). Written from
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
// choose_win32rhi.cpp -- [patched] CowKit 0.39.29, requested by Forrest Cowcat: see choose_win32rhi.h.  The lines are
// win32/backend_win32.cpp's presentInfo() of 0.37.19 - 0.39.28, moved here unchanged in what they do.
#include "choose_win32rhi.h"

#include <vector>

namespace cowx11 {
namespace be {

Win32RhiChoice chooseWin32Rhi(const std::string& env, const std::string& saved, bool software, const std::string& refuse)
{
    Win32RhiChoice c;
    win32rhi::Api api = win32rhi::Api::None;
    if (env == "off") {
        c.envOff = true;
    } else if (!env.empty() && env != "auto") {
        api = win32rhi::apiOfKey(env);
        c.forced = true;
        if (api == win32rhi::Api::None)
            c.envUnknown = true;
    } else if (saved == "off") {
        c.savedOff = true;
    } else {
        api = win32rhi::apiOfKey(saved);
        if (api == win32rhi::Api::None) {
            if (!saved.empty())
                c.note = "saved \"" + saved + "\" is not in this build: automatic; ";
            api = win32rhi::Api::D3D11;   // automatic
        }
    }
    if (api == win32rhi::Api::None)
        return c;
    // what to try, in order -- forced: that API alone; saved or automatic: that one, then the others
    std::vector<win32rhi::Api> order(1, api);
    if (!c.forced) {
        const win32rhi::Api autoOrder[] = { win32rhi::Api::D3D11, win32rhi::Api::D3D12, win32rhi::Api::OpenGL, win32rhi::Api::D3D9,
                                            win32rhi::Api::Vulkan, win32rhi::Api::OpenGLES };
        for (win32rhi::Api a : autoOrder)
            if (a != api)
                order.push_back(a);
    }
    for (win32rhi::Api a : order) {
        std::string why;
        // a comma-separated test list, to reach the later automatic candidates
        if (!refuse.empty() && ("," + refuse + ",").find(std::string(",") + win32rhi::key(a) + ",") != std::string::npos) {
            c.notPossible += std::string(win32rhi::displayName(a)) + " not possible: refused for the test (COWKIT_X11_RHI_TEST_REFUSE); ";
            continue;
        }
        if (win32rhi::start(a, software, why)) {
            c.on = true;
            c.api = a;
            break;
        }
        c.notPossible += std::string(win32rhi::displayName(a)) + " not possible: " + why + "; ";
    }
    return c;
}

}  // namespace be
}  // namespace cowx11
