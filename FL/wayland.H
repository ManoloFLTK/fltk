//
// Wayland/X11 hybrid platform header file for the Fast Light Tool Kit (FLTK).
//
// Copyright 1998-2022 by Bill Spitzak and others.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.  If this
// file is missing or damaged, see the license at:
//
//     https://www.fltk.org/COPYING.php
//
// Please see the following page on how to report bugs and issues:
//
//     https://www.fltk.org/bugs.php
//

#if !defined(FL_PLATFORM_H)
#  error "Never use <FL/wayland.H> directly; include <FL/platform.H> instead."
#endif // !FL_PLATFORM_H

/** \file
 Definitions of functions specific to the Wayland platform.
*/

// ***********  for Wayland component ***********

typedef struct _cairo cairo_t;

/** Returns the Wayland display in use */
extern FL_EXPORT struct wl_display *fl_wl_display();
/** Returns the wl_surface associated to a shown window */
extern FL_EXPORT struct wl_surface *fl_wl_surface(struct wld_window *xid);
/** Returns a platform-specific reference associated to a shown window */
extern FL_EXPORT struct wld_window *fl_wl_xid(const Fl_Window *win);
/** Returns the Fl_Window corresponding to a given the platform-specific window reference */
extern FL_EXPORT Fl_Window *fl_wl_find(struct wld_window *);
/** Returns the cairo context associated to the current window or Fl_Image_Surface.
 Usable both when the Wayland/X11 hybrid FLTK library runs as a Wayland client and when it runs as an X11 client. */
extern FL_EXPORT cairo_t *fl_wl_gc();
/** Returns the wl_compositor of the current Wayland session.
 This allows, for example, to create a wl_surface with
 \code
 struct wl_surface *my_wl_surface = wl_compositor_create_surface(fl_wl_compositor());
 \endcode
 */
extern FL_EXPORT struct wl_compositor *fl_wl_compositor();
/** Returns the current buffer scaling factor for \p window. */
extern FL_EXPORT int fl_wl_buffer_scale(Fl_Window *window);

/** \name Layer-shell windows (zwlr_layer_shell_v1)
 Panels, docks, desktops and similar shell windows anchored to screen edges.
 Call fl_wl_layer_window() before the window is shown. If the compositor does
 not support layer-shell the window is shown as an ordinary borderless toplevel;
 fl_wl_layer_shell_available() tells which case applies.
 */
/**@{*/
/** Layers, as in zwlr_layer_shell_v1 */
enum Fl_Wl_Layer {
  FL_WL_LAYER_BACKGROUND = 0,
  FL_WL_LAYER_BOTTOM = 1,
  FL_WL_LAYER_TOP = 2,
  FL_WL_LAYER_OVERLAY = 3
};
/** Anchor bits, as in zwlr_layer_surface_v1 */
enum Fl_Wl_Anchor {
  FL_WL_ANCHOR_TOP = 1,
  FL_WL_ANCHOR_BOTTOM = 2,
  FL_WL_ANCHOR_LEFT = 4,
  FL_WL_ANCHOR_RIGHT = 8
};
/** Keyboard interactivity, as in zwlr_layer_surface_v1 */
enum Fl_Wl_Keyboard {
  FL_WL_KEYBOARD_NONE = 0,
  FL_WL_KEYBOARD_EXCLUSIVE = 1,
  FL_WL_KEYBOARD_ON_DEMAND = 2
};
/** Returns non-zero if the compositor supports zwlr_layer_shell_v1. Opens the display if needed. */
extern FL_EXPORT int fl_wl_layer_shell_available();
/** Makes \p win a layer-shell surface when it is shown.
 \param win a top-level window, not yet shown
 \param layer one of Fl_Wl_Layer
 \param anchor a combination of Fl_Wl_Anchor; anchoring to two opposite edges makes
   the compositor choose the size in that direction
 \param exclusive_zone pixels reserved at the anchored edge (0: none, -1: ignore other zones)
 \param keyboard one of Fl_Wl_Keyboard
 \param name_space the layer namespace (e.g. "panel"); may be NULL
 */
extern FL_EXPORT void fl_wl_layer_window(Fl_Window *win, int layer, int anchor,
                                         int exclusive_zone, int keyboard,
                                         const char *name_space);
/** Changes the exclusive zone of a layer window (shown or not). */
extern FL_EXPORT void fl_wl_layer_set_exclusive_zone(Fl_Window *win, int exclusive_zone);
/** Changes the margins of a layer window (shown or not). */
extern FL_EXPORT void fl_wl_layer_set_margin(Fl_Window *win, int top, int right, int bottom, int left);
/**@}*/

typedef void *EGLContext;
/** Returns the EGLContext corresponding to the given GLContext */
extern FL_EXPORT EGLContext fl_wl_glcontext(GLContext rc);

#ifndef FL_DOXYGEN

#  ifdef FLTK_USE_X11
//  *********** for X11 component ***********
#    include "x11.H"
#  else
      typedef struct wld_window *Window;
#  endif

#endif // FL_DOXYGEN
