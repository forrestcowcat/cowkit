/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 */
/* xpresenter_win32rhi_test.cpp -- [patched] CowKit 0.39.32, requested by Forrest Cowcat.  XPresenter_win32rhi.cpp had no
 * test of its own (XEphem's Win32 interface was its only user).  Since 0.39.32 it asks cowkit_x11/present/
 * choose_win32rhi.cpp which API to start; this shows one picture in a real window and says which API did it.
 *
 *   xpresenter_win32rhi_test [expect]     expect: what api() must contain ("Direct3D 9"), or "GDI" for the fallback
 * Environment, as the program's: COWKIT_X11_RHI, COWKIT_X11_RHI_SOFTWARE, COWKIT_X11_RHI_TEST_REFUSE.
 * Prints "XPRESENTER_WIN32RHI RESULT: PASS" or "... FAIL".  Windows only.
 */
#include <windows.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "Xlib/XPresenter.h"

int
main (int argc, char **argv)
{
	using cowkit::motif::XPicture;
	using cowkit::motif::XPresenter;
	const int W = 200, H = 120;
	std::vector<uint32_t> px ((size_t)W*H);
	std::string why;
	int bad = 0;

	for (int y = 0; y < H; y++)
	    for (int x = 0; x < W; x++)
		px[(size_t)y*W + x] = (uint32_t)((x*255/W) << 16 | (y*255/H) << 8 | 0x40);

	HWND w = CreateWindowExW (0, L"STATIC", L"xpresenter_win32rhi_test", WS_OVERLAPPEDWINDOW | WS_VISIBLE,
	    40, 40, W + 40, H + 60, NULL, NULL, GetModuleHandleW (NULL), NULL);
	if (!w) {
	    std::printf ("no window\nXPRESENTER_WIN32RHI RESULT: FAIL\n");
	    return (1);
	}
	std::printf ("apis built in: %s\n", XPresenter::apis().c_str());
	{
	    std::unique_ptr<XPresenter> p = XPresenter::create (w, why);
	    if (!p) {
		std::printf ("no presenter at all: %s\n", why.c_str());
		bad++;
	    } else {
		int dirty[4] = {10, 10, 50, 40};
		std::printf ("api: %s\ninfo: %s\nwhy: %s\n", p->api().c_str(), p->info().c_str(), why.c_str());
		if (!p->present (XPicture {px.data(), W, H, nullptr, -1})) {
		    std::printf ("the whole picture was not shown\n");
		    bad++;
		}
		for (int i = 0; i < 40*W; i++)
		    px[(size_t)i] ^= 0x00ffffff;
		if (!p->present (XPicture {px.data(), W, H, dirty, 1})) {
		    std::printf ("the changed part was not shown\n");
		    bad++;
		}
		if (argc > 1 && p->api().find (argv[1]) == std::string::npos) {
		    std::printf ("expected \"%s\" in the API's name\n", argv[1]);
		    bad++;
		}
		/* a fallback must say why; the asked-for way must not */
		if (argc > 1 && !std::strcmp (argv[1], "GDI") && why.empty()) {
		    std::printf ("GDI without a reason\n");
		    bad++;
		}
	    }
	}
	DestroyWindow (w);
	std::printf ("XPRESENTER_WIN32RHI RESULT: %s\n", bad ? "FAIL" : "PASS");
	return (bad ? 1 : 0);
}
