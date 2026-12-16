static snd_mixer_t *mixer = NULL;
static snd_mixer_elem_t *elem = NULL;
#if BAR_ALSASLIDER_PATCH
/* x,y of bar icon/text, set in draw_alsabar, used by button for slider */
static int alsaslider_x = 0;
static int alsaslider_y = 0;
#endif // BAR_ALSASLIDER_PATCH
/*
#if BAR_ALSAICON_PATCH
static Picture alsaicon = None;
static int alsaiconwidth = 0;
#else
*/
static char alsatext[8];
/*
#endif // BAR_ALSAICON_PATCH
*/

void alsa_init() {
	if (mixer) return;
	int err;
	if ((err = snd_mixer_open(&mixer, 0)) < 0 ||
		(err = snd_mixer_attach(mixer, alsamixer_device)) < 0 ||
		(err = snd_mixer_selem_register(mixer, NULL, NULL)) < 0 ||
		(err = snd_mixer_load(mixer)) < 0) {
		fprintf(stderr, "ALSA mixer \"%s\" setup failed: %s\n",
						alsamixer_device,
						snd_strerror(err));
		alsa_exit();
		return;
	}
	else {
		snd_mixer_selem_id_t *id;
		snd_mixer_selem_id_alloca(&id);
		snd_mixer_selem_id_set_index(id, 0);
		snd_mixer_selem_id_set_name(id, alsacontrol_name);

		elem = snd_mixer_find_selem(mixer, id);
		if (!elem) {
			fprintf(stderr, "Mixer control \"%s\" not found\n", alsacontrol_name);
			alsa_exit();
		}
	}
/*
#if BAR_ALSAICON_PATCH
	setalsaicon();
#else
*/
	update_alsatext();
/*
#endif // BAR_ALSAICON_PATCH
*/
}

void alsa_exit() {
/*
#if BAR_ALSAICON_PATCH
	if (alsaicon != None)
		iconloader_free(alsaicon);
	alsaicon = None;
#endif // BAR_ALSAICON_PATCH
*/
	if (!mixer)
		return;
	snd_mixer_close(mixer);
	elem = NULL;
	mixer = NULL;
}

/*
#if BAR_ALSAICON_PATCH
void setalsaicon() {
	if (alsaicon != None)
		iconloader_free(alsaicon);
	unsigned int picw, pich;
	alsaicon = iconloader_loadfromfile(alsaiconfile, ICONSIZE, &picw, &pich);
	alsaiconwidth = (int)picw;
}
int width_alsabar(Bar *bar, BarArg *a) {
	return alsaiconwidth;
}
#else
*/
void update_alsatext() {
	if (!mixer) {
		snprintf(alsatext, sizeof(alsatext), "???");
		return;
	}
	long vol, min, max;

	int err = snd_mixer_selem_get_playback_volume_range(elem, &min, &max);
	if (err < 0) {
		fprintf(stderr, "ALSA mixer operation failed: %s\n", snd_strerror(err));
		alsa_exit();
		return;
	}
	err = snd_mixer_selem_get_playback_volume(elem,
																						SND_MIXER_SCHN_FRONT_LEFT,
																						&vol);
	if (err < 0) {
		fprintf(stderr, "ALSA mixer operation failed: %s\n", snd_strerror(err));
		alsa_exit();
		return;
	}
	const int pct = (int)((vol-min)*100/(max-min));
	snprintf(alsatext, sizeof(alsatext), "%d%%", pct);
}

int width_alsabar(Bar *bar, BarArg *a) {
	return TEXTWM(alsatext);
}
/*
#endif // BAR_ALSAICON_PATCH
*/

int draw_alsabar(Bar *bar, BarArg *a) {
#if BAR_ALSASLIDER_PATCH
	alsaslider_x = a->x;
	alsaslider_y = a->y+a->h;
#endif // BAR_ALSASLIDER_PATCH

/*
#if BAR_ALSAICON_PATCH
	if (alsaicon == None)
		return 0;
	XRenderComposite(drw->dpy, PictOpOver, alsaicon, None, drw->picture, 0, 0, 0, 0, a->x, a->y, a->w, a->h);
	return ICONSIZE;
#else
*/
	update_alsatext();
	return drw_text(drw, a->x, a->y, a->w, a->h, lrpad / 2, alsatext, 0, True);
/*
#endif // BAR_ALSAICON_PATCH
*/
}

int click_alsabar(Bar *bar, Arg *arg, BarArg *a) {
	alsa_init();
	return ClkAlsaButton;
}

#if BAR_ALSASLIDER_PATCH

void launch_alsabar(const Arg *arg) {
	if (!mixer)
		return;
	const int x = alsaslider_x;
	const int y = alsaslider_y;
	long vol, min, max;
	int muted;

	/* assuming front-left matches any others for mute and volume */
	/* set mute to negative if we can't get it or some error */
	if (!snd_mixer_selem_has_playback_switch(elem) ||
			snd_mixer_selem_get_playback_switch(elem,
																					SND_MIXER_SCHN_FRONT_LEFT,
																					&muted) < 0)
		muted = -1;
	int err = snd_mixer_selem_get_playback_volume_range(elem, &min, &max);
	if (err < 0) {
		fprintf(stderr, "ALSA mixer operation failed: %s\n", snd_strerror(err));
		alsa_exit();
		return;
	}
	if (max==min) {
		fprintf(stderr, "Could not determine a usable volume range\n");
		alsa_exit();
		return;
	}
	err = snd_mixer_selem_get_playback_volume(elem,
																						SND_MIXER_SCHN_FRONT_LEFT,
																						&vol);
	if (err < 0) {
		fprintf(stderr, "ALSA mixer operation failed: %s\n", snd_strerror(err));
		alsa_exit();
		return;
	}
	run_slider(x, y, vol, min, max, muted);
}

long slider_value(int y, int top, int height, long min, long max) {
	if (y < top) y = top;
	if (y > top+height) y = top+height;
	return max - ((long)(y-top)*(max-min)+height/2)/height;
}

void run_slider(int x, int y, long vol, long min, long max, int muted) {
	const long range = max-min;
	const long step = range / 10;
	const long tick = range / 100;

	/* dimensions and origins from the top */
	unsigned int mutetext_w, mutetext_h, pcttext_w, pcttext_h;
	drw_font_getexts(drw->fonts, "mute", 4, &mutetext_w, &mutetext_h);
	drw_font_getexts(drw->fonts, "100%", 4, &pcttext_w, &pcttext_h);
	const int width = (alsabar_width>=mutetext_w)?
										alsabar_width : mutetext_w;
	const int bar_w = (alsabar_slider_width<=width)?
										alsabar_slider_width : width;
	const int bar_h = alsabar_slider_height;
	const int bar_x = (width - bar_w)/2;
	const int bar_y = alsabar_vpad;
	const int pcttext_x = (width - pcttext_w)/2;
	const int pcttext_y = bar_y + bar_h + alsabar_spacing;
	const int mutebox_w = alsabar_muteboxsz;
	const int mutebox_x = (width - mutebox_w)/2;
	const int mutebox_y = pcttext_y + mutetext_h + alsabar_spacing;
	const int mutetext_x = (width - mutetext_w)/2;
	const int mutetext_y = mutebox_y + mutebox_w + alsabar_vpad;
	const int height = mutetext_y + mutetext_h + alsabar_vpad;

	/* prepare the window */
	int borderwidth = 0;
	XSetWindowAttributes wa = {
		.override_redirect = True,
		#if BAR_ALPHA_PATCH
		.background_pixel = 0,
		.border_pixel = 0,
		.colormap = cmap,
		#else
		.background_pixmap = ParentRelative,
		#endif // BAR_ALPHA_PATCH
		.event_mask = ButtonPressMask|ExposureMask|ButtonReleaseMask|KeyPressMask
	};
	#if BAR_ALPHA_PATCH
	Window window = XCreateWindow(dpy, root,
																x, y, width, height, borderwidth,
																depth, InputOutput, visual,
																CWOverrideRedirect|CWBackPixel|CWBorderPixel|CWColormap|CWEventMask,
																&wa);
	#else
	Window window = XCreateWindow(dpy, root,
																x, y, width, height, borderwidth,
																DefaultDepth(dpy, screen), CopyFromParent,
																DefaultVisual(dpy, screen),
																CWOverrideRedirect|CWBackPixmap|CWEventMask,
																&wa);
	#endif // BAR_ALPHA_PATCH

	/* show the window */
	XMapWindow(dpy, window);
	XSelectInput(dpy, window,
								ExposureMask | ButtonPressMask |
								ButtonReleaseMask | PointerMotionMask | KeyPressMask);
	XGrabPointer(dpy, window,
								True,
								ButtonPressMask | PointerMotionMask | ButtonReleaseMask,
								GrabModeAsync, GrabModeAsync,
								None, None, CurrentTime);
	XGrabKeyboard(dpy, window, True, GrabModeAsync, GrabModeAsync, CurrentTime);
	XMapRaised(dpy, window);

	/* event loop */
	int dragging = 0;
	long preclick_vol = vol;
	do {
		XEvent event;
		XNextEvent(dpy, &event);
		const long currentvolume = vol;
		/* draw the screen */
		if (event.type == Expose) {
			XClearWindow(dpy, window);
			drw_setscheme(drw, scheme[SchemeNorm]);
			drw_rect(drw, 0, 0, width, height, 1, 1);
			drw_setscheme(drw, scheme[SchemeHidNorm]);
			drw_rect(drw, bar_x, bar_y, bar_w, bar_h, 1, 0);
			drw_setscheme(drw, scheme[SchemeNorm]);

			const int pct = (int)((vol-min)*100/range);
			const int pctfilled = bar_h * pct / 100;
			const int fill_y = bar_y + bar_h - pctfilled;
			drw_rect(drw, bar_x, fill_y, bar_w, pctfilled, 1, 0);

			char pcttext[5];
			snprintf(pcttext, sizeof(pcttext), "%d%%", pct);
			drw_text(drw, pcttext_x, pcttext_y,
							pcttext_w, pcttext_h, 0, pcttext, 0, 0);
			if (muted < 0)
				drw_setscheme(drw, scheme[SchemeHidNorm]);
			drw_rect(drw, mutebox_x, mutebox_y, mutebox_w, mutebox_w, !muted, 0);
			drw_text(drw, mutetext_x, mutetext_y,
							mutetext_w, mutetext_h, 0, "mute", 0, 0);
			drw_map(drw, window, 0, 0, width, height);
		}
		/* keyboard */
		else if (event.type == KeyPress) {
			int handled = 1;
			switch(XLookupKeysym(&event.xkey, 0)) {
				case XK_Home:
					vol = max;
					break;
				case XK_Page_Up:
					vol += step;
					break;
				case XK_Up:
					vol += tick;
					break;
				case XK_Down:
					vol -= tick;
					break;
				case XK_Page_Down:
					vol -= step;
					break;
				case XK_End:
					vol = min;
					break;
				default:
					handled = 0;
					break;
			}
			/* destroy slider on extraneous keypresses */
			if (!handled)
				break;
		}
		/* mouse */
		else if (event.type == ButtonPress) {
			/* mwheel down */
			if (event.xbutton.button == Button4)
				vol += tick;
			/* mwheel up */
			else if (event.xbutton.button == Button5)
				vol -= tick;
			/* destroy slider on click not within slider */
			else if (event.xbutton.x < 0 || event.xbutton.y < 0 ||
								event.xbutton.x > width || event.xbutton.y > height)
				break;
			/* no-op, not a left click */
			else if (event.xbutton.button != Button1)
				;
			/* within the mute button */
			else if (muted >= 0 &&
					event.xbutton.x >= mutebox_x &&
					event.xbutton.x <= mutebox_x + mutebox_w &&
					event.xbutton.y >= mutebox_y &&
					event.xbutton.y <= mutebox_y + mutebox_w) {
				muted = !muted;
				const int err = snd_mixer_selem_set_playback_switch_all(elem, muted);
				if (err < 0) {
					fprintf(stderr, "ALSA mixer operation failed: %s\n", snd_strerror(err));
					break;
				}
				XClearArea(dpy, window, 0, 0, 0, 0, True);
			}
			/* within the slider bar */
			else if (event.xbutton.x >= bar_x &&
								event.xbutton.x <= bar_x + bar_w &&
								event.xbutton.y >= bar_y &&
								event.xbutton.y <= bar_y+bar_h) {
				dragging = 1;
				preclick_vol = vol;
				vol = slider_value(event.xbutton.y, bar_y, bar_h, min, max);
			}
		}
		/* drag slider */
		else if (event.type == MotionNotify && dragging) {
			/* went outside of the slider, release drag */
			if (event.xbutton.x < 0 || event.xbutton.y < 0 ||
					event.xbutton.x > width || event.xbutton.y > height) {
				dragging = 0;
				/* restore volume to previous value */
				vol = preclick_vol;
			}
			else {
				vol = slider_value(event.xmotion.y, bar_y, bar_h, min, max);
			}
		}
		/* ensure we're not dragging */
		else if (event.type == ButtonRelease) {
			dragging = 0;
		}
		/* clamp volume into range and adjust as-needed */
		if (vol > max)
			vol = max;
		if (vol < min)
			vol = min;
		if (vol != currentvolume) {
			const int err = snd_mixer_selem_set_playback_volume_all(elem, vol);
			if (err < 0) {
				fprintf(stderr, "ALSA mixer operation failed: %s\n", snd_strerror(err));
				break;
			}
			XClearArea(dpy, window, 0, 0, 0, 0, True);
			/*
			#if !BAR_ALSAICON_PATCH
			*/
			update_alsatext();
			drawbars();
			/*
			#endif // BAR_ALSAICON_PATCH
			*/
		}
	}while(1);

	XUngrabKeyboard(dpy, CurrentTime);
	XUngrabPointer(dpy, CurrentTime);
	XDestroyWindow(dpy, window);
}
#endif // BAR_ALSASLIDER_PATCH
