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

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include "KeepAwake_qt.h"

#if defined(__APPLE__)
#include <IOKit/pwr_mgt/IOPMLib.h>
#elif !defined(_WIN32) && defined(COWKIT_ORIGINALS_DBUS)
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#endif

namespace cowkit::originals
{
	namespace
	{
		bool kept = false;

#if defined(__APPLE__)
		IOPMAssertionID assertion = kIOPMNullAssertionID;
#elif !defined(_WIN32) && defined(COWKIT_ORIGINALS_DBUS)
		uint cookie = 0;	// the service's number for our wish; 0: none yet

		QDBusMessage call(const char* method)
		{
			return QDBusMessage::createMethodCall
			(
				QStringLiteral("org.freedesktop.ScreenSaver"),
				QStringLiteral("/org/freedesktop/ScreenSaver"),
				QStringLiteral("org.freedesktop.ScreenSaver"),
				QLatin1String(method)
			);
		}

		void letGo(uint number)
		{
			QDBusMessage m = call("UnInhibit");
			m << number;
			QDBusConnection::sessionBus().asyncCall(m);
		}
#endif
	}

	bool isKeptAwakeQt()
	{
		return kept;
	}

	void keepAwakeQt(bool on,const QString& program,const QString& why)
	{
		if (on == kept)
			return;

		kept = on;

#if defined(_WIN32)
		static_cast<void>(program);
		static_cast<void>(why);
		SetThreadExecutionState(on ? (ES_DISPLAY_REQUIRED|ES_SYSTEM_REQUIRED|ES_CONTINUOUS) : ES_CONTINUOUS);
#elif defined(__APPLE__)
		static_cast<void>(why);

		if (on)
		{
			CFStringRef name = program.toCFString();

			if (IOPMAssertionCreateWithName(kIOPMAssertionTypeNoDisplaySleep,kIOPMAssertionLevelOn,name,&assertion) != kIOReturnSuccess)
			{
				assertion = kIOPMNullAssertionID;
				kept = false;
			}

			CFRelease(name);
		}
		else if (assertion != kIOPMNullAssertionID)
		{
			IOPMAssertionRelease(assertion);
			assertion = kIOPMNullAssertionID;
		}
#elif defined(COWKIT_ORIGINALS_DBUS)
		if (!on)
		{
			if (cookie)
				letGo(cookie);

			cookie = 0;
			return;
		}

		if (!QCoreApplication::instance() || !QDBusConnection::sessionBus().isConnected())
			return;

		QDBusMessage m = call("Inhibit");
		m << program << why;

		// not waited for: a desktop without the service must not hold up the program
		QDBusPendingCallWatcher* const answer = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(m),QCoreApplication::instance());

		QObject::connect(answer,&QDBusPendingCallWatcher::finished,answer,[answer]()
		{
			const QDBusPendingReply<uint> number = *answer;

			if (!number.isError())
			{
				if (kept && !cookie)
					cookie = number.value();
				else
					letGo(number.value());	// switched off (and on) again meanwhile
			}

			answer->deleteLater();
		});
#else
		static_cast<void>(program);
		static_cast<void>(why);
#endif
	}
}
