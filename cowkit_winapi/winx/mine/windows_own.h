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
// windows_own.h: put in front (cl /FI, gcc -include) of a file that opens windows of Windows' own in a program where YOURS has the
// names (CowKit 0.39.16, requested by Forrest Cowcat, tier 5c).  CreateWindowExW is YOURS' there, an X window; MINE, which shows the X
// windows on Windows' desktop, asks Windows itself.  The names are those of user32 and gdi32 that MINE and Win32RHI use and YOURS defines.
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
namespace cowkit_own {
inline FARPROC find(const char *name) {
    for (int k = 0; k < 2; ++k)
        if (auto m = GetModuleHandleW(k ? L"gdi32.dll" : L"user32.dll"))
            if (auto f = GetProcAddress(m, name))
                return f;
    return nullptr;
}
} // namespace cowkit_own
// Pointers with names of their own, so that ::CreateWindowExW( ... ) and wc.lpfnWndProc = DefWindowProcW mean them too
#define COWKIT_OWN(f) inline const auto cowkitOwn_##f = reinterpret_cast<decltype(&::f)>(reinterpret_cast<void *>(cowkit_own::find(#f)));
COWKIT_OWN(AdjustWindowRectEx)
COWKIT_OWN(BeginPaint)
COWKIT_OWN(ClientToScreen)
COWKIT_OWN(CreateWindowExW)
COWKIT_OWN(DefWindowProcW)
COWKIT_OWN(DestroyWindow)
COWKIT_OWN(DispatchMessageW)
COWKIT_OWN(EndPaint)
COWKIT_OWN(GetAncestor)
COWKIT_OWN(GetCapture)
COWKIT_OWN(GetClassInfoW)
COWKIT_OWN(GetClientRect)
COWKIT_OWN(GetCursorPos)
COWKIT_OWN(GetDC)
COWKIT_OWN(GetForegroundWindow)
COWKIT_OWN(GetKeyState)
COWKIT_OWN(GetKeyboardState)
COWKIT_OWN(GetSystemMetrics)
COWKIT_OWN(GetWindow)
COWKIT_OWN(GetWindowLongPtrW)
COWKIT_OWN(GetWindowRect)
COWKIT_OWN(IntersectRect)
COWKIT_OWN(InvalidateRect)
COWKIT_OWN(IsIconic)
COWKIT_OWN(IsWindow)
COWKIT_OWN(IsWindowVisible)
COWKIT_OWN(KillTimer)
COWKIT_OWN(MessageBeep)
COWKIT_OWN(MonitorFromWindow)
COWKIT_OWN(OffsetRect)
COWKIT_OWN(OpenClipboard)
COWKIT_OWN(PeekMessageW)
COWKIT_OWN(PostMessageW)
COWKIT_OWN(PostQuitMessage)
COWKIT_OWN(RegisterClassExW)
COWKIT_OWN(RegisterClassW)
COWKIT_OWN(RegisterWindowMessageW)
COWKIT_OWN(ReleaseCapture)
COWKIT_OWN(ReleaseDC)
COWKIT_OWN(ScreenToClient)
COWKIT_OWN(SendMessageW)
COWKIT_OWN(SetCapture)
COWKIT_OWN(SetCursor)
COWKIT_OWN(SetFocus)
COWKIT_OWN(SetForegroundWindow)
COWKIT_OWN(SetTimer)
COWKIT_OWN(SetWindowLongPtrW)
COWKIT_OWN(SetWindowPos)
COWKIT_OWN(SetWindowTextW)
COWKIT_OWN(ShowWindow)
COWKIT_OWN(SystemParametersInfoW)
COWKIT_OWN(TrackMouseEvent)
COWKIT_OWN(TranslateMessage)
COWKIT_OWN(UnionRect)
COWKIT_OWN(WindowFromPoint)
COWKIT_OWN(UnregisterClassW)
COWKIT_OWN(GetMonitorInfoW)
COWKIT_OWN(MonitorFromPoint)
COWKIT_OWN(IsZoomed)
COWKIT_OWN(IsClipboardFormatAvailable)
#undef COWKIT_OWN
#define AdjustWindowRectEx cowkitOwn_AdjustWindowRectEx
#define BeginPaint cowkitOwn_BeginPaint
#define ClientToScreen cowkitOwn_ClientToScreen
#define CreateWindowExW cowkitOwn_CreateWindowExW
#define DefWindowProcW cowkitOwn_DefWindowProcW
#define DestroyWindow cowkitOwn_DestroyWindow
#define DispatchMessageW cowkitOwn_DispatchMessageW
#define EndPaint cowkitOwn_EndPaint
#define GetAncestor cowkitOwn_GetAncestor
#define GetCapture cowkitOwn_GetCapture
#define GetClassInfoW cowkitOwn_GetClassInfoW
#define GetClientRect cowkitOwn_GetClientRect
#define GetCursorPos cowkitOwn_GetCursorPos
#define GetDC cowkitOwn_GetDC
#define GetForegroundWindow cowkitOwn_GetForegroundWindow
#define GetKeyState cowkitOwn_GetKeyState
#define GetKeyboardState cowkitOwn_GetKeyboardState
#define GetSystemMetrics cowkitOwn_GetSystemMetrics
#define GetWindow cowkitOwn_GetWindow
#define GetWindowLongPtrW cowkitOwn_GetWindowLongPtrW
#define GetWindowRect cowkitOwn_GetWindowRect
#define IntersectRect cowkitOwn_IntersectRect
#define InvalidateRect cowkitOwn_InvalidateRect
#define IsIconic cowkitOwn_IsIconic
#define IsWindow cowkitOwn_IsWindow
#define IsWindowVisible cowkitOwn_IsWindowVisible
#define KillTimer cowkitOwn_KillTimer
#define MessageBeep cowkitOwn_MessageBeep
#define MonitorFromWindow cowkitOwn_MonitorFromWindow
#define OffsetRect cowkitOwn_OffsetRect
#define OpenClipboard cowkitOwn_OpenClipboard
#define PeekMessageW cowkitOwn_PeekMessageW
#define PostMessageW cowkitOwn_PostMessageW
#define PostQuitMessage cowkitOwn_PostQuitMessage
#define RegisterClassExW cowkitOwn_RegisterClassExW
#define RegisterClassW cowkitOwn_RegisterClassW
#define RegisterWindowMessageW cowkitOwn_RegisterWindowMessageW
#define ReleaseCapture cowkitOwn_ReleaseCapture
#define ReleaseDC cowkitOwn_ReleaseDC
#define ScreenToClient cowkitOwn_ScreenToClient
#define SendMessageW cowkitOwn_SendMessageW
#define SetCapture cowkitOwn_SetCapture
#define SetCursor cowkitOwn_SetCursor
#define SetFocus cowkitOwn_SetFocus
#define SetForegroundWindow cowkitOwn_SetForegroundWindow
#define SetTimer cowkitOwn_SetTimer
#define SetWindowLongPtrW cowkitOwn_SetWindowLongPtrW
#define SetWindowPos cowkitOwn_SetWindowPos
#define SetWindowTextW cowkitOwn_SetWindowTextW
#define ShowWindow cowkitOwn_ShowWindow
#define SystemParametersInfoW cowkitOwn_SystemParametersInfoW
#define TrackMouseEvent cowkitOwn_TrackMouseEvent
#define TranslateMessage cowkitOwn_TranslateMessage
#define UnionRect cowkitOwn_UnionRect
#define WindowFromPoint cowkitOwn_WindowFromPoint
#define UnregisterClassW cowkitOwn_UnregisterClassW
#define GetMonitorInfoW cowkitOwn_GetMonitorInfoW
#define MonitorFromPoint cowkitOwn_MonitorFromPoint
#define IsZoomed cowkitOwn_IsZoomed
#define IsClipboardFormatAvailable cowkitOwn_IsClipboardFormatAvailable
