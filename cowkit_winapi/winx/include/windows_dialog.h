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
// windows_dialog.h: for the program itself (it can be included beside Windows' own headers).  CowKit 0.39.15, requested by
// Forrest Cowcat.  A dialog of Windows' own that YOURS has no name for (IFileOpenDialog ...) belongs to no window of the X server:
//     yoursWindowsDialog( [&]( void *owner ) { ... pDialog->Show( static_cast<HWND>( owner ) ); ... } );
// runs it in a thread of its own (COM is ready there: make the dialog inside), with an unseen window of Windows' as its owner, and
// goes on showing the program's windows until it returns.
#pragma once
#include <functional>
void yoursWindowsDialog(const std::function<void(void *owner)> &);
