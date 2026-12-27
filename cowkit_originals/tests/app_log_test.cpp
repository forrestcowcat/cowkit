/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own Qt interface parts (Cowcat Blue, the Glass theme, the
 * performance display, the HDR switch), first written for his Qt port of Consed, where they
 * were the port's own code (Consed has nothing of them); no Consed code is used.
 * cowkit_originals needs Qt 6 (Widgets; the HDR window: Qt 6.7 or later).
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
// app_log_test.cpp -- CowKit 0.16.6: setUpAppLog_qt (Qt's messages in a log file, the first line
// saying which program; given a path, on every system).  0.39.04: closed again (closeAppLog_qt), and in
// a folder with a Chinese name.

#include <cowkit_originals/app/appLog_qt.h>
#include <cowkit_originals/settings/UiSettings_qt.h>

#include <QDir>
#include <QFile>
#include <QObject>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

using cowkit::originals::UiSettings;

class AppLogTest : public QObject {
   Q_OBJECT
private slots:
   void log()
   {
      UiSettings::Config c;
      c.format = QSettings::IniFormat;
      c.soOrganization = QStringLiteral( "LogTest" );
      c.soProductName = QStringLiteral( "CowKitTestProgram" );
      c.soVersion = QStringLiteral( "1.2.3 test build" );
      c.abLogPrefix = "cowkittest";
      UiSettings::setConfig( c );
#ifndef _WIN32
      cowkit::originals::setUpAppLog_qt();   // no path, not Windows: nothing (a terminal shows them)
#endif
      QTemporaryDir dir;
      QVERIFY( QDir( dir.path() ).mkdir( QStringLiteral( "\u732b\u5305" ) ) );   // ("cat bag")
      const QString soPath = dir.filePath( QStringLiteral( "\u732b\u5305/test.log" ) );
#ifndef _WIN32
      QVERIFY( !QFile::exists( soPath ) );
#endif
      cowkit::originals::setUpAppLog_qt( soPath );
      qWarning( "a warning for the log" );
      qCritical( "a critical one" );
      cowkit::originals::setUpAppLog_qt( dir.filePath( QStringLiteral( "other.log" ) ) );   // again: nothing
      QFile file( soPath );
      QVERIFY( file.open( QIODevice::ReadOnly | QIODevice::Text ) );   // (0.37.4: Text -- the log's lines end in \r\n on Windows)
      const QList<QByteArray> lines = file.readAll().split( '\n' );
      QVERIFY( lines.size() >= 3 );
      QVERIFY2( lines[ 0 ].contains( "[INFO] === CowKitTestProgram (1.2.3 test build, " ), lines[ 0 ].constData() );
      QVERIFY( lines[ 0 ].contains( ") started 20" ) );
      QVERIFY( lines[ 0 ].startsWith( '[' ) && lines[ 0 ].at( 13 ) == ']' );   // [hh:mm:ss.zzz]
      QVERIFY( lines[ 1 ].endsWith( "[WARNING] a warning for the log" ) );
      QVERIFY( lines[ 2 ].endsWith( "[CRITICAL] a critical one" ) );
      QVERIFY( !QFile::exists( dir.filePath( QStringLiteral( "other.log" ) ) ) );
      file.close();

      // 0.39.04: closed: no more lines, and the file can go (Windows deletes no open file: the test left its
      // folder behind on every run)
      const qint64 nSize = file.size();
      cowkit::originals::closeAppLog_qt();   // (QTest has the messages again)
      QTest::ignoreMessage( QtWarningMsg, "after the end" );
      qWarning( "after the end" );
      QCOMPARE( file.size(), nSize );
      cowkit::originals::closeAppLog_qt();   // again: nothing
      const QString soSecond = dir.filePath( QStringLiteral( "second.log" ) );
      cowkit::originals::setUpAppLog_qt( soSecond );   // it can be set up again
      cowkit::originals::closeAppLog_qt();
      QVERIFY( QFile( soSecond ).size() > 0 );
      QVERIFY2( dir.remove(), qPrintable( dir.errorString() ) );
      QVERIFY( !QFile::exists( soPath ) );
   }
};

int runAppLogTest( int argc, char** argv )
{
   AppLogTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "app_log_test.moc"
