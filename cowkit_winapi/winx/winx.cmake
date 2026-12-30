# winx.cmake (CowKit 0.39.15, requested by Forrest Cowcat, 2026-12-29): YOURS on Windows, onto an X server (VcXsrv, Xming ...).
# A Win32 program's own .exe whose windows are the X server's: user32's windows, messages, menus and comctl32's controls are
# YOURS'; everything that needs no window -- gdi32 (all drawing, Windows' own fonts), kernel32, icons, image lists, files, the
# clipboard, file dialogs -- is Windows' own.  Nothing in Windows is replaced or hooked: the program is linked so.
#
#   set(WINX_X11 <not_cowkit>/not_cowkit_qtbase/6.12.0/qxcb_windows)     its libXau and libxcb (MIT / X11 licence; not its Qt files)
#   set(WINX_PRELUDE <a target: CowKit's cowkit_posix prelude>)
#   include(.../cowkit_winapi/winx/winx.cmake)
#   target_link_libraries(program PRIVATE CowKit::WinX)       and   ${COWKIT_WINX_OBJECTS} among the program's sources
#
# The program is compiled with Windows' own headers; CowKit::WinX tells them that user32 is in the program.  64-bit only.
# DISPLAY: where the server is; 127.0.0.1:0 when it is not set.
#
# WINX_MINE ON (CowKit 0.39.16, requested by Forrest Cowcat, tier 5c): no X server.  The X windows go to MINE (cowkit_x11, in the
# program too), which shows them on Windows' desktop: Win32 -> X -> Win32.  Before this file: CowKit's cowkit_x11 target, made with
# COWKIT_X11_BACKEND=WIN32, COWKIT_X11_WINDOWS_OWN=ON.  Of WINX_X11 only the xcb headers are used, libxcb is not in the program.
if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "winx: 64-bit Windows only")
endif()
if(WINX_MINE AND NOT TARGET cowkit_x11)
  message(FATAL_ERROR "winx: WINX_MINE needs CowKit's cowkit_x11 (COWKIT_X11=ON, COWKIT_X11_WINDOWS_OWN=ON) first")
endif()
if(NOT EXISTS "${WINX_X11}/3rdparty/libxcb/xcb_conn.c" OR NOT TARGET "${WINX_PRELUDE}")
  message(FATAL_ERROR "winx: set WINX_X11 (3rdparty/libXau, libxcb, include, and compat) and WINX_PRELUDE")
endif()
set(_wx "${CMAKE_CURRENT_LIST_DIR}/..")
enable_language(C)
set(_wx3 "${WINX_X11}/3rdparty")
# WINX_XCB (CowKit 0.39.17): a libxcb target the program has already, in place of WINX_X11's own copy (of which the headers are used)
# WINX_OWN_NAMES ON (0.39.17, tier 5b): the program also has C code that opens windows of Windows' own: windows_own_names.h
if(WINX_XCB)
  add_library(cowkit_winx_xcb INTERFACE)
  target_link_libraries(cowkit_winx_xcb INTERFACE ${WINX_XCB} ws2_32)
elseif(NOT WINX_MINE)
foreach(_l Xau xcb)   # (each has a config.h of its own)
  file(GLOB _wx_c "${_wx3}/lib${_l}/*.c")
  add_library(cowkit_winx_${_l} STATIC ${_wx_c})
  set_target_properties(cowkit_winx_${_l} PROPERTIES C_STANDARD 11)
  target_compile_definitions(cowkit_winx_${_l} PRIVATE HAVE_CONFIG_H WIN32_LEAN_AND_MEAN _WIN32_WINNT=0x0A00)
  if(_l STREQUAL "xcb")
    target_include_directories(cowkit_winx_xcb BEFORE PRIVATE "${_wx3}/libxcb")
  endif()
  target_include_directories(cowkit_winx_${_l} PRIVATE "${WINX_X11}/compat" "${_wx3}/include" "${_wx3}/include/xcb")
  if(MSVC)
    target_link_libraries(cowkit_winx_${_l} PUBLIC ${WINX_PRELUDE})   # (pthread.h, unistd.h)
    target_compile_definitions(cowkit_winx_${_l} PRIVATE COWKIT_C_NAMES_POSIX_IO)
    target_compile_options(cowkit_winx_${_l} PRIVATE /W3 /utf-8 "/FI${_wx}/../cowkit_posix/prelude/include/cowkit_c_names.h" "/FI${WINX_X11}/compat/c_names_msvc.h")
  else()
    target_compile_definitions(cowkit_winx_${_l} PRIVATE _GNU_SOURCE)
    target_compile_options(cowkit_winx_${_l} PRIVATE -Wall)
  endif()
endforeach()
target_link_libraries(cowkit_winx_xcb PUBLIC cowkit_winx_Xau ws2_32)
endif()

add_library(cowkit_winx_objects OBJECT
  "${_wx}/core/events.cpp" "${_wx}/user32/window.cpp" "${_wx}/user32/controls.cpp" "${_wx}/user32/scroll.cpp" "${_wx}/user32/listbox.cpp"
  "${_wx}/user32/menu.cpp" "${_wx}/user32/dialog.cpp" "${_wx}/user32/edit.cpp" "${_wx}/user32/combo.cpp" "${_wx}/user32/system.cpp"
  "${_wx}/user32/template.cpp" "${_wx}/user32/extra.cpp" "${_wx}/user32/layered.cpp"
  "${_wx}/comctl32/subclass.cpp" "${_wx}/comctl32/listview.cpp" "${_wx}/comctl32/tooltip.cpp" "${_wx}/comctl32/progress.cpp"
  "${_wx}/comctl32/status.cpp" "${_wx}/comctl32/trackbar.cpp" "${_wx}/comctl32/treeview.cpp"
  "${_wx}/xcb/window.cpp" "${_wx}/winx/gdi.cpp" "${_wx}/winx/screen.cpp" "${_wx}/winx/windows.cpp" "${_wx}/winx/dialogs.cpp")
target_include_directories(cowkit_winx_objects BEFORE PRIVATE "${_wx}/include")   # YOURS' windows.h, for YOURS' own files only
target_include_directories(cowkit_winx_objects PRIVATE "${_wx3}/include")
target_compile_features(cowkit_winx_objects PRIVATE cxx_std_17)
if(MSVC)
  target_include_directories(cowkit_winx_objects PRIVATE "${_wx}/../cowkit_posix/prelude/include")   # xcb.h: pthread.h
  target_compile_options(cowkit_winx_objects PRIVATE /W3 /utf-8 /EHsc)
else()
  target_compile_options(cowkit_winx_objects PRIVATE -Wall -Wextra)
endif()
set(COWKIT_WINX_OBJECTS $<TARGET_OBJECTS:cowkit_winx_objects>)
if(WINX_OWN_NAMES)
  add_library(cowkit_winx_own_names OBJECT "${_wx}/winx/windows_own_names.cpp")   # (Windows' headers)
  target_compile_features(cowkit_winx_own_names PRIVATE cxx_std_17)
  list(APPEND COWKIT_WINX_OBJECTS $<TARGET_OBJECTS:cowkit_winx_own_names>)
endif()
if(WINX_MINE)
  target_compile_definitions(cowkit_winx_objects PRIVATE YOURS_ON_MINE)
  if(MSVC)
    target_compile_options(cowkit_winx_objects PRIVATE "/FI${_wx}/winx/mine/xcb_names.h")
  else()
    target_compile_options(cowkit_winx_objects PRIVATE "SHELL:-include \"${_wx}/winx/mine/xcb_names.h\"")
  endif()
  add_library(cowkit_winx_mine OBJECT "${_wx}/winx/mine/xcb_on_mine.cpp")
  target_include_directories(cowkit_winx_mine PRIVATE "${_wx3}/include")
  target_compile_features(cowkit_winx_mine PRIVATE cxx_std_17)
  target_link_libraries(cowkit_winx_mine PRIVATE cowkit_x11)
  if(MSVC)
    target_compile_options(cowkit_winx_mine PRIVATE /W3 /utf-8 /EHsc)
  else()
    target_compile_options(cowkit_winx_mine PRIVATE -Wall -Wextra)
  endif()
  list(APPEND COWKIT_WINX_OBJECTS $<TARGET_OBJECTS:cowkit_winx_mine>)
endif()
add_library(cowkit_winx INTERFACE)
target_include_directories(cowkit_winx INTERFACE "${_wx}/winx/include")   # windows_dialog.h
# Windows' headers: these functions are in the program, not in a DLL
target_compile_definitions(cowkit_winx INTERFACE _USER32_ _GDI32_ _COMCTL32_ _UXTHEME_ _COMDLG32_ _SHELL32_
  $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:WINUSERAPI= WINGDIAPI= WINCOMMCTRLAPI=>)
if(WINX_MINE)
  target_link_libraries(cowkit_winx INTERFACE cowkit_x11 ws2_32 user32 gdi32 comctl32)
else()
  target_link_libraries(cowkit_winx INTERFACE cowkit_winx_xcb user32 gdi32 comctl32)
endif()
add_library(CowKit::WinX ALIAS cowkit_winx)
