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

// signal_test.cpp -- CowKit 1.00.02: cowkit_originals/signal/Signal_qt.h

#include <QTest>

#include <memory>
#include <stdexcept>
#include <string>

#include "cowkit_originals/signal/Signal_qt.h"

using namespace cowkit::originals;

class SignalTest : public QObject
{
   Q_OBJECT

private Q_SLOTS:

   void orderAndArguments()
   {
      Signal<void ( int, const std::string& )> s;
      std::string got;
      s( 1, "nobody" );
      s.connect( [&got]( int n, const std::string& t ) { got += "a" + std::to_string( n ) + t; } );
      s.connect( [&got]( int n, const std::string& t ) { got += "b" + std::to_string( n ) + t; } );
      s( 2, "x" );
      QCOMPARE( got, std::string( "a2xb2x" ) );
      QCOMPARE( s.size(), std::size_t( 2 ) );
   }

   void disconnectAndBlock()
   {
      Signal<void ()> s;
      int n = 0;
      SignalConnection c = s.connect( [&n]() { ++n; } );
      SignalConnection copy = c;
      s();
      c.block();
      s();
      c.unblock();
      s.block();
      s();
      s.unblock();
      s();
      QCOMPARE( n, 2 );
      QVERIFY( copy.connected() );
      c.disconnect();
      QVERIFY( !c.connected() && !copy.connected() && s.empty() );
      s();
      QCOMPARE( n, 2 );
      SignalConnection none;
      none.disconnect();
      none.block();
      QVERIFY( !none.connected() );
      QVERIFY( !s.connect( std::function<void ()>() ).connected() );   // an empty function: no connection
   }

   void contextGone()
   {
      Signal<void ()> s;
      int n = 0;
      QObject* o = new QObject;
      SignalConnection c = s.connect( o, [&n]() { ++n; } );
      s();
      delete o;
      QVERIFY( !c.connected() );
      s();
      QCOMPARE( n, 1 );
   }

   void answers()
   {
      Signal<int ( int )> last;
      QCOMPARE( last( 5 ), 0 );
      last.connect( []( int a ) { return a + 1; } );
      last.connect( []( int a ) { return a + 2; } );
      QCOMPARE( last( 5 ), 7 );

      int calls = 0;
      Signal<bool (), SignalAnswer::FirstTrue> t;
      QCOMPARE( t(), false );
      t.connect( [&calls]() { ++calls; return false; } );
      QCOMPARE( t(), false );
      t.connect( [&calls]() { ++calls; return true; } );
      t.connect( [&calls]() { ++calls; return false; } );
      calls = 0;
      QCOMPARE( t(), true );
      QCOMPARE( calls, 2 );

      Signal<bool (), SignalAnswer::FirstFalse> f;
      QCOMPARE( f(), true );
      f.connect( []() { return true; } );
      QCOMPARE( f(), true );
      f.connect( []() { return false; } );
      f.connect( []() { return true; } );
      QCOMPARE( f(), false );
   }

   void changesWhileRunning()
   {
      Signal<void ()> s;
      std::string got;
      SignalConnection second;
      s.connect( [&]() {
         got += "1";
         second.disconnect();
         s.connect( [&got]() { got += "n"; } );
      } );
      second = s.connect( [&got]() { got += "2"; } );
      s.connect( [&got]() { got += "3"; } );
      s();
      QCOMPARE( got, std::string( "13" ) );   // the new one from the next time on
      got.clear();
      s();
      QCOMPARE( got, std::string( "13n" ) );
   }

   void signalDeletedWhileRunning()
   {
      Signal<void ()>* s = new Signal<void ()>;
      int n = 0;
      s->connect( [&]() { ++n; delete s; } );
      s->connect( [&]() { ++n; } );
      (*s)();
      QCOMPARE( n, 1 );
   }

   void receiverDeletedWhileRunning()
   {
      Signal<void ()> s;
      int n = 0;
      QObject* o = new QObject;
      s.connect( [&o]() { delete o; o = nullptr; } );
      s.connect( o, [&n]() { ++n; } );
      s();
      QCOMPARE( n, 0 );
   }

   void slotThrows()
   {
      Signal<void ()> s;
      int n = 0;
      SignalConnection c = s.connect( []() { throw std::runtime_error( "x" ); } );
      s.connect( [&n]() { ++n; } );
      bool thrown = false;
      try { s(); } catch ( const std::runtime_error& ) { thrown = true; }
      QVERIFY( thrown );
      c.disconnect();
      s();
      QCOMPARE( n, 1 );
      QCOMPARE( s.size(), std::size_t( 1 ) );
   }

   void receiver()
   {
      struct R : SignalReceiver { int n = 0; };
      Signal<void ()> s;
      QObject sender;
      std::unique_ptr<R> r( new R );
      R* const p = r.get();
      s.connect( r->signalContext(), [p]() { ++p->n; } );
      connect( &sender, &QObject::objectNameChanged, r->signalContext(), [p]() { ++p->n; } );
      s();
      sender.setObjectName( QStringLiteral( "a" ) );
      QCOMPARE( r->n, 2 );
      R copy( *r );
      r.reset();
      s();
      sender.setObjectName( QStringLiteral( "b" ) );
      QCOMPARE( s.size(), std::size_t( 0 ) );
      QCOMPARE( copy.n, 2 );   // the copy has no connections
   }
};

int runSignalTest( int argc, char** argv )
{
   SignalTest t;
   return QTest::qExec( &t, argc, argv );
}

#include "signal_test.moc"
