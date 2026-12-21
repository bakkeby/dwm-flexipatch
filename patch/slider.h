struct slider_settings {
	const long min;
	const long max;
	long *val;
	int *chkbox;
	int (*val_fn)(long);
	int (*chkbox_fn)(void);
	const char *chkbox_text;
};
typedef struct slider_settings slider_settings;

static long slider_value(int y, int top, int height, long min, long max);
static void run_slider(int x, int y, slider_settings *slider);
