#include <errno.h>
#include <time.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>

/* mutex for read/write of clocktext */
static pthread_mutex_t clocklock;
/* signal to wake the clock (sent during shutdown) */
static pthread_cond_t wakeclock;
/* clock tests this bool to exit infinite loop */
static bool runclock;
/* pthread application */
static void *updateclock(void *arg);

static int width_clock(Bar *bar, BarArg *a);
static int draw_clock(Bar *bar, BarArg *a);
static int click_clock(Bar *bar, Arg *arg, BarArg *a);
static void init_clock(void);
static void stop_clock(void);
static void cleanup_clock(void);
