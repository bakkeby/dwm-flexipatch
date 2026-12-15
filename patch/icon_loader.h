#include <Imlib2.h>
#include <limits.h>
#include <stdint.h>

static Picture make_resized_icon(Drw *drw, char *src, unsigned int src_w, unsigned int src_h, unsigned int dst_w, unsigned int dst_h);
static void draw_icon(Drw *drw, int x, int y, unsigned int w, unsigned int h, Picture pic);
static Picture get_netwmicon(Window w, unsigned int *icw, unsigned int *ich);
static void freeicon(Client *c);
static void update_netwmicon(Client *c);
