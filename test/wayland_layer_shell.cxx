//
// Layer-shell test program for the Fast Light Tool Kit (FLTK).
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

/*
  Test of fl_wl_layer_window() and friends (zwlr_layer_shell_v1 windows).

  HOW TO RUN
    Build with this program in 'extra_tests' (test/CMakeLists.txt) and run
      bin/test/wayland_layer_shell
    in a Wayland session of a compositor with wlr-layer-shell: sway, labwc,
    Wayfire, Hyprland, niri, river, KDE Plasma... Add WAYLAND_DEBUG=1 to see the
    zwlr_layer_surface_v1 requests and events.

  The program shows three windows:
    - "panel": a layer window on the TOP layer, anchored to the bottom, left and
      right edges, 40 pixels high, with a 40 pixel exclusive zone and on-demand
      keyboard focus;
    - "background": a layer window on the BACKGROUND layer covering the output;
    - an ordinary window with these instructions.

  WHAT TO TEST (and the expected result)
   1. Start: the panel is at the bottom, across the whole output, without
      decorations, above other windows; the background covers the output behind
      all windows. The panel shows "layer-shell: yes".
   2. Exclusive zone: maximize the ordinary window: its bottom stops at the top of
      the panel. Click "Zone" (exclusive zone 40 -> 0): the compositor lets
      maximized windows extend under the panel. Click again to restore.
   3. Margins on a shown window: click "Margin": the panel leaves 300 pixels free
      on its left side (it stays anchored); click again to restore.
   4. Menus of a layer window (xdg_popup with a layer surface as parent): click
      "Menu": the menu opens above the panel and inside the output; the submenu
      opens; choosing an item closes the menu and prints the item.
   5. Closing those menus: open "Menu", then click on the background or on the
      ordinary window: the menu closes. Without the second commit
      ("close the menus of layer surfaces on a click outside") it stays open.
      Escape also closes the menu (submenu included); the panel itself ignores
      Escape.
   6. Tooltips: rest the pointer on "Zone": its tooltip shows; while it is shown, a
      click on the button works the first time (tooltips take no grab; third commit).
   7. Keyboard: click the text field of the panel and type: the text appears
      (on-demand keyboard focus). Click the ordinary window: it gets the keyboard back.
   8. Background menu: click the background: a menu opens at the pointer; a click
      elsewhere closes it. (Any button: labwc, for one, keeps the right button on the
      desktop for its root menu.)
   9. Scaling: change the output scale (e.g. wlr-randr --output NAME --scale 1.5)
      or the FLTK zoom (ctrl/+ and ctrl/- with the panel focused): the panel keeps
      its height in FLTK units, the exclusive zone follows (test 2), and there is no
      flicker or endless configure/resize loop in WAYLAND_DEBUG.
  10. Fallback: with a compositor without layer-shell (GNOME's mutter, weston) the
      panel and the background are shown as ordinary borderless windows, the panel
      shows "layer-shell: no", and everything else still works.
*/

#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Box.H>
#include <FL/fl_ask.H>

#if defined(FLTK_USE_WAYLAND)

#include <FL/Fl_Button.H>
#include <FL/Fl_Toggle_Button.H>
#include <FL/Fl_Menu_Button.H>
#include <FL/Fl_Input.H>
#include <FL/platform.H>
#include <stdio.h>

static Fl_Window *panel;
static Fl_Box *status_box;

static void item_cb(Fl_Widget *, void *data) {
  printf("menu item: %s\n", (const char *)data);
  fflush(stdout);
}

static void zone_cb(Fl_Widget *w, void *) {
  int zone = ((Fl_Toggle_Button *)w)->value() ? 0 : 40;
  fl_wl_layer_set_exclusive_zone(panel, zone);
  printf("exclusive zone: %d\n", zone);
  fflush(stdout);
}

static void margin_cb(Fl_Widget *w, void *) {
  int left = ((Fl_Toggle_Button *)w)->value() ? 300 : 0;
  fl_wl_layer_set_margin(panel, 0, 0, 0, left);
  printf("left margin: %d\n", left);
  fflush(stdout);
}

// a panel is not closed by Escape (FLTK's default window callback hides the window)
static void panel_cb(Fl_Widget *w, void *) {
  if (Fl::event() == FL_SHORTCUT && Fl::event_key() == FL_Escape) return;
  w->hide();
}

static void quit_cb(Fl_Widget *, void *) {
  while (Fl::first_window()) Fl::first_window()->hide();
}

static const Fl_Menu_Item background_menu[] = {
  {"Background item 1", 0, item_cb, (void *)"Background item 1"},
  {"Background item 2", 0, item_cb, (void *)"Background item 2"},
  {"Quit", 0, quit_cb},
  {0}
};

int main(int argc, char **argv) {
  fl_open_display();
  if (!fl_wl_display()) {
    fl_message("This test needs a Wayland session (FLTK is using X11 now).");
    return 0;
  }
  int available = fl_wl_layer_shell_available();

  Fl_Window *bg = new Fl_Window(400, 300, "background");
  bg->color(fl_rgb_color(40, 70, 110));
  Fl_Box *bg_label = new Fl_Box(0, 0, 400, 300,
    "BACKGROUND layer window\nclick for a menu");
  bg_label->labelcolor(FL_WHITE);
  bg_label->labelsize(18);
  bg_label->align(FL_ALIGN_TOP | FL_ALIGN_INSIDE);
  bg_label->box(FL_NO_BOX);
  // An invisible popup menu button covering the window opens the menu on a click (any
  // button: labwc, for one, keeps the right button on the desktop for its root menu).
  // With a button the menu's parent is this window; Fl_Menu_Item::popup() without a
  // button takes Fl::first_window(), and a layer window without keyboard interactivity
  // never becomes the first window.
  Fl_Menu_Button *bg_menu = new Fl_Menu_Button(0, 0, 400, 300);
  bg_menu->type(Fl_Menu_Button::POPUP123);
  bg_menu->menu(background_menu);
  bg->resizable(bg_menu);
  bg->end();
  // covers the output; -1: does not move for other exclusive zones
  fl_wl_layer_window(bg, FL_WL_LAYER_BACKGROUND,
                     FL_WL_ANCHOR_TOP | FL_WL_ANCHOR_BOTTOM | FL_WL_ANCHOR_LEFT | FL_WL_ANCHOR_RIGHT,
                     -1, FL_WL_KEYBOARD_NONE, "wallpaper");

  panel = new Fl_Window(800, 40, "panel");
  Fl_Menu_Button *menu = new Fl_Menu_Button(4, 4, 80, 32, "Menu");
  menu->add("Item 1", 0, item_cb, (void *)"Item 1");
  menu->add("Submenu/Sub item 1", 0, item_cb, (void *)"Sub item 1");
  menu->add("Submenu/Sub item 2", 0, item_cb, (void *)"Sub item 2");
  menu->add("Item 2", 0, item_cb, (void *)"Item 2");
  menu->tooltip("Opens a menu from the layer surface (xdg_popup)");
  Fl_Toggle_Button *zone = new Fl_Toggle_Button(90, 4, 70, 32, "Zone");
  zone->callback(zone_cb);
  zone->tooltip("Exclusive zone 40 / 0");
  Fl_Toggle_Button *margin = new Fl_Toggle_Button(166, 4, 70, 32, "Margin");
  margin->callback(margin_cb);
  margin->tooltip("Left margin 0 / 300");
  Fl_Input *input = new Fl_Input(242, 4, 160, 32);
  input->tooltip("Type here: on-demand keyboard focus");
  status_box = new Fl_Box(408, 4, 300, 32);
  status_box->label(available ? "layer-shell: yes" : "layer-shell: no");
  status_box->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
  Fl_Button *quit = new Fl_Button(714, 4, 82, 32, "Quit");
  quit->callback(quit_cb);
  panel->resizable(status_box);
  panel->end();
  panel->callback(panel_cb);
  // across the bottom edge; 40 pixels reserved for it
  fl_wl_layer_window(panel, FL_WL_LAYER_TOP,
                     FL_WL_ANCHOR_BOTTOM | FL_WL_ANCHOR_LEFT | FL_WL_ANCHOR_RIGHT,
                     40, FL_WL_KEYBOARD_ON_DEMAND, "panel");

  Fl_Window *normal = new Fl_Window(560, 330, "wayland_layer_shell: ordinary window");
  Fl_Box *text = new Fl_Box(10, 10, 540, 310,
    "Ordinary window (xdg_toplevel).\n\n"
    "- Maximize it: it must stop at the top of the panel.\n"
    "- Panel \"Zone\": exclusive zone 40 / 0 (maximized windows follow).\n"
    "- Panel \"Margin\": left margin 0 / 300 on the shown panel.\n"
    "- Panel \"Menu\": opens above the panel; a click on this window\n"
    "  or on the background closes it, and so does Escape.\n"
    "- Tooltips: a click works while a tooltip is shown.\n"
    "- Type in the panel's text field, then click here.\n"
    "- Click the background for its menu.\n\n"
    "See the comment at the top of test/wayland_layer_shell.cxx.");
  text->align(FL_ALIGN_LEFT | FL_ALIGN_TOP | FL_ALIGN_INSIDE);
  normal->resizable(text);
  normal->end();

  bg->show();
  panel->show(argc, argv);
  normal->show();
  return Fl::run();
}

#else // !FLTK_USE_WAYLAND

int main(int, char **) {
  fl_message("This test is for the Wayland platform only.");
  return 0;
}

#endif
