#include <alsa/asoundlib.h>

static void alsa_init();
static void alsa_exit();
static int width_alsabar(Bar *bar, BarArg *a);
static int draw_alsabar(Bar *bar, BarArg *a);
static int click_alsabar(Bar *bar, Arg *arg, BarArg *a);
static void update_alsatext();

static snd_mixer_elem_t *find_master(snd_mixer_t **mixer,
                                      const char *mixer_device,
                                      const char *control_name);
static long slider_value(int y, int top, int height, long min, long max);
static void run_slider(int x, int y, long vol, long min, long max, int muted);
#if BAR_ALSASLIDER_PATCH
static void launch_alsabar(const Arg *arg);
#endif
