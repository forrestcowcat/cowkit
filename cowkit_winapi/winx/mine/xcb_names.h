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
// xcb_names.h: the names of the xcb functions that xcb_on_mine.cpp has (CowKit 0.39.18, requested by Forrest Cowcat).  In front of
// YOURS' files and of that one, before xcb.h: the program may have the real libxcb too (Qt's xcb plugin, Win32RHI on Linux).
#pragma once
#define xcb_bell mine_xcb_bell
#define xcb_change_property mine_xcb_change_property
#define xcb_change_window_attributes mine_xcb_change_window_attributes
#define xcb_close_font mine_xcb_close_font
#define xcb_configure_window mine_xcb_configure_window
#define xcb_connect mine_xcb_connect
#define xcb_connection_has_error mine_xcb_connection_has_error
#define xcb_convert_selection mine_xcb_convert_selection
#define xcb_create_cursor mine_xcb_create_cursor
#define xcb_create_gc mine_xcb_create_gc
#define xcb_create_glyph_cursor mine_xcb_create_glyph_cursor
#define xcb_create_pixmap mine_xcb_create_pixmap
#define xcb_create_window mine_xcb_create_window
#define xcb_delete_property mine_xcb_delete_property
#define xcb_destroy_window mine_xcb_destroy_window
#define xcb_discard_reply mine_xcb_discard_reply
#define xcb_disconnect mine_xcb_disconnect
#define xcb_flush mine_xcb_flush
#define xcb_free_cursor mine_xcb_free_cursor
#define xcb_free_gc mine_xcb_free_gc
#define xcb_free_pixmap mine_xcb_free_pixmap
#define xcb_generate_id mine_xcb_generate_id
#define xcb_get_file_descriptor mine_xcb_get_file_descriptor
#define xcb_get_input_focus mine_xcb_get_input_focus
#define xcb_get_keyboard_mapping mine_xcb_get_keyboard_mapping
#define xcb_get_keyboard_mapping_keysyms mine_xcb_get_keyboard_mapping_keysyms
#define xcb_get_keyboard_mapping_keysyms_length mine_xcb_get_keyboard_mapping_keysyms_length
#define xcb_get_keyboard_mapping_reply mine_xcb_get_keyboard_mapping_reply
#define xcb_get_maximum_request_length mine_xcb_get_maximum_request_length
#define xcb_get_property mine_xcb_get_property
#define xcb_get_property_reply mine_xcb_get_property_reply
#define xcb_get_property_value mine_xcb_get_property_value
#define xcb_get_property_value_length mine_xcb_get_property_value_length
#define xcb_get_selection_owner mine_xcb_get_selection_owner
#define xcb_get_selection_owner_reply mine_xcb_get_selection_owner_reply
#define xcb_get_setup mine_xcb_get_setup
#define xcb_grab_pointer mine_xcb_grab_pointer
#define xcb_grab_pointer_reply mine_xcb_grab_pointer_reply
#define xcb_intern_atom mine_xcb_intern_atom
#define xcb_intern_atom_reply mine_xcb_intern_atom_reply
#define xcb_map_window mine_xcb_map_window
#define xcb_open_font mine_xcb_open_font
#define xcb_poll_for_event mine_xcb_poll_for_event
#define xcb_poll_for_reply mine_xcb_poll_for_reply
#define xcb_put_image mine_xcb_put_image
#define xcb_screen_next mine_xcb_screen_next
#define xcb_send_event mine_xcb_send_event
#define xcb_set_input_focus mine_xcb_set_input_focus
#define xcb_set_selection_owner mine_xcb_set_selection_owner
#define xcb_setup_roots_iterator mine_xcb_setup_roots_iterator
#define xcb_translate_coordinates mine_xcb_translate_coordinates
#define xcb_translate_coordinates_reply mine_xcb_translate_coordinates_reply
#define xcb_ungrab_pointer mine_xcb_ungrab_pointer
#define xcb_unmap_window mine_xcb_unmap_window
