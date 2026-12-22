long
slider_value(int y, int top, int height, long min, long max)
{
	if (y < top) y = top;
	if (y > top+height) y = top+height;
	return max - ((long)(y-top)*(max-min)+height/2)/height;
}

void
run_slider(int x, int y, slider_settings *slider)
{
	const long range = slider->max - slider->min;
	const long step = range / 10;
	const long tick = range / 100;
	const int pad = 5;
	const int borderwidth = 0;
	unsigned int len, pct_w[3], pct_h, chk_w=0, chk_h=0;

	if (slider->chkbox_text) {
		len = (unsigned int)strlen(slider->chkbox_text);
		drw_font_getexts(drw->fonts, slider->chkbox_text, len, &chk_w, &chk_h);
	}
	/* pct text will either be 0-9%, 10-99%, or 100%, centering differently */
	drw_font_getexts(drw->fonts, "9%", 2, &pct_w[0], &pct_h);
	drw_font_getexts(drw->fonts, "99%", 3, &pct_w[1], &pct_h);
	drw_font_getexts(drw->fonts, "999%", 4, &pct_w[2], &pct_h);

	const int width = (int)(chk_w > pct_w[2])? chk_w + pad * 2: pct_w[2] + pad * 2;
	const int slider_w = (int)(pct_w[2] / 3);
	const int slider_h = slider_w * 8;
	const int slider_x = (width - slider_w) / 2;
	const int slider_y = pad;
	const int pct_x[3] = {
		(width - pct_w[0]) / 2,
		(width - pct_w[1]) / 2,
		(width - pct_w[2]) / 2
	};
	const int pct_y = slider_y + slider_h + pad;
	const int box_w = slider_w;
	const int box_x = slider_x;
	const int box_y = pct_y + pct_h + pad;
	const int chk_x = (width - chk_w)/2;
	const int chk_y = box_y + box_w + pad;
	const int height = (slider->chkbox_fn)? chk_y + chk_h + pad : pct_y + pct_h + pad;

	x -= width / 2;
	if (x < 0)
		x = 0;

	if (x + width > selmon->mx + selmon->mw)
		x = selmon->mx + selmon->mw - width;

	#if BAR_BORDER_PATCH
	y = (topbar)?
		y + borderpx + barborderpx :
		height + borderpx + barborderpx;
	#else
	y = (topbar)?
		y + borderpx * 2 :
		y - height + borderpx * 2;
	#endif // BAR_BORDER_PATCH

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

	XMapWindow(dpy, window);
	XSelectInput(dpy, window, ExposureMask | ButtonPressMask |
	              ButtonReleaseMask | PointerMotionMask | KeyPressMask);
	XGrabPointer(dpy, window, True,
	              ButtonPressMask | PointerMotionMask | ButtonReleaseMask,
	              GrabModeAsync, GrabModeAsync, None, None, CurrentTime);
	XGrabKeyboard(dpy, window, True, GrabModeAsync, GrabModeAsync, CurrentTime);
	XMapRaised(dpy, window);

	int dragging = 0;
	long preclick_val = *slider->val;
	do {
		XEvent event;
		XNextEvent(dpy, &event);
		const long currentval = *slider->val;
		if (event.type == Expose) {
			XClearWindow(dpy, window);
			drw_setscheme(drw, scheme[SchemeNorm]);
			drw_rect(drw, 0, 0, width, height, 1, 1);

			drw_setscheme(drw, scheme[SchemeHidNorm]);
			drw_rect(drw, slider_x, slider_y, slider_w, slider_h, 1, 0);

			drw_setscheme(drw, scheme[SchemeNorm]);
			const int pct = (int)((currentval - slider->min) * 100 / range);
			const int pctfilled = slider_h * pct / 100;
			const int fill_y = slider_y + slider_h - pctfilled;
			drw_rect(drw, slider_x, fill_y, slider_w, pctfilled, 1, 0);

			char pcttext[5];
			snprintf(pcttext, sizeof(pcttext), "%d%%", pct);
			if (pct < 10)
				drw_text(drw, pct_x[0], pct_y, pct_w[0], pct_h, 0, pcttext, 0, 0);
			else if (pct < 100)
				drw_text(drw, pct_x[1], pct_y, pct_w[1], pct_h, 0, pcttext, 0, 0);
			else
				drw_text(drw, pct_x[2], pct_y, pct_w[2], pct_h, 0, pcttext, 0, 0);
			if (slider->chkbox_fn) {
				drw_rect(drw, box_x, box_y, box_w, box_w, !(*slider->chkbox), 0);
				drw_text(drw, chk_x, chk_y, chk_w, chk_h, 0, slider->chkbox_text, 0, 0);
			}
			drw_map(drw, window, 0, 0, width, height);
		}
		else if (event.type == KeyPress) {
			int handled = 1;
			switch(XLookupKeysym(&event.xkey, 0)) {
			case XK_Home:
				*slider->val = slider->max;
				break;
			case XK_Page_Up:
				*slider->val += step;
				break;
			case XK_Up:
				*slider->val += tick;
				break;
			case XK_Down:
				*slider->val -= tick;
				break;
			case XK_Page_Down:
				*slider->val -= step;
				break;
			case XK_End:
				*slider->val = slider->min;
				break;
			/* destroy slider on extraneous keypresses */
			default:
				handled = 0;
				break;
			}
			if (!handled)
				break;
		}
		else if (event.type == ButtonPress) {
			/* mwheel down */
			if (event.xbutton.button == Button4)
				*slider->val += tick;
			/* mwheel up */
			else if (event.xbutton.button == Button5)
				*slider->val -= tick;
			/* destroy slider on click not within slider */
			else if (event.xbutton.x < 0 || event.xbutton.y < 0 ||
			          event.xbutton.x > width || event.xbutton.y > height)
				break;
			/* NOOP: not a left click */
			else if (event.xbutton.button != Button1)
				;
			/* within the checkbox */
			else if (slider->chkbox_fn &&
			          event.xbutton.x >= box_x &&
			          event.xbutton.x <= box_x + box_w &&
			          event.xbutton.y >= box_y &&
			          event.xbutton.y <= box_y + box_w) {
				if (slider->chkbox_fn())
					break;
				XClearArea(dpy, window, 0, 0, 0, 0, True);
			}
			/* within the slider's bar */
			else if (event.xbutton.x >= slider_x &&
			          event.xbutton.x <= slider_x + slider_w &&
			          event.xbutton.y >= slider_y &&
			          event.xbutton.y <= slider_y + slider_h) {
				dragging = 1;
				preclick_val = *slider->val;
				*slider->val = slider_value(event.xbutton.y, slider_y, slider_h, slider->min, slider->max);
			}
		}
		/* drag */
		else if (event.type == MotionNotify && dragging) {
			/* release drag if position goes OOB to the left or right */
			if (event.xbutton.x + pad < 0 || event.xbutton.x - pad > width) {
				dragging = 0;
				/* restore prior value when releasing in this case */
				*slider->val = preclick_val;
			}
			else {
				*slider->val = slider_value(event.xmotion.y, slider_y, slider_h, slider->min, slider->max);
			}
		}
		/* otherwise we're not dragging */
		else if (event.type == ButtonRelease) {
			dragging = 0;
		}
		if (*slider->val > slider->max)
			*slider->val = slider->max;
		if (*slider->val < slider->min)
			*slider->val = slider->min;
		if (*slider->val != currentval) {
			if (slider->val_fn(currentval))
				break;
			XClearArea(dpy, window, 0, 0, 0, 0, True);
		}
	}while(1);

	XUngrabKeyboard(dpy, CurrentTime);
	XUngrabPointer(dpy, CurrentTime);
	XDestroyWindow(dpy, window);
}
