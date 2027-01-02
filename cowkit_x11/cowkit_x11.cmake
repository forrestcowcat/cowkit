# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
# cowkit_x11.cmake -- CowKit 0.37.4 (requested by Forrest Cowcat): CowKit's own build of cowkit_x11,
# included by CowKit's CMakeLists.txt when COWKIT_X11 is ON.  Until 0.37.3 the program using it (the
# Consed 29 Motif tree, qt3b_m5_03 / m5_04) built these files with its own CMake; the targets, files,
# defines and flags here are the ones it used, moved, not changed.
#
#   COWKIT_X11_LIBX11_DIR  a libX11 tree laid out as VcXsrv's / the Consed Motif tree's third_party/x11
#                          (include/, generated/, libX11/src/, libX11/modules/).  Required: cowkit_x11
#                          compiles 130 of its files as they are (libx11_reused.cmake) and uses its
#                          headers (Xlibint.h ...).  In CowKit's packages that tree is not included;
#                          a program brings its own (Consed: third_party/x11; later: not_cowkit).
#   [patched] 0.39.29, requested by Forrest Cowcat (2027-01-01: "任何一步 混接都可以"): the backend is three parts, each with its switch:
#     windows     COWKIT_X11_WINDOWS = QT | WIN32          (the older name COWKIT_X11_BACKEND still works)
#     drawing     COWKIT_X11_DRAW = QPAINTER | GDI | GDI_QPAINTER   (the older name COWKIT_X11_WIN32_DRAW still works)
#     presenting  what is built: COWKIT_X11_RHI (Qt's QRhi), COWKIT_X11_WIN32RHI (CowKit's Win32RHI); QPainter / GDI always.
#                 Which one runs is asked at run time: COWKIT_X11_PRESENT = qt | win32rhi | auto, COWKIT_X11_RHI = <api> | off
#     What goes with what (Windows, and Cygwin where the Qt has Windows' own windows; elsewhere only QT / QPAINTER / Qt):
#       windows  drawing        presenting
#       QT       QPAINTER       QPainter, QRhi, Win32RHI (0.39.29: qt/win32present_qt.cpp; QWINDOW windows)
#       QT       GDI            QPainter, QRhi, Win32RHI (0.39.30: qt/backend_qt.cpp asks the drawing part for the pixels)
#       QT       GDI_QPAINTER   the same
#       WIN32    GDI            GDI, Win32RHI                    (no Qt: MineW)
#       WIN32    GDI_QPAINTER   GDI, Win32RHI                    (Qt Gui linked for QPainter, no Qt window)
#       WIN32    QPAINTER       GDI, Win32RHI                    (the same)
#       WIN32    any            + QRhi with COWKIT_X11_WIN32_QRHI=ON (0.39.34: qt/qrhi_on_hwnd_qt.cpp; the HWND as a foreign
#                               QWindow; Qt Gui is linked then, with GDI drawing too; used when asked for: COWKIT_X11_PRESENT=qt)
#   COWKIT_X11_BACKEND     the window half (core/backend_draw.h):
#                          QT    (tier 3b) Qt 6 windows (qt/backend_qt.cpp) + QPainter into QImages (qt/draw_qt.cpp)
#                          (0.39.23: WIN32 with Cygwin too, drawing GDI)
#                          WIN32 (tier 3a, [patched] 0.37.11 (tier 3a-M1), requested by Forrest Cowcat) Win32 windows
#                                (win32/backend_win32.cpp).  Drawing, for now (3a's stepping stone): QPainter
#                                (qt/draw_qt.cpp, so Qt Gui is still linked, but no QWindow is made); GDI
#                                (no Qt at all) comes piece by piece, Win32RHI after it.
#   COWKIT_X11_WIN32_DRAW  WIN32 backend's drawing half ([patched] 0.37.12 (tier 3a-M2), requested by Forrest Cowcat;
#                          [patched] 0.37.13, requested by Forrest Cowcat: the mixed value renamed GDI_QPAINTER, so plain GDI
#                          means what 3a is -- GDI alone, no Qt -- and is only offered when every piece is GDI's):
#                          GDI_QPAINTER (default): surfaces are DIB sections, drawn by GDI where win32/draw_gdi.cpp
#                                can already (fills, thin lines, copies, images), by QPainter on the same
#                                pixels where not yet (qt/draw_bridge_qt.cpp; COWKIT_X11_GDI_CHECK=1 compares
#                                each GDI call with QPainter's at run time)
#                          QPAINTER: QPainter only (3a-M1, for comparison)
#                          GDI: GDI only, no Qt ([patched] 0.37.17 (tier 3a-M6), requested by Forrest Cowcat:
#                                real now -- text is core's, so every call a backend gets is GDI's;
#                                win32/draw_gdi_only.cpp; Qt is not looked for and not linked)
#   COWKIT_X11_RHI         QT backend: build the QRhi presenter too (0.37.7, 3b-M6: ON by default).  The
#                          QPainter presenter is always built; with this the program presents through
#                          QRhi first and falls back to QPainter (qt/rhipresent_qt.h; environment
#                          variable COWKIT_X11_RHI=off|d3d11|d3d12|vulkan|opengl|metal at run time).
#                          Needs Qt 6.6+ (QRhi public) and Qt's GuiPrivate target.
#   COWKIT_X11_WIN32RHI    WIN32 backend ([patched] 0.37.18 (tier 3a-R2), requested by Forrest Cowcat): build CowKit's Win32RHI
#                          (win32rhi/, no Qt) and present the windows through it -- Direct3D 11, Direct3D 12, OpenGL, Direct3D 9 in order; GDI
#                          (StretchDIBits) shows them when it cannot start or stops working.  ON by default.
#                          Chosen at run time like COWKIT_X11_RHI on the Qt backend: COWKIT_X11_RHI=off|d3d11|d3d12|opengl|d3d9|vulkan|gles, the
#                          saved choice (Graphics API menu), else automatic.  d3d11.dll and d3dcompiler_47.dll are
#                          looked up at run time: the program imports nothing new.
#   COWKIT_X11_QT_WINDOWS  QT backend ([patched] 0.37.42.00, requested by Forrest Cowcat): a top-level X window is a
#                          QWINDOW (the default; qt/backend_qt.cpp) or a WIDGET (a QWidget; qt/backend_widget_qt.cpp),
#                          which needs Qt Widgets and is for Android, with cowkit_originals/android's desktop around it.
#   COWKIT_X11_TESTS       x3btest and xdifftest (cowkit_x11/tests) as programs and ctest tests.
#   COWKIT_X11_DATA_DIR    optional: a folder with Xlib's locale/ and XKeysymDB, copied next to the
#                          test programs (Consed copies its own; set it when CowKit is built alone).
#
# Targets:
#   cowkit_x11       STATIC: the 132 reused libX11 files + cowkit_x11 (core/ with the fonts, Xlib/, qt/ or win32/) --
#                    the program's libX11 (link it where X11 was linked)
#   cowkit_x11_xext  STATIC: Xext/XShape.cpp, the only part of libXext Motif uses (no SHAPE)
#   cowkit_x11_header_check: the header rule (check_headers.cmake), run at every build
#   x3btest, xdifftest (COWKIT_X11_TESTS): written to the top build folder

set(COWKIT_X11_LIBX11_DIR "" CACHE PATH
    "cowkit_x11: a libX11 tree (include/, generated/, libX11/src/, libX11/modules/), e.g. the Consed Motif tree's third_party/x11")
set(COWKIT_X11_BACKEND "QT" CACHE STRING "cowkit_x11's window half: QT (tier 3b) or WIN32 (tier 3a, Windows only)")
set_property(CACHE COWKIT_X11_BACKEND PROPERTY STRINGS QT WIN32)
set(COWKIT_X11_WIN32_DRAW "GDI_QPAINTER" CACHE STRING "cowkit_x11 WIN32 backend's drawing: GDI_QPAINTER (GDI, checked against QPainter on request), QPAINTER, GDI (no Qt, 0.37.17)")
set_property(CACHE COWKIT_X11_WIN32_DRAW PROPERTY STRINGS GDI_QPAINTER QPAINTER GDI)
# [patched] 0.39.29, requested by Forrest Cowcat: the three parts' own names.  Empty: the older variable decides, as before.
set(COWKIT_X11_WINDOWS "" CACHE STRING "cowkit_x11's window part: QT or WIN32 (empty: COWKIT_X11_BACKEND)")
set_property(CACHE COWKIT_X11_WINDOWS PROPERTY STRINGS "" QT WIN32)
set(COWKIT_X11_DRAW "" CACHE STRING "cowkit_x11's drawing part: QPAINTER, GDI or GDI_QPAINTER (empty: QPAINTER with QT windows, COWKIT_X11_WIN32_DRAW with WIN32 windows)")
set_property(CACHE COWKIT_X11_DRAW PROPERTY STRINGS "" QPAINTER GDI GDI_QPAINTER)
set(_ckx_qt_draw "")
if(NOT COWKIT_X11_WINDOWS STREQUAL "")
  set(COWKIT_X11_BACKEND "${COWKIT_X11_WINDOWS}")
endif()
if(NOT COWKIT_X11_DRAW STREQUAL "")
  if(COWKIT_X11_BACKEND STREQUAL "WIN32")
    set(COWKIT_X11_WIN32_DRAW "${COWKIT_X11_DRAW}")
  elseif(COWKIT_X11_DRAW STREQUAL "GDI" OR COWKIT_X11_DRAW STREQUAL "GDI_QPAINTER")
    # [patched] 0.39.30, requested by Forrest Cowcat: Qt windows with GDI drawing, where there is a GDI
    if(NOT WIN32 AND NOT CYGWIN)
      message(FATAL_ERROR "cowkit_x11: COWKIT_X11_DRAW=${COWKIT_X11_DRAW}: GDI is Windows' (and Cygwin's); QPAINTER here")
    endif()
    if(NOT COWKIT_X11_QT_WINDOWS STREQUAL "QWINDOW")
      message(FATAL_ERROR "cowkit_x11: COWKIT_X11_DRAW=${COWKIT_X11_DRAW} with QWidget windows: NOT PORTED YET (QWINDOW windows)")
    endif()
    set(_ckx_qt_draw "${COWKIT_X11_DRAW}")
  elseif(NOT COWKIT_X11_DRAW STREQUAL "QPAINTER")
    message(FATAL_ERROR "cowkit_x11: COWKIT_X11_DRAW=${COWKIT_X11_DRAW}: QPAINTER, GDI or GDI_QPAINTER")
  endif()
endif()
option(COWKIT_X11_RHI "cowkit_x11 (QT backend): build the QRhi presenter (used first when it works; QPainter always built)" ON)
# [patched] 0.37.18 (tier 3a-R2), requested by Forrest Cowcat
option(COWKIT_X11_WIN32_QRHI "cowkit_x11 (WIN32 backend): build Qt's QRhi presenter for the Win32 windows too (needs Qt; used with COWKIT_X11_PRESENT=qt)" OFF)
set(_ckx_win32_qrhi OFF)
option(COWKIT_X11_WIN32RHI "cowkit_x11 (WIN32 backend): present through CowKit's Win32RHI (Direct3D 11 / 12 / OpenGL / 9) when it works; GDI always built" ON)
option(COWKIT_X11_TESTS "cowkit_x11: build x3btest and xdifftest and add them to ctest" ${PROJECT_IS_TOP_LEVEL})
set(COWKIT_X11_QT_WINDOWS "QWINDOW" CACHE STRING "cowkit_x11's QT backend: a top-level X window is a QWINDOW or a WIDGET (QWidget)")
set_property(CACHE COWKIT_X11_QT_WINDOWS PROPERTY STRINGS QWINDOW WIDGET)
set(COWKIT_X11_DATA_DIR "" CACHE PATH "cowkit_x11 tests: a folder with Xlib's locale/ and XKeysymDB to copy next to them (optional)")
# Only for trying the build somewhere the libX11 tree lacks a file (e.g. config.h on Linux): extra
# include folders and sources for the X side.  Empty on Windows.
set(COWKIT_X11_EXTRA_INCLUDE_DIRS "" CACHE STRING "cowkit_x11: extra include folders for the X side (normally empty)")
set(COWKIT_X11_EXTRA_SOURCES "" CACHE STRING "cowkit_x11: extra sources for the library (normally empty)")
set(COWKIT_X11_TEST_LINK_OPTIONS "" CACHE STRING "cowkit_x11 tests: extra link options (normally empty)")
set(COWKIT_X11_EXCLUDE_SOURCES "" CACHE STRING "cowkit_x11: reused libX11 files to leave out, relative to COWKIT_X11_LIBX11_DIR (normally empty)")

set(_ckx_dir ${CMAKE_CURRENT_LIST_DIR})
# [patched] 0.39.27, requested by Forrest Cowcat: for a Motif program's own sources: its widgets as JSON (CowkitX11SaveWidgets).
# It needs the program's Xt and Motif headers, so it is not in the cowkit_x11 library.
set(COWKIT_X11_XM_WIDGETS_SOURCE ${CMAKE_CURRENT_LIST_DIR}/xm/widgets_xm.cpp CACHE INTERNAL "cowkit_x11: the source a Motif program adds for CowkitX11SaveWidgets")
set(_ckx_l ${COWKIT_X11_LIBX11_DIR})

if(COWKIT_X11_BACKEND STREQUAL "WIN32")
  # ([patched] 0.37.11 (tier 3a-M1), requested by Forrest Cowcat)
  # [patched] 0.39.23, requested by Forrest Cowcat (2026-12-31 "Cygwin 编 MINE  那就再补一条腿吧 走windows那套"): Cygwin too.  A Cygwin
  # program is a Unix program (CMake: UNIX, not WIN32; no _WIN32) that may call Windows as well: the X side is built as on Linux,
  # with Cygwin's C library; the windows, GDI and Win32RHI as on Windows.  GDI only: no Qt
  if(NOT WIN32 AND NOT CYGWIN)
    message(FATAL_ERROR "cowkit_x11: COWKIT_X11_BACKEND=WIN32 is Windows only (use QT here)")
  endif()
  if(CYGWIN AND NOT COWKIT_X11_WIN32_DRAW STREQUAL "GDI")
    message(FATAL_ERROR "cowkit_x11: on Cygwin COWKIT_X11_WIN32_DRAW=GDI only")
  endif()
  # [patched] 0.37.17 (tier 3a-M6), requested by Forrest Cowcat: GDI is real (no Qt)
  if(NOT COWKIT_X11_WIN32_DRAW STREQUAL "GDI" AND NOT COWKIT_X11_WIN32_DRAW STREQUAL "QPAINTER" AND
     NOT COWKIT_X11_WIN32_DRAW STREQUAL "GDI_QPAINTER")
    message(FATAL_ERROR "cowkit_x11: COWKIT_X11_WIN32_DRAW=${COWKIT_X11_WIN32_DRAW}: GDI, GDI_QPAINTER or QPAINTER")
  endif()
  # [patched] 0.39.34, requested by Forrest Cowcat: the last place of the table above.  Its own switch, OFF: MineW stays without Qt
  if(COWKIT_X11_WIN32_QRHI)
    if(NOT COWKIT_X11_WIN32RHI)
      message(FATAL_ERROR "cowkit_x11: COWKIT_X11_WIN32_QRHI needs COWKIT_X11_WIN32RHI=ON (its presenters stand behind win32rhi.h's Presenter)")
    endif()
    set(_ckx_win32_qrhi ON)
    set(COWKIT_X11_RHI ON)    # the QRhi's headers, shaders and libraries, found below as for Qt windows
  elseif(COWKIT_X11_RHI)
    message(STATUS "cowkit_x11: COWKIT_X11_RHI (QRhi) is for the QT backend; off with WIN32 (its GPU path is COWKIT_X11_WIN32RHI; "
                   "QRhi on Win32 windows: COWKIT_X11_WIN32_QRHI=ON)")   # 0.37.23: was "Win32RHI comes later"
    set(COWKIT_X11_RHI OFF)
  endif()
elseif(NOT COWKIT_X11_BACKEND STREQUAL "QT")
  message(FATAL_ERROR "cowkit_x11: COWKIT_X11_BACKEND=${COWKIT_X11_BACKEND}: QT or WIN32")
endif()
# [patched] 0.37.17: Qt only where something uses it (not with WIN32 + GDI: tier 3a itself)
if(COWKIT_X11_BACKEND STREQUAL "WIN32" AND COWKIT_X11_WIN32_DRAW STREQUAL "GDI" AND NOT _ckx_win32_qrhi)
  set(_ckx_qt OFF)
else()
  set(_ckx_qt ON)
endif()
# [patched] 0.39.19, requested by Forrest Cowcat ("那你把mine加上qt5 的支持吧"): the QT backend with Qt 5.15 too (COWKIT_QT_MAJOR=5),
# shown by QPainter (Qt 5's QRhi is not public).  One program has one Qt: 5 or 6.
if(NOT COWKIT_QT_MAJOR)
  set(COWKIT_QT_MAJOR 6)
endif()
if(_ckx_qt AND NOT COWKIT_QT_MAJOR MATCHES "^[56]$")
  message(FATAL_ERROR "cowkit_x11: COWKIT_QT_MAJOR=${COWKIT_QT_MAJOR}: the QT backend stands on Qt 5 (5.15) or 6")
endif()
set(_ckx_Q Qt${COWKIT_QT_MAJOR})
set(_ckx_qtmin)
if(COWKIT_QT_MAJOR EQUAL 5)
  set(_ckx_qtmin 5.15)
endif()
if(NOT _ckx_l OR NOT EXISTS "${_ckx_l}/include/X11/Xlibint.h" OR NOT EXISTS "${_ckx_l}/libX11/src/Context.c")
  message(FATAL_ERROR "cowkit_x11: COWKIT_X11_LIBX11_DIR must be a libX11 tree with include/X11/Xlibint.h and "
                      "libX11/src/Context.c (e.g. -DCOWKIT_X11_LIBX11_DIR=G:/dev/consed29_motif_qt3b_m5_05/third_party/x11); "
                      "now: \"${_ckx_l}\"")
endif()
if(_ckx_qt)
  find_package(${_ckx_Q} ${_ckx_qtmin} REQUIRED COMPONENTS Gui)
endif()
# [patched] 0.37.42.00: QWidgets need Qt Widgets
if(NOT COWKIT_X11_QT_WINDOWS STREQUAL "QWINDOW" AND NOT COWKIT_X11_QT_WINDOWS STREQUAL "WIDGET")
  message(FATAL_ERROR "cowkit_x11: COWKIT_X11_QT_WINDOWS=${COWKIT_X11_QT_WINDOWS}: QWINDOW or WIDGET")
endif()
if(COWKIT_X11_QT_WINDOWS STREQUAL "WIDGET" AND NOT COWKIT_X11_BACKEND STREQUAL "QT")
  message(FATAL_ERROR "cowkit_x11: COWKIT_X11_QT_WINDOWS=WIDGET is for COWKIT_X11_BACKEND=QT")
endif()
set(_ckx_qtlib ${_ckx_Q}::Gui)
if(COWKIT_X11_QT_WINDOWS STREQUAL "WIDGET")
  find_package(${_ckx_Q} ${_ckx_qtmin} REQUIRED COMPONENTS Widgets)
  set(_ckx_qtlib ${_ckx_Q}::Widgets)
endif()
set(_ckx_rhi_link)
if(COWKIT_X11_RHI AND _ckx_qt AND COWKIT_QT_MAJOR EQUAL 5)
  # Qt 5.15's QRhi: made public by not_cowkit's apply_qrhi_public.py (QtGui/qrhi.h), else the private one, when its headers are there
  # (Ubuntu: qtbase5-private-dev).  QWidgets cannot be shown through it (Qt 6.4+ can).
  set(_ckx_rhi5)
  foreach(_d ${Qt5Gui_INCLUDE_DIRS})
    if(EXISTS "${_d}/qrhi.h")
      set(_ckx_rhi5 "public: ${_d}/qrhi.h")
      file(STRINGS "${_d}/qrhi.h" _ckx_hdr5 REGEX "HDRExtendedSrgbLinear")
    endif()
  endforeach()
  if(NOT _ckx_rhi5)
    foreach(_d ${Qt5Gui_PRIVATE_INCLUDE_DIRS})
      if(EXISTS "${_d}/QtGui/private/qrhi_p.h")
        set(_ckx_rhi5 "private: ${_d}")
      endif()
    endforeach()
  endif()
  if(NOT _ckx_rhi5 OR COWKIT_X11_QT_WINDOWS STREQUAL "WIDGET")
    message(STATUS "cowkit_x11: Qt ${Qt5Gui_VERSION}: QPainter only (COWKIT_X11_RHI needs QWINDOW windows and QRhi's headers: not_cowkit's "
                   "patched Qt 5.15.2, or qtbase5-private-dev)")
    set(COWKIT_X11_RHI OFF CACHE BOOL "" FORCE)
  else()
    message(STATUS "cowkit_x11: Qt ${Qt5Gui_VERSION}'s QRhi, ${_ckx_rhi5}")
  endif()
elseif(COWKIT_X11_RHI)
  set(_ckx_rhi_link Qt6::GuiPrivate)
  # QRhi is public since Qt 6.6, through the GuiPrivate target (a package of its own since Qt 6.9)
  find_package(Qt6 QUIET COMPONENTS GuiPrivate)
  if(Qt6Gui_VERSION VERSION_LESS 6.6 OR NOT TARGET Qt6::GuiPrivate)
    message(STATUS "cowkit_x11: COWKIT_X11_RHI needs Qt 6.6+ and Qt6::GuiPrivate (Qt ${Qt6Gui_VERSION}): QPainter only")
    set(COWKIT_X11_RHI OFF CACHE BOOL "" FORCE)
  endif()
endif()

include(${_ckx_dir}/libx11_reused.cmake)
foreach(_x ${COWKIT_X11_EXCLUDE_SOURCES})
  list(REMOVE_ITEM COWKIT_X11_LIBX11_CORE ${_x})
  list(REMOVE_ITEM COWKIT_X11_LIBX11_XIM ${_x})
  list(REMOVE_ITEM COWKIT_X11_LIBX11_OTHER ${_x})
endforeach()
# [patched] 0.37.42.00, requested by Forrest Cowcat (Consed's Motif GUI on Linux and Android): imTrans.c in that tree is
# Windows' own; until now a Linux build had to leave it out by hand (COWKIT_X11_EXCLUDE_SOURCES, _EXTRA_SOURCES)
if(NOT WIN32)
  list(REMOVE_ITEM COWKIT_X11_LIBX11_XIM libX11/modules/im/ximcp/imTrans.c)
  # and Xtrans itself, which only imTrans.c called (Clang: "incompatible function pointer types" in its table there)
  list(REMOVE_ITEM COWKIT_X11_LIBX11_OTHER libX11/src/xlibi18n/xim_trans.c)
  list(REMOVE_ITEM COWKIT_X11_LIBX11_XIM libX11/src/xlibi18n/xim_trans.c)
  list(REMOVE_ITEM COWKIT_X11_LIBX11_CORE libX11/src/xlibi18n/xim_trans.c)
  list(APPEND COWKIT_X11_EXTRA_SOURCES ${_ckx_dir}/unix/imTrans_none.c)
endif()
list(TRANSFORM COWKIT_X11_LIBX11_CORE  PREPEND ${_ckx_l}/)
list(TRANSFORM COWKIT_X11_LIBX11_XIM   PREPEND ${_ckx_l}/)
list(TRANSFORM COWKIT_X11_LIBX11_OTHER PREPEND ${_ckx_l}/)

# The defines libX11's files are built with.  Windows: the ones VcXsrv's makefiles use for its X
# client libraries (as the Consed Motif tree, which keeps the same list for Xt, Xmu, Xpm, Motif).
# __i386__ also on x64, as VcXsrv does (it only switches old Unix branches in Xosdefs.h / Xos_r.h;
# LONG64 stays off, right for 64-bit Windows where long is 32 bits).
if(MINGW)
  # [patched] 0.37.35.03, requested by Forrest Cowcat (found while porting XEphem): MinGW-w64 defines
  # its own compiler names (__i386__ and _WIN32_WINNT=0x0501 break its winnt.h), its winsock has timeval
  # [patched] CowKit 0.37.39.00 (the XEphem line joins the trunk): without mode_t=int.  The trunk's prelude (0.37.37.00)
  # takes MinGW-w64's own <sys/types.h> first, which has a mode_t of its own; "typedef _mode_t int;" does not compile.
  # (0.37.35.03 could keep it: its prelude's sys/types.h was the MSVC one.)
  set(COWKIT_X11_LIBX11_DEFINES
      WIN32 WINDOWS _POSIX_ X_NOT_POSIX FAKEIT HAVE_CONFIG_H _BSD_SOURCE XKB)
  set(_ckx_xside_defines "WIN32;XKB;X11_STATIC_LIB")
elseif(WIN32)
  set(COWKIT_X11_LIBX11_DEFINES
      WIN32 _WIN32 _WINDOWS WINDOWS _MBCS __MINGW32__ _POSIX_ X_NOT_POSIX
      _TIMEVAL_DEFINED mode_t=int __STDC__ FAKEIT HAVE_CONFIG_H _BSD_SOURCE
      _WIN32_WINNT=0x0501 XKB __i386__)
  set(_ckx_xside_defines "WIN32;XKB;mode_t=int;X11_STATIC_LIB")
else()
  set(COWKIT_X11_LIBX11_DEFINES HAVE_CONFIG_H XKB _DEFAULT_SOURCE _GNU_SOURCE)
  set(_ckx_xside_defines "XKB;X11_STATIC_LIB;_DEFAULT_SOURCE;_GNU_SOURCE")
endif()

if(MSVC)
  set(_ckx_own_options /W4 /utf-8 /D_CRT_SECURE_NO_WARNINGS)      # cowkit_x11's own files; 0.37.35.18: C4996 on getenv, sscanf
  # libX11's files: warnings shown, nothing disabled.  CowKit 0.37.28 (Consed 29.4.0.08), requested by Forrest Cowcat:
  # cowkit_c_names.h forced in -- the names MSVC wants for libX11's strcpy / sprintf / sscanf / getenv ... (C4996 fixed,
  # not hidden; libX11's files unchanged); its getenv / strerror are the prelude's, which cowkit_x11 links
  set(_ckx_libx11_options /W3 /utf-8 "/FI${CMAKE_CURRENT_LIST_DIR}/../cowkit_posix/prelude/include/cowkit_c_names.h")
else()
  set(_ckx_own_options -Wall -Wextra)
  # [patched] 0.37.23.01 (xephem): -fno-strict-aliasing, as X.Org builds libX11 (XORG_CWARNFLAGS): Motif 2.3.8 built
  # the same way with GCC -O2 broke in XmString.c without it (multi-line XmStringCreateLtoR crashed)
  set(_ckx_libx11_options -Wall -fno-strict-aliasing)
endif()

# --- cowkit_x11's own files (object library, then put into cowkit_x11 with libX11's) ---
# core/  its state: windows, events, drawing state, atoms and properties, fonts, colours, keyboard
# Xlib/  one file for each libX11 file it replaces (CrGC.cpp for CrGC.c ...), same function names
# qt/    the Qt 6 backend (core/backend.h): QWindow + QImage, QPainter without antialiasing; the
#        picture reaches the screen through QRhi (rhipresent_qt.cpp, COWKIT_X11_RHI) or QBackingStore
# fonts/ X's misc-fixed fonts, ISO 8859-1 BDFs (fonts/NOTICE.txt), compiled in as core/fontdata.inc
#        ([patched] 0.37.17: fonts/bdf2glyphs.py; were TrueType copies in Qt resources)
# win32/ the Win32 window half and GDI drawing (tier 3a)
file(GLOB _ckx_xside CONFIGURE_DEPENDS ${_ckx_dir}/core/*.cpp ${_ckx_dir}/Xlib/*.cpp)
# [patched] 0.37.15 (tier 3a-M4) / 0.37.16 (miarc.c, tier 3a-M5), requested by Forrest Cowcat: the X.Org server's mi rasterizers (core/mi, MIT, unchanged) and
# their bridge, X side too, with their shim headers; at cowkit_x11's own warning level (their warnings fixed
# in place, each [patched])
file(GLOB _ckx_mi CONFIGURE_DEPENDS ${_ckx_dir}/core/mi/*.c)
list(APPEND _ckx_xside ${_ckx_mi})
# [patched] 0.37.35.08, requested by Forrest Cowcat: the graphics options (performance display, HDR, FXAA ...), portable; the
# Windows calls they need, for both backends
set(_ckx_gfx ${_ckx_dir}/graphics/gfxhud.cpp ${_ckx_dir}/graphics/gfxload.cpp ${_ckx_dir}/graphics/gfxscene.cpp)   # [patched] 0.37.35.10: gfxscene
if(WIN32 OR CYGWIN)   # [patched] 0.39.26: Cygwin with the QT backend too (qt/hwnd_qt.h)
  list(APPEND _ckx_gfx ${_ckx_dir}/graphics/gfxwin_win32.cpp)
endif()
# [patched] 0.37.11 (tier 3a-M1), requested by Forrest Cowcat: the window half and the drawing half, per backend
# ([patched] 0.37.17: no font resources any more -- the fonts are core's)
if(COWKIT_X11_BACKEND STREQUAL "WIN32" AND COWKIT_X11_WIN32_DRAW STREQUAL "GDI")
  # ([patched] 0.37.17 (tier 3a-M6), requested by Forrest Cowcat) tier 3a itself: Win32 windows, GDI drawing, no Qt
  set(_ckx_qtside ${_ckx_dir}/win32/backend_win32.cpp ${_ckx_dir}/win32/draw_gdi.cpp ${_ckx_dir}/win32/draw_gdi_only.cpp)
elseif(COWKIT_X11_BACKEND STREQUAL "WIN32" AND COWKIT_X11_WIN32_DRAW STREQUAL "GDI_QPAINTER")
  # ([patched] 0.37.12 (tier 3a-M2), requested by Forrest Cowcat) draw_qt.cpp's drawing half goes into be::qtdraw; the bridge is the drawing half
  set(_ckx_qtside ${_ckx_dir}/win32/backend_win32.cpp ${_ckx_dir}/win32/draw_gdi.cpp
                  ${_ckx_dir}/qt/draw_qt.cpp ${_ckx_dir}/qt/draw_bridge_qt.cpp)
  set_source_files_properties(${_ckx_dir}/qt/draw_qt.cpp PROPERTIES COMPILE_DEFINITIONS COWKIT_X11_DRAW_QT_INNER)
elseif(COWKIT_X11_BACKEND STREQUAL "WIN32")
  set(_ckx_qtside ${_ckx_dir}/win32/backend_win32.cpp ${_ckx_dir}/qt/draw_qt.cpp)
else()
  # [patched] 0.37.42.00, requested by Forrest Cowcat: a top-level X window is a QWindow or a QWidget
  if(COWKIT_X11_QT_WINDOWS STREQUAL "WIDGET")
    set(_ckx_qtwindows ${_ckx_dir}/qt/backend_widget_qt.cpp)
  else()
    set(_ckx_qtwindows ${_ckx_dir}/qt/backend_qt.cpp)
  endif()
  # [patched] 0.39.30, requested by Forrest Cowcat: the drawing part of Qt windows -- QPainter (as always), or GDI's (the files WIN32
  # windows use), alone or with QPainter checking it
  if(_ckx_qt_draw STREQUAL "GDI")
    set(_ckx_qtdrawing ${_ckx_dir}/win32/draw_gdi.cpp ${_ckx_dir}/win32/draw_gdi_only.cpp)
  elseif(_ckx_qt_draw STREQUAL "GDI_QPAINTER")
    set(_ckx_qtdrawing ${_ckx_dir}/win32/draw_gdi.cpp ${_ckx_dir}/qt/draw_qt.cpp ${_ckx_dir}/qt/draw_bridge_qt.cpp)
    set_source_files_properties(${_ckx_dir}/qt/draw_qt.cpp PROPERTIES COMPILE_DEFINITIONS COWKIT_X11_DRAW_QT_INNER)
  else()
    set(_ckx_qtdrawing ${_ckx_dir}/qt/draw_qt.cpp)
  endif()
  set(_ckx_qtside ${_ckx_qtwindows} ${_ckx_dir}/qt/backend_common_qt.cpp ${_ckx_qtdrawing} ${_ckx_dir}/qt/rhipresent_qt.cpp
                  ${_ckx_dir}/qt/graphics_qt.cpp)   # [patched] 0.37.35.08
endif()
if(_ckx_win32_qrhi AND NOT COWKIT_X11_RHI)
  message(FATAL_ERROR "cowkit_x11: COWKIT_X11_WIN32_QRHI=ON, and this Qt has no QRhi a program can use (see the lines above)")
endif()
if(_ckx_win32_qrhi)   # [patched] 0.39.34: the presenter Qt windows use, and the piece that puts it on an HWND
  list(APPEND _ckx_qtside ${_ckx_dir}/qt/rhipresent_qt.cpp ${_ckx_dir}/qt/qrhi_on_hwnd_qt.cpp)
endif()
if(COWKIT_X11_RHI)
  if(COWKIT_QT_MAJOR EQUAL 5)
    list(APPEND _ckx_qtside ${_ckx_dir}/cowkit_x11_rhi_qt5.qrc)   # [patched] 0.39.19: qt/rhi_qt5/
  else()
    list(APPEND _ckx_qtside ${_ckx_dir}/cowkit_x11_rhi.qrc)   # the presenter's shaders (qt/rhi/)
  endif()
  list(APPEND _ckx_qtside ${_ckx_dir}/qt/rhidraw_qt.cpp)    # 0.37.35.17: "drawn by the GPU"
endif()
# [patched] 0.37.18 (tier 3a-R2): Win32RHI's sources with the WIN32 backend
# [patched] 0.39.29, requested by Forrest Cowcat: and with QT windows where they can be Windows' own (Windows; Cygwin: asked at run
# time, qt/hwnd_qt.h), QWINDOW ones: qt/win32present_qt.cpp.  present/choose_win32rhi.cpp: which API, for both window parts
set(_ckx_qt_win32rhi OFF)
if(COWKIT_X11_BACKEND STREQUAL "QT" AND COWKIT_X11_WIN32RHI AND (WIN32 OR CYGWIN) AND COWKIT_X11_QT_WINDOWS STREQUAL "QWINDOW")
  set(_ckx_qt_win32rhi ON)
  list(APPEND _ckx_qtside ${_ckx_dir}/qt/win32present_qt.cpp)
endif()
if((COWKIT_X11_BACKEND STREQUAL "WIN32" AND COWKIT_X11_WIN32RHI) OR _ckx_qt_win32rhi)
  list(APPEND _ckx_qtside ${_ckx_dir}/present/choose_win32rhi.cpp)
  list(APPEND _ckx_qtside ${_ckx_dir}/../win32rhi/win32rhi.cpp ${_ckx_dir}/../win32rhi/d3d11/rhi_d3d11.cpp
       ${_ckx_dir}/../win32rhi/gles/rhi_gles.cpp
       ${_ckx_dir}/../win32rhi/vulkan/rhi_vulkan.cpp
       ${_ckx_dir}/../win32rhi/opengl/rhi_opengl.cpp  # 0.37.31.02, requested by Forrest Cowcat
       ${_ckx_dir}/../win32rhi/d3d9/rhi_d3d9.cpp  # 0.37.31.01, requested by Forrest Cowcat
       ${_ckx_dir}/../win32rhi/d3d12/rhi_d3d12.cpp)   # [patched] 0.37.19 (tier 3a-R3): + Direct3D 12
endif()
if(_ckx_qt)   # [patched] 0.39.30: Qt's application object, for whichever part uses Qt
  list(APPEND _ckx_qtside ${_ckx_dir}/qt/app_qt.cpp)
endif()
add_library(cowkit_x11_objects OBJECT ${_ckx_xside} ${_ckx_qtside} ${_ckx_gfx})
# [patched] 0.39.16, requested by Forrest Cowcat (tier 5c): in a program where YOURS has the names of user32's functions,
# the files that open Windows' own windows ask Windows for them (cowkit_winapi/winx/mine/windows_own.h)
option(COWKIT_X11_WINDOWS_OWN "cowkit_x11 (WIN32 backend): in one program with YOURS (cowkit_winapi/winx, WINX_MINE)" OFF)
if(COWKIT_X11_BACKEND STREQUAL "WIN32" AND COWKIT_X11_WINDOWS_OWN)
  if(MSVC)
    set(_ckx_own_h "/FI${_ckx_dir}/../cowkit_winapi/winx/mine/windows_own.h")
  else()
    set(_ckx_own_h -include "${_ckx_dir}/../cowkit_winapi/winx/mine/windows_own.h")
  endif()
  set_source_files_properties(${_ckx_dir}/win32/backend_win32.cpp ${_ckx_dir}/win32/draw_gdi.cpp ${_ckx_dir}/win32/draw_gdi_only.cpp
      ${_ckx_dir}/graphics/gfxwin_win32.cpp PROPERTIES COMPILE_OPTIONS "${_ckx_own_h}")
  if(COWKIT_X11_WIN32RHI)
    foreach(_f win32rhi.cpp d3d9/rhi_d3d9.cpp d3d11/rhi_d3d11.cpp d3d12/rhi_d3d12.cpp opengl/rhi_opengl.cpp vulkan/rhi_vulkan.cpp gles/rhi_gles.cpp)
      set_source_files_properties(${_ckx_dir}/../win32rhi/${_f} PROPERTIES COMPILE_OPTIONS "${_ckx_own_h}")
    endforeach()
  endif()
endif()
set_target_properties(cowkit_x11_objects PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON
                                                    POSITION_INDEPENDENT_CODE ON)
# [patched] 0.37.23, requested by Forrest Cowcat: AUTORCC only where Qt is used -- a GDI build (no Qt) got CMake's dev
# warning "AUTOGEN: No valid Qt version found for target cowkit_x11_objects" (Consed 3a_m8_03 configure_x64.log)
if(_ckx_qt)
  set_target_properties(cowkit_x11_objects PROPERTIES AUTORCC ON)
endif()
# The X side (core/, Xlib/) is built with what libX11's headers need, the Qt side without it: the two
# never include each other's headers (core/backend.h).  The X include folders go on the X-side files
# only: on the whole target X's include/X11/Xthreads.h would take the place of MSVC's own xthreads.h
# in backend_qt.cpp (Windows file names ignore case).  include/X11 itself is left out for the X side
# (its files include <X11/...>).
set(_ckx_xside_includes ${COWKIT_X11_EXTRA_INCLUDE_DIRS} ${_ckx_l}/include ${_ckx_l}/libX11/src ${_ckx_l}/libX11/src/xkb)
if(WIN32)
  list(APPEND _ckx_xside_includes ${CMAKE_CURRENT_SOURCE_DIR}/cowkit_posix/prelude/include)
endif()
set_source_files_properties(${_ckx_xside} PROPERTIES
    COMPILE_DEFINITIONS "${_ckx_xside_defines}"
    INCLUDE_DIRECTORIES "${_ckx_xside_includes}")
set_source_files_properties(${_ckx_mi} PROPERTIES
    INCLUDE_DIRECTORIES "${_ckx_dir}/core/mi/shim;${_ckx_dir}/core/mi;${_ckx_xside_includes}")
target_compile_options(cowkit_x11_objects PRIVATE ${_ckx_own_options})
if(_ckx_qt)
  target_link_libraries(cowkit_x11_objects PRIVATE ${_ckx_qtlib})
  if(COWKIT_X11_QT_WINDOWS STREQUAL "WIDGET")
    target_compile_definitions(cowkit_x11_objects PRIVATE COWKIT_X11_QT_WIDGET)   # 0.37.42.00
  endif()
endif()
if(COWKIT_X11_RHI)
  target_compile_definitions(cowkit_x11_objects PRIVATE COWKIT_X11_RHI)
  target_link_libraries(cowkit_x11_objects PRIVATE ${_ckx_rhi_link})
  if(COWKIT_QT_MAJOR EQUAL 5)   # [patched] 0.39.19
    target_include_directories(cowkit_x11_objects SYSTEM PRIVATE ${Qt5Gui_PRIVATE_INCLUDE_DIRS})
    if(_ckx_hdr5)
      target_compile_definitions(cowkit_x11_objects PRIVATE COWKIT_X11_QT5_HDR)
    endif()
  endif()
endif()
if(COWKIT_X11_BACKEND STREQUAL "WIN32")
  # user32 / gdi32: windows, input, GDI presenting; the rest of Windows' libraries come with Qt
  target_compile_definitions(cowkit_x11_objects PRIVATE COWKIT_X11_BACKEND_WIN32)
  if(COWKIT_X11_WIN32RHI)
    target_compile_definitions(cowkit_x11_objects PRIVATE COWKIT_X11_WIN32RHI)   # 0.37.18
    message(STATUS "cowkit_x11: Win32RHI presenter ON (Direct3D 11 first, GDI when it cannot)")
  endif()
  if(_ckx_win32_qrhi)
    target_compile_definitions(cowkit_x11_objects PRIVATE COWKIT_X11_WIN32_WINDOWS_QRHI)   # 0.39.34
    message(STATUS "cowkit_x11: QRhi presenter for the Win32 windows ON (used when asked for: COWKIT_X11_PRESENT=qt)")
  endif()
  if(_ckx_qt)
    message(STATUS "cowkit_x11: backend WIN32 (tier 3a): Win32 windows, drawing ${COWKIT_X11_WIN32_DRAW}")
  else()
    message(STATUS "cowkit_x11: backend WIN32 (tier 3a): Win32 windows, drawing GDI -- no Qt")
  endif()
else()
  message(STATUS "cowkit_x11: backend QT (tier 3b), windows ${COWKIT_X11_QT_WINDOWS}: QRhi presenter ${COWKIT_X11_RHI} (QPainter presenter always built)")
  if(_ckx_qt_draw)   # [patched] 0.39.30
    target_compile_definitions(cowkit_x11_objects PRIVATE COWKIT_X11_QT_DRAW_GDI)
    message(STATUS "cowkit_x11: Qt windows, drawing ${_ckx_qt_draw}")
  endif()
  if(_ckx_qt_win32rhi)   # [patched] 0.39.29
    target_compile_definitions(cowkit_x11_objects PRIVATE COWKIT_X11_QT_WIN32RHI)
    message(STATUS "cowkit_x11: Win32RHI presenter for the Qt windows ON (used when asked for: COWKIT_X11_PRESENT=win32rhi)")
  endif()
endif()

# The header rule, checked at every build: core/ Xlib/ Xext/ include no Qt header, qt/ no X header,
# backend.h and cowkit_x11.h neither.  A file that breaks it stops the build with its name.
add_custom_target(cowkit_x11_header_check
    COMMAND ${CMAKE_COMMAND} -DCOWKIT_X11_DIR=${_ckx_dir} -P ${_ckx_dir}/check_headers.cmake
    COMMENT "cowkit_x11: checking the header rule")
add_dependencies(cowkit_x11_objects cowkit_x11_header_check)

# --- cowkit_x11: the program's libX11 = the reused libX11 files + cowkit_x11 ---
add_library(cowkit_x11 STATIC
    ${COWKIT_X11_LIBX11_CORE} ${COWKIT_X11_LIBX11_XIM} ${COWKIT_X11_LIBX11_OTHER}
    ${COWKIT_X11_EXTRA_SOURCES}
    $<TARGET_OBJECTS:cowkit_x11_objects>)
if(WIN32)
  # as VcXsrv's makefiles (Xtrans's Windows socket code is chosen by these); elsewhere not needed
  set_source_files_properties(${COWKIT_X11_LIBX11_CORE} PROPERTIES COMPILE_DEFINITIONS "X11_t;TRANS_CLIENT")
  # CowKit 0.37.29 (Consed 29.4.0.09), requested by Forrest Cowcat: HAVE_GETADDRINFO -- Xtrans's own getaddrinfo()
  # path (as xcb's, and every current Unix build), instead of winsock's deprecated inet_addr / gethostbyname (C4996)
  set_source_files_properties(${COWKIT_X11_LIBX11_XIM}  PROPERTIES COMPILE_DEFINITIONS "XIM_t;TRANS_CLIENT;HAVE_GETADDRINFO")
endif()
target_compile_definitions(cowkit_x11 PRIVATE ${COWKIT_X11_LIBX11_DEFINES})
target_compile_definitions(cowkit_x11 PUBLIC X11_STATIC_LIB)
target_compile_options(cowkit_x11 PRIVATE ${_ckx_libx11_options})
target_include_directories(cowkit_x11 BEFORE PRIVATE ${COWKIT_X11_EXTRA_INCLUDE_DIRS})   # (first: may replace config.h)
target_include_directories(cowkit_x11 PRIVATE
    ${_ckx_l}/include/X11 ${_ckx_l}/generated
    ${_ckx_l}/libX11/src ${_ckx_l}/libX11/src/xkb ${_ckx_l}/libX11/src/xlibi18n)
# Users get X's headers and cowkit_x11's own calls (cowkit_x11.h: CowkitX11WaitForEvents, the
# CowkitX11Test* input for tests).
target_include_directories(cowkit_x11 PUBLIC ${_ckx_l}/include ${_ckx_dir}/include)
if(_ckx_qt)
  target_link_libraries(cowkit_x11 PUBLIC ${_ckx_qtlib})
endif()
if(COWKIT_X11_BACKEND STREQUAL "WIN32" OR CYGWIN OR _ckx_qt_draw)   # ([patched] 0.39.26: Cygwin with the QT backend: graphics/gfxwin_win32.cpp)
  target_link_libraries(cowkit_x11 PUBLIC user32 gdi32 advapi32)   # advapi32: the saved choice in the registry
endif()
if(WIN32)
  # ws2_32: libX11's input-method transport (imTrans.c, xim_trans.c) still has its socket code
  target_link_libraries(cowkit_x11 PUBLIC cowkit_posix_prelude ws2_32)
endif()

# --- cowkit_x11_xext: the shape stub in place of libXext ---
add_library(cowkit_x11_xext STATIC ${_ckx_dir}/Xext/XShape.cpp)
# [patched] 0.39.20, requested by Forrest Cowcat: a static Qt 5 adds the files that register its plugins (Qt5Gui_*_Import.cpp) to every
# target that uses it.  They belong to the programs only; and in an X library they find X11/Xthreads.h where MSVC's <atomic> wants
# its own xthreads.h (Windows: capitals make no difference).  Your own libraries that use X11's headers: the same line.
if(_ckx_qt AND COWKIT_QT_MAJOR EQUAL 5 AND Qt5Gui_PLUGINS)
  foreach(_t cowkit_x11_objects cowkit_x11 cowkit_x11_xext)
    set_property(TARGET ${_t} PROPERTY QT_NO_PLUGINS ${Qt5Gui_PLUGINS})
  endforeach()
endif()
target_compile_definitions(cowkit_x11_xext PRIVATE ${_ckx_xside_defines})
target_compile_options(cowkit_x11_xext PRIVATE ${_ckx_own_options})
target_include_directories(cowkit_x11_xext PRIVATE ${_ckx_l}/include ${_ckx_l}/libX11/src ${COWKIT_X11_EXTRA_INCLUDE_DIRS})
target_link_libraries(cowkit_x11_xext PUBLIC cowkit_x11)

# --- tests (moved from the Consed Motif tree's tests/ in 0.37.4) ---
if(COWKIT_X11_TESTS)
  enable_testing()
  if(COWKIT_X11_DATA_DIR)
    add_custom_target(cowkit_x11_data ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${COWKIT_X11_DATA_DIR}/locale ${CMAKE_BINARY_DIR}/locale
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${COWKIT_X11_DATA_DIR}/XKeysymDB ${CMAKE_BINARY_DIR}/XKeysymDB)
  endif()
  # x3btest: cowkit_x11 call by call, pixels read back with XGetImage
  # xdifftest: drawing compared pixel by pixel with a real X server's (tests/xdiff_ref, drawn by Xvfb
  # with tests/xdiff_make_reference.sh); XDIFF_REF_DIR gives it that folder from any working folder
  # xpresenttest (0.37.7): the screen shows the X picture, pixel for pixel, through QRhi or QPainter
  # [patched] 0.37.14: + xfilltest (fills and copies with every GC function, fill style, plane mask
  # and clip, against X's rules computed in the test)
  # [patched] 0.37.17 (tier 3a-M6): + xfonttest (the fonts' metrics and every glyph against a real X server's,
  # tests/xfont_ref, drawn by Xvfb with tests/xdiff_make_reference.sh)
  # [patched] 0.37.23.01, requested by Forrest Cowcat: + xephemtest (the four calls found missing while porting XEphem)
  # [patched] 0.37.35.08, requested by Forrest Cowcat: + xgraphicstest (the graphics options on X windows)
  # [patched] 0.39.27, requested by Forrest Cowcat: + xremotetest (pictures and windows written to files; the folder of COWKIT_X11_REMOTE)
  foreach(_t x3btest xdifftest xpresenttest xfilltest xfonttest xephemtest xgraphicstest xgpudrawtest xexittest xremotetest)
    add_executable(${_t} ${_ckx_dir}/tests/${_t}.c)
    target_compile_definitions(${_t} PRIVATE ${COWKIT_X11_LIBX11_DEFINES})
    target_compile_options(${_t} PRIVATE ${_ckx_own_options})
    target_link_libraries(${_t} PRIVATE cowkit_x11)
    target_link_options(${_t} PRIVATE ${COWKIT_X11_TEST_LINK_OPTIONS})
    set_target_properties(${_t} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
    if(TARGET cowkit_x11_data)
      add_dependencies(${_t} cowkit_x11_data)
    endif()
    add_test(NAME cowkit_x11_${_t} COMMAND ${_t} WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
    if(_ckx_qt AND WIN32 AND NOT CMAKE_VERSION VERSION_LESS 3.22)
      # the Qt DLLs for ctest, from the Qt the program was built with
      set_tests_properties(cowkit_x11_${_t} PROPERTIES
          ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:${_ckx_Q}::Core>")
    endif()
  endforeach()
  # [patched] 0.39.20, requested by Forrest Cowcat: screens with different scales (the Win32 backend; Qt's follows them by itself)
  if(COWKIT_X11_BACKEND STREQUAL "WIN32")
    add_executable(xscreenstest ${_ckx_dir}/tests/xscreenstest.c ${_ckx_dir}/tests/xscreenstest_win32.cpp)
    target_compile_definitions(xscreenstest PRIVATE ${COWKIT_X11_LIBX11_DEFINES})
    target_compile_options(xscreenstest PRIVATE ${_ckx_own_options})
    target_link_libraries(xscreenstest PRIVATE cowkit_x11)
    target_link_options(xscreenstest PRIVATE ${COWKIT_X11_TEST_LINK_OPTIONS})
    set_target_properties(xscreenstest PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
    if(TARGET cowkit_x11_data)
      add_dependencies(xscreenstest cowkit_x11_data)
    endif()
    foreach(_how screens screens_gdi)
      add_test(NAME cowkit_x11_x${_how}test COMMAND xscreenstest WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
      set_tests_properties(cowkit_x11_x${_how}test PROPERTIES PASS_REGULAR_EXPRESSION "XSCREENSTEST RESULT: PASS" RUN_SERIAL TRUE)
      if(_ckx_qt AND NOT CMAKE_VERSION VERSION_LESS 3.22)
        set_tests_properties(cowkit_x11_x${_how}test PROPERTIES
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:${_ckx_Q}::Core>")
      endif()
    endforeach()
    set_property(TEST cowkit_x11_xscreens_gditest APPEND PROPERTY ENVIRONMENT "COWKIT_X11_RHI=off")
  endif()
  target_compile_definitions(xdifftest PRIVATE "XDIFF_REF_DIR=\"${_ckx_dir}/tests/xdiff_ref\"")
  target_compile_definitions(xfonttest PRIVATE "XFONT_REF_DIR=\"${_ckx_dir}/tests/xfont_ref\"")
  set_tests_properties(cowkit_x11_xfonttest PROPERTIES PASS_REGULAR_EXPRESSION "XFONTTEST RESULT: PASS")
  set_tests_properties(cowkit_x11_x3btest PROPERTIES PASS_REGULAR_EXPRESSION "X3BTEST RESULT: PASS")
  set_tests_properties(cowkit_x11_xremotetest PROPERTIES PASS_REGULAR_EXPRESSION "XREMOTETEST RESULT: PASS")
  set_tests_properties(cowkit_x11_xdifftest PROPERTIES PASS_REGULAR_EXPRESSION "XDIFFTEST RESULT: PASS")
  set_tests_properties(cowkit_x11_xfilltest PROPERTIES PASS_REGULAR_EXPRESSION "XFILLTEST RESULT: PASS")
  set_tests_properties(cowkit_x11_xephemtest PROPERTIES PASS_REGULAR_EXPRESSION "XEPHEMTEST RESULT: PASS")
  set_tests_properties(cowkit_x11_xgraphicstest PROPERTIES PASS_REGULAR_EXPRESSION "XGRAPHICSTEST RESULT: PASS")
  set_tests_properties(cowkit_x11_xpresenttest PROPERTIES PASS_REGULAR_EXPRESSION "XPRESENTTEST RESULT: (PASS|SKIP)")
  # 0.37.35.17, requested by Forrest Cowcat: "drawn by the GPU" on the screen (skipped where the API can not); and after
  # a lost device
  set_tests_properties(cowkit_x11_xgpudrawtest PROPERTIES SKIP_RETURN_CODE 77 RUN_SERIAL TRUE)
  add_test(NAME cowkit_x11_xgpudrawtest_lost COMMAND xgpudrawtest WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
  set_tests_properties(cowkit_x11_xgpudrawtest_lost PROPERTIES SKIP_RETURN_CODE 77 RUN_SERIAL TRUE
      ENVIRONMENT "COWKIT_X11_RHI_TEST_LOSE=6")
  if(_ckx_qt AND WIN32 AND NOT CMAKE_VERSION VERSION_LESS 3.22)
    set_tests_properties(cowkit_x11_xgpudrawtest_lost PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:${_ckx_Q}::Core>")
  endif()
  # [patched] 0.37.42.00, requested by Forrest Cowcat: X windows as QWidgets -- xwidgettest (Qt's events, a frame around the
  # window, a grab, an input method); xgraphicstest there too since 0.37.43.00
  if(COWKIT_X11_QT_WINDOWS STREQUAL "WIDGET")
    add_executable(xwidgettest ${_ckx_dir}/tests/xwidgettest.c ${_ckx_dir}/tests/xwidgettest_qt.cpp)
    set_source_files_properties(${_ckx_dir}/tests/xwidgettest.c PROPERTIES COMPILE_DEFINITIONS "${COWKIT_X11_LIBX11_DEFINES}")
    set_target_properties(xwidgettest PROPERTIES CXX_STANDARD 17 RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
    target_compile_options(xwidgettest PRIVATE ${_ckx_own_options})
    target_link_libraries(xwidgettest PRIVATE cowkit_x11 ${_ckx_Q}::Widgets)
    target_link_options(xwidgettest PRIVATE ${COWKIT_X11_TEST_LINK_OPTIONS})
    add_test(NAME cowkit_x11_xwidgettest COMMAND xwidgettest WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
    set_tests_properties(cowkit_x11_xwidgettest PROPERTIES PASS_REGULAR_EXPRESSION "XWIDGETTEST RESULT: PASS")
  endif()
  # the same with the QPainter presenter (COWKIT_X11_RHI=off): both must show the same pixels
  add_test(NAME cowkit_x11_xpresenttest_qpainter COMMAND xpresenttest WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
  set_tests_properties(cowkit_x11_xpresenttest_qpainter PROPERTIES
      PASS_REGULAR_EXPRESSION "XPRESENTTEST RESULT: (PASS|SKIP)" ENVIRONMENT "COWKIT_X11_RHI=off")
  if(_ckx_qt AND WIN32 AND NOT CMAKE_VERSION VERSION_LESS 3.22)
    set_tests_properties(cowkit_x11_xpresenttest_qpainter PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:${_ckx_Q}::Core>")
  endif()
  # [patched] 0.39.29, requested by Forrest Cowcat: Qt windows presented by Win32RHI (qt/win32present_qt.cpp): the screen shows the X
  # picture with it too -- automatic (Direct3D 11 first), Direct3D 9, and after a present that failed (QPainter from then on).
  # SKIP where the screen cannot be read; where no API of Win32RHI starts Qt presents, and the test says so and passes.
  if(_ckx_qt_win32rhi)
    foreach(_v IN ITEMS "win32rhi;COWKIT_X11_PRESENT=win32rhi" "win32rhi_d3d9;COWKIT_X11_PRESENT=win32rhi\;COWKIT_X11_RHI=d3d9"
                        "win32rhi_fail;COWKIT_X11_PRESENT=win32rhi\;COWKIT_X11_RHI_TEST_FAIL=1")
      list(GET _v 0 _n)
      list(GET _v 1 _e)
      add_test(NAME cowkit_x11_xpresenttest_${_n} COMMAND xpresenttest WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
      set_tests_properties(cowkit_x11_xpresenttest_${_n} PROPERTIES
          PASS_REGULAR_EXPRESSION "XPRESENTTEST RESULT: (PASS|SKIP)" ENVIRONMENT "${_e}")
      if(WIN32 AND NOT CMAKE_VERSION VERSION_LESS 3.22)
        set_tests_properties(cowkit_x11_xpresenttest_${_n} PROPERTIES
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:${_ckx_Q}::Core>")
      endif()
    endforeach()
  endif()
  # [patched] 0.37.18 (tier 3a-R2), requested by Forrest Cowcat: with Win32RHI, xpresenttest also through a lost device
  # (COWKIT_X11_RHI_TEST_LOSE: Direct3D 11 started again) and a failed present (COWKIT_X11_RHI_TEST_FAIL: GDI
  # from then on) -- the picture on the screen must stay the X picture either way
  # [patched] 0.37.20, requested by Forrest Cowcat (15:55 "这三个 每一项两边要一致"): the same four for the QT backend with QRhi
  # (lost device: QRhi made again; failure: QPainter; the platform's default refused: the next API)
  if((COWKIT_X11_BACKEND STREQUAL "WIN32" AND COWKIT_X11_WIN32RHI) OR (NOT COWKIT_X11_BACKEND STREQUAL "WIN32" AND COWKIT_X11_RHI))
    if(WIN32)
      set(_ckx_first d3d11)
    elseif(APPLE)
      set(_ckx_first metal)
    else()
      set(_ckx_first opengl)
    endif()
    add_test(NAME cowkit_x11_xpresenttest_rhilost COMMAND xpresenttest WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
    set_tests_properties(cowkit_x11_xpresenttest_rhilost PROPERTIES
        PASS_REGULAR_EXPRESSION "XPRESENTTEST RESULT: (PASS|SKIP)" ENVIRONMENT "COWKIT_X11_RHI_TEST_LOSE=2")
    add_test(NAME cowkit_x11_xpresenttest_rhifail COMMAND xpresenttest WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
    set_tests_properties(cowkit_x11_xpresenttest_rhifail PROPERTIES
        PASS_REGULAR_EXPRESSION "XPRESENTTEST RESULT: (PASS|SKIP)" ENVIRONMENT "COWKIT_X11_RHI_TEST_FAIL=2")
    # [patched] 0.37.19 (tier 3a-R3), requested by Forrest Cowcat: Direct3D 12 forced (where it cannot start, GDI shows the
    # windows and the line says why -- the screen must still match)
    if(WIN32)
      add_test(NAME cowkit_x11_xpresenttest_d3d12 COMMAND xpresenttest WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
      set_tests_properties(cowkit_x11_xpresenttest_d3d12 PROPERTIES
          PASS_REGULAR_EXPRESSION "XPRESENTTEST RESULT: (PASS|SKIP)" ENVIRONMENT "COWKIT_X11_RHI=d3d12")
    endif()
    # [patched] 0.39.34, requested by Forrest Cowcat: Win32 windows presented by Qt's QRhi (qt/qrhi_on_hwnd_qt.cpp): the screen shows
    # the X picture; a lost device is made again and QRhi goes on; a failed present, or QRhi switched off, goes on with
    # Win32RHI or GDI.
    if(_ckx_win32_qrhi)
      foreach(_v IN ITEMS "qrhi;COWKIT_X11_PRESENT=qt" "qrhi_lose;COWKIT_X11_PRESENT=qt\;COWKIT_X11_RHI_TEST_LOSE=1"
                          "qrhi_fail;COWKIT_X11_PRESENT=qt\;COWKIT_X11_RHI_TEST_FAIL=1" "qrhi_off;COWKIT_X11_PRESENT=qt\;COWKIT_X11_RHI=off")
        list(GET _v 0 _n)
        list(GET _v 1 _e)
        add_test(NAME cowkit_x11_xpresenttest_${_n} COMMAND xpresenttest WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
        set_tests_properties(cowkit_x11_xpresenttest_${_n} PROPERTIES
            PASS_REGULAR_EXPRESSION "XPRESENTTEST RESULT: (PASS|SKIP)" ENVIRONMENT "${_e}")
      endforeach()
    endif()
    # 0.37.31.02, requested by Forrest Cowcat: assert backend identity and visible pixels.
    if(WIN32 AND COWKIT_X11_BACKEND STREQUAL "WIN32" AND COWKIT_X11_WIN32RHI)
      foreach(_api IN ITEMS opengl d3d9 vulkan gles)
        foreach(_mode IN ITEMS forced lost fail auto refused)
          set(_test cowkit_x11_xpresenttest_${_api}_${_mode})
          set(_choice "${_api}")
          set(_lose "")
          set(_fail "")
          set(_refuse "")
          if(_mode STREQUAL "lost")
            set(_lose 2)
          elseif(_mode STREQUAL "fail")
            set(_fail 2)
          elseif(_mode STREQUAL "auto")
            set(_choice auto)
            set(_refuse d3d11,d3d12)
            if(_api STREQUAL "gles")
              string(APPEND _refuse ",opengl,d3d9,vulkan")
            elseif(_api STREQUAL "vulkan")
              string(APPEND _refuse ",opengl,d3d9")
            elseif(_api STREQUAL "d3d9")
              string(APPEND _refuse ",opengl")
            endif()
          elseif(_mode STREQUAL "refused")
            set(_refuse "${_api}")
          endif()
          add_test(NAME ${_test} COMMAND xpresenttest ${_mode} ${_api} WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
          set_tests_properties(${_test} PROPERTIES RUN_SERIAL TRUE SKIP_RETURN_CODE 77
              ENVIRONMENT "COWKIT_X11_RHI=${_choice};COWKIT_X11_RHI_TEST_LOSE=${_lose};COWKIT_X11_RHI_TEST_FAIL=${_fail};COWKIT_X11_RHI_TEST_REFUSE=${_refuse}")
          if(_ckx_qt AND NOT CMAKE_VERSION VERSION_LESS 3.22)
            set_tests_properties(${_test} PROPERTIES ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:${_ckx_Q}::Core>")
          endif()
        endforeach()
      endforeach()
    endif()
    # automatic, with Direct3D 11 refused (as on a PC where it cannot start): Direct3D 12 next, then OpenGL, then 9, then GDI
    add_test(NAME cowkit_x11_xpresenttest_autonext COMMAND xpresenttest WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
    set_tests_properties(cowkit_x11_xpresenttest_autonext PROPERTIES
        PASS_REGULAR_EXPRESSION "XPRESENTTEST RESULT: (PASS|SKIP)" ENVIRONMENT "COWKIT_X11_RHI_TEST_REFUSE=${_ckx_first}")
    if(_ckx_qt AND WIN32 AND NOT CMAKE_VERSION VERSION_LESS 3.22)
      set_tests_properties(cowkit_x11_xpresenttest_rhilost cowkit_x11_xpresenttest_rhifail cowkit_x11_xpresenttest_d3d12
                           cowkit_x11_xpresenttest_autonext PROPERTIES
          ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:${_ckx_Q}::Core>")
    endif()
  endif()
  # [patched] 0.37.12 (tier 3a-M2), requested by Forrest Cowcat: with the GDI drawing, x3btest and
  # xdifftest once more with every GDI call compared with QPainter's (COWKIT_X11_GDI_CHECK=1)
  if(COWKIT_X11_BACKEND STREQUAL "WIN32" AND COWKIT_X11_WIN32_DRAW STREQUAL "GDI_QPAINTER")
    foreach(_t x3btest xdifftest xfilltest xfonttest)
      string(TOUPPER ${_t} _T)
      add_test(NAME cowkit_x11_${_t}_gdicheck COMMAND ${_t} WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
      set_tests_properties(cowkit_x11_${_t}_gdicheck PROPERTIES ENVIRONMENT "COWKIT_X11_GDI_CHECK=1"
          PASS_REGULAR_EXPRESSION "${_T} RESULT: PASS" FAIL_REGULAR_EXPRESSION "calls, [1-9][0-9]* differed|RESULT: FAIL")
      if(NOT CMAKE_VERSION VERSION_LESS 3.22)
        set_tests_properties(cowkit_x11_${_t}_gdicheck PROPERTIES
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:${_ckx_Q}::Core>")
      endif()
    endforeach()
  endif()
endif()
