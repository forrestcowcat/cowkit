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

// system_parts_test.cpp -- CowKit 1.00.00: cowkit_originals/system.  What needs a real screen, a real console or a
// real drag is in TESTS.md.

#include <cerrno>
#include <fcntl.h>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif
#include <QCursor>
#include <QDir>
#include <QFile>
#include <QKeyEvent>
#include <QProcess>
#include <QTemporaryDir>
#include <QTest>
#include <QWidget>

#include <cerrno>
#include <chrono>
#include <stdexcept>
#include <string>
#include <thread>

#include "cowkit_originals/system/ConsoleUtf8.h"
#include "cowkit_originals/system/EndProcess.h"
#include "cowkit_originals/system/Environment.h"
#include "cowkit_originals/system/FilePath.h"
#include "cowkit_originals/system/UserFolders.h"
#include "cowkit_originals/system/LocalTime.h"
#include "cowkit_originals/system/SharedLibrary.h"
#include "cowkit_originals/text/Text.h"
#include "cowkit_originals/text/Utf8.h"
#include "cowkit_originals/system/KeepAwake_qt.h"
#include "cowkit_originals/system/LatencyProbe_qt.h"
#include "cowkit_originals/system/NativeInput_qt.h"
#include "cowkit_originals/system/PenCursor_qt.h"

using namespace cowkit::originals;

class SystemPartsTest : public QObject
{
   Q_OBJECT

private Q_SLOTS:

   void consoleTwice()
   {
      ConsoleUtf8 a;
      ConsoleUtf8 b;   // one inside the other: both put back what they found
   }

   void keepAwakeOnAndOff()
   {
      QVERIFY( !isKeptAwakeQt() );
      keepAwakeQt( false );
      QVERIFY( !isKeptAwakeQt() );
      keepAwakeQt( true, QStringLiteral( "CowKit" ), QStringLiteral( "test" ) );
      QVERIFY( isKeptAwakeQt() );
      keepAwakeQt( true );
      QVERIFY( isKeptAwakeQt() );
      QTest::qWait( 50 );
      keepAwakeQt( false );
      QVERIFY( !isKeptAwakeQt() );
      QTest::qWait( 50 );
   }

   void keyWithoutShift()
   {
      // Windows: the virtual-key code of the 7 key is '7' on every layout
      const QKeyEvent seven( QEvent::KeyPress, Qt::Key_Ampersand, Qt::ShiftModifier, 8, 0x37, 0, QStringLiteral( "&" ) );
      const QKeyEvent f1( QEvent::KeyPress, Qt::Key_F1, Qt::NoModifier, 0x3b, 0x70, 0 );
#ifdef Q_OS_WIN
      QCOMPARE( static_cast<uint>( characterWithoutShiftQt( seven ) ), 0x37u );
#else
      QCOMPARE( static_cast<uint>( characterWithoutShiftQt( seven ) ), 0u );
#endif
      QCOMPARE( static_cast<uint>( characterWithoutShiftQt( f1 ) ), 0u );
   }

   void buttonsNow()
   {
#ifndef Q_OS_WIN   // (Windows: the user may be holding one)
      QCOMPARE( mouseButtonsNowQt(), Qt::MouseButtons( Qt::NoButton ) );
#else
      mouseButtonsNowQt();
#endif
   }

   void keyToAWindow()
   {
      const QKeyEvent a( QEvent::KeyPress, Qt::Key_A, Qt::NoModifier, 0x1e, 0x41, 0, QStringLiteral( "a" ) );
      QVERIFY( !sendKeyToNativeWindowQt( 0, a ) );   // no window
#ifdef Q_OS_WIN
      if ( QGuiApplication::platformName() == QLatin1String( "windows" ) ) {
         QWidget w;
         QVERIFY( sendKeyToNativeWindowQt( w.winId(), a ) );
      }
#endif
   }

   void sizeOfAWindow()
   {
      QVERIFY( nativeWindowSizeQt( 0 ).isEmpty() );
      const QString p = QGuiApplication::platformName();
      if ( p == QLatin1String( "windows" ) || p == QLatin1String( "xcb" ) ) {
         QWidget w;
         w.setWindowFlags( Qt::FramelessWindowHint );
         w.resize( 301, 203 );
         w.show();
         QTest::qWait( 200 );
         const QSize s = nativeWindowSizeQt( w.winId() );
         QVERIFY( qAbs( s.width() - 301 * w.devicePixelRatioF() ) <= 1 && qAbs( s.height() - 203 * w.devicePixelRatioF() ) <= 1 );
      }
   }

   void penCursor()
   {
      QCursor c( Qt::CrossCursor );
#ifdef Q_OS_WIN
      QVERIFY( systemPenCursorQt( c ) );
      QCOMPARE( c.shape(), Qt::BitmapCursor );
#else
      QVERIFY( !systemPenCursorQt( c ) );
      QCOMPARE( c.shape(), Qt::CrossCursor );
#endif
   }

   void pathParts()   // 1.00.01
   {
      const std::string s( 1, FilePath::separator );
      QCOMPARE( FilePath::join( "a", "b" ), "a" + s + "b" );
      QCOMPARE( FilePath::join( "a/", "/b", "c.wav" ), "a" + s + "b" + s + "c.wav" );
      QCOMPARE( FilePath::join( "", "b" ), std::string( "b" ) );
      QCOMPARE( FilePath::join( "a", "" ), std::string( "a" ) );
      QCOMPARE( FilePath::join( "a", "", "c" ), "a" + s + "c" );
      QCOMPARE( FilePath::join( "/", "b" ), std::string( "/b" ) );
      QCOMPARE( FilePath::join( "a", "b/" ), "a" + s + "b/" );
      QCOMPARE( FilePath::folderOf( "/a/b.wav" ), std::string( "/a" ) );
      QCOMPARE( FilePath::folderOf( "/a/b/" ), std::string( "/a/b" ) );
      QCOMPARE( FilePath::folderOf( "/a" ), std::string( "/" ) );
      QCOMPARE( FilePath::folderOf( "a" ), std::string( "." ) );
      QCOMPARE( FilePath::nameOf( "/a/b.wav" ), std::string( "b.wav" ) );
      QCOMPARE( FilePath::nameOf( "/a/b//" ), std::string( "b" ) );
      QCOMPARE( FilePath::nameOf( "b" ), std::string( "b" ) );
      QCOMPARE( FilePath::nameOf( "" ), std::string( "." ) );
      QCOMPARE( FilePath::nameOf( "/" ), s );
      QVERIFY( FilePath::isAbsolute( "/a" ) && !FilePath::isAbsolute( "a/b" ) && !FilePath::isAbsolute( "" ) );
#ifdef Q_OS_WIN
      QVERIFY( FilePath::isAbsolute( "C:\\a" ) && !FilePath::isAbsolute( "C:a" ) );
      QCOMPARE( FilePath::folderOf( "C:\\a" ), std::string( "C:\\" ) );
      QCOMPARE( FilePath::nameOf( "C:\\a\\b.wav" ), std::string( "b.wav" ) );
      QCOMPARE( FilePath::join( "C:\\", "a" ), std::string( "C:\\a" ) );
#endif
   }

   void filesWithAChineseName()   // 1.00.01
   {
      QTemporaryDir dir;
      const std::string base = FilePath::join( dir.path().toStdString(), "\xe5\xa5\xb6\xe7\x89\x9b\xe7\x8c\xab" );
      const std::string deep = FilePath::join( base, "a", "b" );
      QCOMPARE( FilePath::makeFolders( deep ), 0 );
      QCOMPARE( FilePath::makeFolders( deep + "/" ), 0 );
      QVERIFY( FilePath::isFolder( deep ) && FilePath::exists( deep ) && !FilePath::isFile( deep ) );
      QVERIFY( QDir( QString::fromStdString( deep ) ).exists() );   // the same name for Qt

      const std::string f = FilePath::join( base, "\xe6\xad\x8c.txt" );
      const std::string text( "one\r\ntwo\0three\n", 15 );
      FilePath::write( f, text );
      QVERIFY( FilePath::isFile( f ) && !FilePath::isLink( f ) && !FilePath::isExecutable( f ) );
      QCOMPARE( FilePath::read( f ), text );
      FilePath::write( f, "" );
      QCOMPARE( FilePath::read( f ), std::string() );
      QCOMPARE( FilePath::namesIn( base ).size(), std::size_t( 2 ) );   // "a" and the file: nothing left beside it

      const std::string g = FilePath::join( base, "g" );
      FilePath::write( g, "g" );
      QCOMPARE( FilePath::rename( g, f ), 0 );
      QCOMPARE( FilePath::read( f ), std::string( "g" ) );
      errno = 0;
      QCOMPARE( FilePath::rename( g, f ), -1 );
      QCOMPARE( errno, ENOENT );
      QCOMPARE( FilePath::remove( f ), 0 );
      errno = 0;
      QCOMPARE( FilePath::remove( f ), -1 );
      QCOMPARE( errno, ENOENT );
      QVERIFY( !FilePath::errorText( ENOENT ).empty() );
      QVERIFY( FilePath::namesIn( f ).empty() );
      bool told = false;
      try { FilePath::read( f ); } catch ( const std::runtime_error& e ) { told = std::string( e.what() ).find( f ) != std::string::npos; }
      QVERIFY( told );
      QVERIFY( FilePath::isExecutable( QCoreApplication::applicationFilePath().toStdString() ) );
   }

   void text()   // 1.00.04
   {
      const std::string cat = "\xe7\x8c\xab\xf0\x9f\x90\xb1 \xc3\x84";   // a Chinese cat, a drawn one, an A with dots
      std::size_t good = 0;
      QVERIFY( Utf8::isValid( cat ) );
      QVERIFY( !Utf8::isValid( "ab\xff", &good ) && good == 2 );
      QCOMPARE( Utf8::length( cat ), std::size_t( 4 ) );
      QCOMPARE( Utf8::part( cat, 1, 1 ), std::string( "\xf0\x9f\x90\xb1" ) );
      QCOMPARE( Utf8::toUtf16( cat ).size(), std::size_t( 5 ) );
      QCOMPARE( Utf8::fromUtf16( Utf8::toUtf16( cat ) ), cat );
      QCOMPARE( Utf8::fromLatin1( "\xc4" ), std::string( "\xc3\x84" ) );
      QCOMPARE( Utf8::toLatin1( cat ), std::string( "__ \xc4" ) );
      QCOMPARE( Utf8::foldCase( "\xc3\x84" "B\xc3\x9f" ), std::string( "\xc3\xa4" "bss" ) );
      QVERIFY( Text::compareNoCase( "Cat", "cAT" ) == 0 && Text::compareNoCase( "cat", "cow" ) < 0 && Text::compareNoCase( "catX", "CATy", 3 ) == 0 );
      QVERIFY( Text::matches( "*.s?", "a.so" ) && !Text::matches( "*.so", "a.sod" ) && Text::matches( "?", "\xe7\x8c\xab" ) );
      QCOMPARE( Text::toBase64( "cows", 4 ), std::string( "Y293cw==" ) );
      QCOMPARE( Text::fromBase64( "Y29\n3cw==" ), std::string( "cows" ) );
      QCOMPARE( Text::sha1( "abc" ), std::string( "a9993e364706816aba3e25717850c26c9cd0d89d" ) );
      QCOMPARE( Text::toDouble( Text::number( 0.1 ).c_str() ), 0.1 );
#ifdef _WIN32
      QCOMPARE( Text::fileUri( "C:\\a b" ), std::string( "file:///C:/a%20b" ) );
      QCOMPARE( Text::pathOfUri( "file:///C:/a%20b" ), std::string( "C:\\a b" ) );
#else
      QCOMPARE( Text::fileUri( "/a b" ), std::string( "file:///a%20b" ) );
      QCOMPARE( Text::pathOfUri( "file:///a%20b" ), std::string( "/a b" ) );
#endif
      bool thrown = false;
      try { (void) Text::pathOfUri( "http://a/b" ); } catch( const std::runtime_error& ) { thrown = true; }
      QVERIFY( thrown );
   }

   void timeAndLibraries()   // 1.00.04
   {
      LocalTime t;
      QVERIFY( LocalTime::fromIso8601( "2026-12-27T15:23:00.5-08", t ) );
      QVERIFY( t.moment() == 1798413780 && t.microseconds() == 500000 && t.secondsEastOfUtc() == -28800 );
      QCOMPARE( t.format( "%FT%H:%M:%S.%f%:::z" ), std::string( "2026-12-27T15:23:00.500000-08" ) );
      QVERIFY( !LocalTime::fromIso8601( "yesterday", t ) );
      QVERIFY( !SharedLibrary( "/no/such/thing" ) );
      QVERIFY( !SharedLibrary::error().empty() );
      QVERIFY( !Environment::userRealName().empty() );
   }

   void statusAndFolders()   // 1.00.03
   {
      const std::string sDir = FilePath::makeTemporaryFolder( "cowkit-test-" );
      QVERIFY( FilePath::isFolder( sDir ) );
      QCOMPARE( FilePath::folderOf( sDir ), UserFolders::temporary() );
      const std::string sFile = FilePath::join( sDir, "\xe7\x8c\xab.txt" );   // a Chinese name
      FilePath::Status st;
      QCOMPARE( FilePath::status( sFile, st ), -1 );
      QCOMPARE( errno, ENOENT );
      FilePath::write( sFile, "12345" );
      QCOMPARE( FilePath::status( sFile, st ), 0 );
      QVERIFY( st.size == 5 && st.file && !st.folder && st.ownerMayWrite );
      QCOMPARE( FilePath::setTimes( sFile, 1000000000, 1100000000 ), 0 );
      QCOMPARE( FilePath::status( sFile, st ), 0 );
      QVERIFY( st.written == 1100000000 );
      QCOMPARE( FilePath::status( sDir + FilePath::separator, st ), 0 );
      QVERIFY( st.folder && !st.file );
      QVERIFY( FilePath::mayWrite( sFile ) );
      QVERIFY( FilePath::isSame( sFile, FilePath::join( sDir, ".", "\xe7\x8c\xab.txt" ) ) );
      QVERIFY( !FilePath::isSame( sFile, sDir ) );
      const int fd = FilePath::openDescriptor( sFile, O_RDONLY );
      QVERIFY( fd >= 0 );
      char c = 0;
      QVERIFY( ::read( fd, &c, 1 ) == 1 && c == '1' );
      ::close( fd );
      QCOMPARE( FilePath::openDescriptor( FilePath::join( sDir, "none" ), O_RDONLY ), -1 );
      const std::string sSub = FilePath::join( sDir, "sub" );
      QCOMPARE( FilePath::makeFolder( sSub ), 0 );
      QCOMPARE( FilePath::makeFolder( sSub ), -1 );
      QCOMPARE( errno, EEXIST );
      const std::string sOld = FilePath::currentFolder();
      QCOMPARE( FilePath::setCurrentFolder( sSub ), 0 );
      QVERIFY( FilePath::isSame( FilePath::currentFolder(), sSub ) );
      QCOMPARE( FilePath::setCurrentFolder( sOld ), 0 );
      QCOMPARE( FilePath::withoutRoot( "/a/b" ), std::string( "a/b" ) );
      QCOMPARE( FilePath::withoutRoot( "a/b" ), std::string( "a/b" ) );
      QCOMPARE( FilePath::withoutRoot( "/" ), std::string() );
      FilePath::remove( sFile ); FilePath::remove( sSub );
      QCOMPARE( FilePath::remove( sDir ), 0 );
      QVERIFY( FilePath::isFolder( UserFolders::home() ) );
      QVERIFY( !UserFolders::localData().empty() && !UserFolders::settings().empty() && !UserFolders::everybodysData().empty() );
   }

   void environment()   // 1.00.01
   {
      const std::string cat( "\xe7\x8c\xab" );
      Environment::unset( "COWKIT_TEST_CAT" );
      QVERIFY( !Environment::isSet( "COWKIT_TEST_CAT" ) );
      QCOMPARE( Environment::get( "COWKIT_TEST_CAT", "none" ), std::string( "none" ) );
      Environment::set( "COWKIT_TEST_CAT", cat );
      QVERIFY( Environment::isSet( "COWKIT_TEST_CAT" ) && qEnvironmentVariableIsSet( "COWKIT_TEST_CAT" ) );
      QCOMPARE( Environment::get( "COWKIT_TEST_CAT", "none" ), cat );
      QCOMPARE( qEnvironmentVariable( "COWKIT_TEST_CAT" ).toStdString(), cat );
      Environment::unset( "COWKIT_TEST_CAT" );
      QVERIFY( !Environment::isSet( "COWKIT_TEST_CAT" ) );
   }

   void endNow()
   {
      QProcess p;
      p.start( QCoreApplication::applicationFilePath(), QStringList() << QStringLiteral( "--end-process-now" ) );
      QVERIFY( p.waitForFinished( 30000 ) );
      QCOMPARE( p.exitStatus(), QProcess::NormalExit );
      QCOMPARE( p.exitCode(), 7 );
      QVERIFY( p.readAllStandardOutput().contains( "written before the end" ) );
   }

   void stallIsFound()
   {
      QTemporaryDir dir;
      const QString log = dir.filePath( QString::fromUtf8( "\xe5\x8d\xa1\xe9\xa1\xbf.log" ) );   // a Chinese name
      LatencyProbe::start( log.toStdString(), 150 );
      QTest::qWait( 300 );
      LatencyProbe::note( "busy for 600 ms" );
      std::this_thread::sleep_for( std::chrono::milliseconds( 600 ) );
      QTest::qWait( 300 );
      LatencyProbe::stop();
      QFile f( log );
      QVERIFY( f.open( QIODevice::ReadOnly ) );
      const QByteArray text = f.readAll();
      QVERIFY( text.contains( "LATENCY PROBE on" ) );
      QVERIFY( text.contains( "NOTE" ) );
      QVERIFY( text.contains( "LATENCY SUMMARY: 1 stall(s)" ) );
   }
};

int runSystemPartsTest( int argc, char** argv )
{
   SystemPartsTest t;
   return QTest::qExec( &t, argc, argv );
}

#include "system_parts_test.moc"
