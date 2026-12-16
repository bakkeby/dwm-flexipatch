#include <Imlib2.h>
#include <limits.h>
#include <stdint.h>

static uint32_t premultiply_alpha(uint32_t p);
static Picture get_fileicon_ff(const char *path, unsigned int *picw, unsigned int *pich);
//#if HAVE_IMLIB
static Picture get_fileicon_imlib(const char *path, unsigned int *picw, unsigned int *pich);
//#endif // HAVE_IMLIB
static Picture get_fileicon(const char *path, unsigned int *picw, unsigned int *pich);
#if BAR_WINICON_WMCLASSMAP_PATCH
static Picture get_classiconfile(Window win, unsigned int *picw, unsigned int *pich);
#endif // BAR_WINICON_WMCLASSMAP_PATCH
static Picture get_netwmicon(Window win, unsigned int *picw, unsigned int *pich);
static Picture make_resized_icon(Drw *drw, char *src, unsigned int src_w, unsigned int src_h, unsigned int dst_w, unsigned int dst_h);
static void draw_icon(Drw *drw, int x, int y, unsigned int w, unsigned int h, Picture pic);
static void free_clienticon(Client *c);
static void update_netwmicon(Client *c);
