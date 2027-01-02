//
// Layer-shell (zwlr_layer_shell_v1) support for the Fast Light Tool Kit (FLTK).
//
// Copyright 2026 by Bill Spitzak and others.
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

/**
 \file Fl_Wayland_Layer_Shell.H
 \brief Window driver of layer-shell windows.

 All the layer-shell code is in Fl_Wayland_Layer_Shell.cxx (with the public
 functions declared in FL/wayland.H). fl_wl_layer_window() replaces the window
 driver of a window that is not yet shown with a Fl_Wayland_Layer_Window_Driver.
 */

#ifndef FL_WAYLAND_LAYER_SHELL_H
#define FL_WAYLAND_LAYER_SHELL_H

#include "Fl_Wayland_Window_Driver.H"

struct xdg_popup;
struct zwlr_layer_surface_v1;

class Fl_Wayland_Layer_Window_Driver : public Fl_Wayland_Window_Driver {
private:
  // parameters given by fl_wl_layer_window() and friends
  int layer_; // -1 until fl_wl_layer_window() is called
  int anchor_;
  int exclusive_zone_;
  int keyboard_;
  int margin_[4]; // top, right, bottom, left
  char *name_space_;
  struct zwlr_layer_surface_v1 *layer_surface_; // non-null while shown as a layer surface

  Fl_Wayland_Layer_Window_Driver(Fl_Window *win);
  /** Sends size, exclusive zone, margins and keyboard mode; the caller commits */
  void apply(int W, int H);
  /** Applies the parameters again, if the layer surface is shown */
  void update();
public:
  ~Fl_Wayland_Layer_Window_Driver() override;
  /** Returns the layer driver of \p win, installing it if needed. Returns NULL
   for a window that is already shown with another driver. */
  static Fl_Wayland_Layer_Window_Driver *of(Fl_Window *win);
  void set_layer(int layer, int anchor, int exclusive_zone, int keyboard,
                 const char *name_space);
  void set_exclusive_zone(int exclusive_zone);
  void set_margin(int top, int right, int bottom, int left);
  /** Destroys the global and the registry it was bound from, when the display is closed */
  static void close();
  /** Called for popup_done sent by the compositor; returns true if it was handled */
  static bool popup_dismissed(struct xdg_popup *popup);

  Fl_Wayland_Layer_Window_Driver *as_layer() override { return this; }
  bool make_role(struct wld_window *xid, const char *default_namespace) override;
  void destroy_role(struct wld_window *xid) override;
  bool resize_role(struct wld_window *xid, int W, int H) override;
  /** Attaches the popup to the layer surface and, for the first popup that is not
   a tooltip, grabs it */
  void popup_created(struct wld_window *parent, struct xdg_popup *popup,
                     bool first_popup, bool is_tooltip) override;
};

#endif // FL_WAYLAND_LAYER_SHELL_H
