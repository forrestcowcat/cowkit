/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own parts. This one was first written for his Qt
 * port of Ardour (Hush Host); no Ardour code is used.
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

// CowKit 1.00.00 (requested by Forrest Cowcat: "延迟诊断机制", first in Hush Host 9.10.0.188): finds where a program
// stalls. While it is on, a second thread watches whether the GUI thread still answers; when it did not for longer than
// the limit, the log says for how long and -- on Windows and Linux (glibc) -- where the GUI thread was (the functions on
// its stack). Off unless started. On Windows the names need the program's .pdb; needs dbghelp.

#pragma once

#include <string>

namespace cowkit::originals
{
	namespace LatencyProbe
	{
		// start if the environment variable logVariable is set: a file to write to (appended), or "stderr".
		// limitVariable: the limit in ms (without it 200; at least 50). A second call does nothing.
		void startFromEnvironment(const char* logVariable,const char* limitVariable);

		// start: from the GUI thread, with a QCoreApplication. logfile: a path (UTF-8), or "stderr"
		void start(const std::string& logfile,int limitMs = 200);

		// stop and write the summary (also done when the application quits)
		void stop();

		// a line of the caller's into the log, e.g. what the program is about to do (nothing while off)
		void note(const std::string& what);
	}
}
