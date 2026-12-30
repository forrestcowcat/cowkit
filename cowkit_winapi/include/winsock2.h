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
// Windows' names over Linux's own sockets (CowKit 0.38.08).  recv, send, connect, select ... are the system's.
#pragma once
#include "windows.h"
#ifdef _WIN32 // CowKit 0.39.15: Windows has its own; YOURS only passes its sockets on (winx/)
using SOCKET = uintptr_t;
#else
#include <arpa/inet.h>
#include <cerrno>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
using SOCKET = int;
#define INVALID_SOCKET (-1)
#define SOCKET_ERROR (-1)
#define SD_RECEIVE SHUT_RD
#define SD_SEND SHUT_WR
#define SD_BOTH SHUT_RDWR
#define closesocket ::close
#ifndef FIONREAD   // <sys/ioctl.h>'s; that header has names of terminals in it
#define FIONREAD 0x541B
#endif
int ioctlsocket(int, long, unsigned long *); // its header has names of terminals in it, NCC ...
#define WSAEWOULDBLOCK EWOULDBLOCK
#define WSAEINPROGRESS EINPROGRESS
#define WSAECONNRESET ECONNRESET
#define WSAECONNREFUSED ECONNREFUSED
#define WSAETIMEDOUT ETIMEDOUT
#define WSAEINTR EINTR
#define FD_READ 1
#define FD_WRITE 2
#define FD_ACCEPT 8
#define FD_CONNECT 16
#define FD_CLOSE 32
#define WSAGETSELECTEVENT(l) LOWORD(l)
#define WSAGETSELECTERROR(l) HIWORD(l)
struct WSADATA {
    WORD wVersion, wHighVersion;
    unsigned short iMaxSockets, iMaxUdpDg;
    char *lpVendorInfo;
    char szDescription[257], szSystemStatus[129];
};
int WSAStartup(WORD, WSADATA *);
int WSACleanup();
int WSAGetLastError();
void WSASetLastError(int);
int WSAAsyncSelect(SOCKET, HWND, UINT, long);
// ---- CowKit 0.39.10
#define FD_READ_BIT 0
#define FD_WRITE_BIT 1
#define FD_OOB_BIT 2
#define FD_ACCEPT_BIT 3
#define FD_CONNECT_BIT 4
#define FD_CLOSE_BIT 5
#define FD_MAX_EVENTS 10
using WSAEVENT = HANDLE;
#define WSA_INVALID_EVENT ((WSAEVENT) nullptr)
struct WSANETWORKEVENTS {
    long lNetworkEvents;
    int iErrorCode[FD_MAX_EVENTS];
};
WSAEVENT WSACreateEvent();
BOOL WSACloseEvent(WSAEVENT);
BOOL WSASetEvent(WSAEVENT);
BOOL WSAResetEvent(WSAEVENT);
int WSAEventSelect(SOCKET, WSAEVENT, long);
int WSAEnumNetworkEvents(SOCKET, WSAEVENT, WSANETWORKEVENTS *);
#endif
