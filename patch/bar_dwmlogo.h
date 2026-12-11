/* the dwm logo is a static 12x5 pixel rectangle */
/* we will scale the logo within dwmlogowidth and dwmlogoheight */

/* macro to scale and center the 9 strokes of the dwm logo */
#define DWMLOGOSTROKE(x, y, w, h) \
  drw_rect(drw,\
    dwmlogohpad + (x) * factor, \
    dwmlogovpad + (y) * factor, \
    (w) * factor, \
    (h) * factor, \
    1, 0)

static int width_dwmlogo(Bar *bar, BarArg *a);
static int draw_dwmlogo(Bar *bar, BarArg *a);
static int click_dwmlogo(Bar *bar, Arg *arg, BarArg *a);
