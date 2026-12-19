#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_RGB_Image.H>
#include <FL/fl_draw.H>
#include <FL/platform.H>
#include "src/drivers/Wayland/Fl_Wayland_Window_Driver.H"

Fl_RGB_Image *rgb = NULL;
Fl_Box *details;

void prepare_argb(float f) {
  int W = 300 * f, H = 300 * f;
  int *buffer = new int[H * W];
  for (int l=0; l < H; l++) {
    for (int c=0; c < W; c++) {
      buffer[l*W + c] = ((l+c) % 2 ? 0xff000000 : 0xffffffff); // order is ARGB
    }
  }
  rgb = new Fl_RGB_Image((uchar*)buffer, W, H, 4);
  rgb->scale(300, 300);
}

class test_win : public Fl_Window {
public:
  test_win(int w, int h, const char *t="") : Fl_Window(w,h,t) {}
  void draw() override {
    Fl_Window::draw();
    float f = pixels_per_unit();
    fl_color(FL_BLACK);
    fl_rectf(0, 0, w(), 320);
    if (!rgb) return;
    int X = 10, Y = 10;
// draw checkboard via cairo
    rgb->draw(X, Y);
// draw it directly inside the window buffer
    X += rgb->w() + 3;
    X *= f; Y *= f;
    struct wld_window *xid = fl_wl_xid(this);
    struct Fl_Wayland_Graphics_Driver::draw_buffer *draw_buffer = &xid->buffer->draw_buffer;
    for (int l = 0; l < rgb->data_h(); l++) {
      uchar *b = draw_buffer->buffer + (l+Y) * draw_buffer->stride + 4*X;
      memcpy(b, rgb->array + l * 4 * rgb->data_w(), 4*rgb->data_w());
    }
  }
  void resize(int x, int y, int w, int h) override {
    Fl_Window::resize(x,y,w,h);
    char title[200];
    int px_w = w, px_h = h;
    Fl_Wayland_Window_Driver::driver(this)->calc_buffer_size(px_w, px_h);
    snprintf(title, sizeof(title), "FLTK: %dx%d  Cairo: %dx%d", w,h, px_w, px_h);
    details->copy_label(title);
    redraw();
  }
};

void size_cb(Fl_Widget *b, void*) {
  const char *label = b->label();
  Fl_Widget *win = b->window();
  int change = label[1] == '+' ? 1 : -1;
  if (label[0] == 'w') {
    int old = win->w();
    while (win->w() == old) {
      win->size(win->w() + change, win->h());
      if (change > 0) change++; else change--;
    }
  } else if (label[0] == 'h') {
    int old = win->h();
    while (win->h() == old) {
      win->size(win->w(), win->h() + change);
      if (change > 0) change++; else change--;
    }
  }
}

int main(int argc, char **argv) {
  Fl_Window *window = new test_win(629, 352);
  Fl_Button *b = new Fl_Button(0, 320, 30, 30, "w-");
  b->callback(size_cb);
  b = new Fl_Button(30, 320, 30, 30, "w+");
  b->callback(size_cb);
  b = new Fl_Button(60, 320, 30, 30, "h-");
  b->callback(size_cb);
  b = new Fl_Button(90, 320, 30, 30, "h+");
  b->callback(size_cb);
  details = new Fl_Box(FL_NO_BOX, 140,320, 200,30,NULL);
  window->end();
  window->border(0);
  //window->resizable(window);
  window->show();
  window->wait_for_expose();
  prepare_argb(window->pixels_per_unit());
  window->redraw();
  return Fl::run();
}
