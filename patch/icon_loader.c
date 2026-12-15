uint32_t premultiply_alpha(uint32_t p)
{
	uint8_t a = p >> 24u;
	uint32_t rb = (a * (p & 0xFF00FFu)) >> 8u;
	uint32_t g = (a * (p & 0x00FF00u)) >> 8u;
	return (rb & 0xFF00FFu) | (g & 0x00FF00u) | (a << 24u);
}

Picture get_fileicon_imlib(const char *path, unsigned int *picw, unsigned int *pich)
{
	Imlib_Image image;
	DATA32 *data;
	uint32_t *pixels;
	int w, h;
	unsigned int icw, ich;
	size_t i, count;
	Picture icon;

	image = imlib_load_image(path);
	if (!image)
		return None;

	imlib_context_set_image(image);
	w = imlib_image_get_width();
	h = imlib_image_get_height();
	count = (size_t)w * (size_t)h;

	if (w < 1 || h < 1 ||
			(size_t)w > SIZE_MAX / (size_t)h ||
			count > SIZE_MAX / sizeof(uint32_t)) {
			imlib_free_image();
		return None;
	}

	data = imlib_image_get_data_for_reading_only();
	if (!data) {
		imlib_free_image();
		return None;
	}

	pixels = ecalloc(count, sizeof(uint32_t));
	for (i=0;i<count;++i) {
		pixels[i] = premultiply_alpha(data[i]);
	}

	if (w <= h) {
		icw = (unsigned int)((uint64_t)w * ICONSIZE / h);
		ich = ICONSIZE;
	}
	else {
		icw = ICONSIZE;
		ich = (unsigned int)((uint64_t)h * ICONSIZE / w);
	}
	if (!icw) icw = 1;
	if (!ich) ich = 1;
	*picw = icw;
	*pich = ich;

	icon = make_resized_icon(drw, (char*)pixels,
													(unsigned int)w, (unsigned int)h, icw, ich);

	free(pixels);
	imlib_free_image();

	return icon;
}

Picture
get_fileicon(const char *path, unsigned int *picw, unsigned int *pich)
{
	if (!path)
		return None;
	struct stat stbuf;
	if (stat(path, &stbuf) == -1 || S_ISDIR(stbuf.st_mode) || strlen(path) <= 2) {
		fprintf(stderr, "get_fileicon: not a file: %s\n", path);
		return None; /* not a file or empty */
	}
	Picture icon = None;
#if 1
	icon = get_fileicon_imlib(path, picw, pich);
	if (icon != None)
		return icon;
#endif // IMLIB
#if 0
/* FARBFELD */
#endif // FARBFELD
	return icon;
}

Picture
get_netwmicon(Window win, unsigned int *picw, unsigned int *pich)
{
	int format;
	unsigned long n, extra, *p = NULL;
	Atom real;

	if (XGetWindowProperty(dpy, win, netatom[NetWMIcon], 0L, LONG_MAX, False, AnyPropertyType,
						   &real, &format, &n, &extra, (unsigned char **)&p) != Success)
		return None;
	if (n == 0 || format != 32) { XFree(p); return None; }

	unsigned long *bstp = NULL;
	uint32_t w, h, sz;
	{
		unsigned long *i; const unsigned long *end = p + n;
		uint32_t bstd = UINT32_MAX, d, m;
		for (i = p; i < end - 1; i += sz) {
			if ((w = *i++) >= 16384 || (h = *i++) >= 16384) { XFree(p); return None; }
			if ((sz = w * h) > end - i) break;
			if ((m = w > h ? w : h) >= ICONSIZE && (d = m - ICONSIZE) < bstd) { bstd = d; bstp = i; }
		}
		if (!bstp) {
			for (i = p; i < end - 1; i += sz) {
				if ((w = *i++) >= 16384 || (h = *i++) >= 16384) { XFree(p); return None; }
				if ((sz = w * h) > end - i) break;
				if ((d = ICONSIZE - (w > h ? w : h)) < bstd) { bstd = d; bstp = i; }
			}
		}
		if (!bstp) { XFree(p); return None; }
	}

	if ((w = *(bstp - 2)) == 0 || (h = *(bstp - 1)) == 0) { XFree(p); return None; }

	uint32_t icw, ich;
	if (w <= h) {
		ich = ICONSIZE; icw = w * ICONSIZE / h;
		if (icw == 0) icw = 1;
	}
	else {
		icw = ICONSIZE; ich = h * ICONSIZE / w;
		if (ich == 0) ich = 1;
	}
	*picw = icw; *pich = ich;

	uint32_t i, *bstp32 = (uint32_t *)bstp;
	for (sz = w * h, i = 0; i < sz; ++i) bstp32[i] = premultiply_alpha(bstp[i]);

	Picture ret = make_resized_icon(drw, (char *)bstp, w, h, icw, ich);
	XFree(p);

	return ret;
}

Picture
make_resized_icon(Drw *drw, char *src, unsigned int srcw, unsigned int srch, unsigned int dstw, unsigned int dsth) {
	Pixmap pm;
	Picture pic;
	GC gc;

	if (srcw <= (dstw << 1u) && srch <= (dsth << 1u)) {
		XImage img = {
			srcw, srch, 0, ZPixmap, src,
			ImageByteOrder(drw->dpy), BitmapUnit(drw->dpy), BitmapBitOrder(drw->dpy), 32,
			32, 0, 32,
			0, 0, 0
		};
		XInitImage(&img);

		pm = XCreatePixmap(drw->dpy, drw->root, srcw, srch, 32);
		gc = XCreateGC(drw->dpy, pm, 0, NULL);
		XPutImage(drw->dpy, pm, gc, &img, 0, 0, 0, 0, srcw, srch);
		XFreeGC(drw->dpy, gc);

		pic = XRenderCreatePicture(drw->dpy, pm, XRenderFindStandardFormat(drw->dpy, PictStandardARGB32), 0, NULL);
		XFreePixmap(drw->dpy, pm);

		XRenderSetPictureFilter(drw->dpy, pic, FilterBilinear, NULL, 0);
		XTransform xf;
		xf.matrix[0][0] = (srcw << 16u) / dstw; xf.matrix[0][1] = 0; xf.matrix[0][2] = 0;
		xf.matrix[1][0] = 0; xf.matrix[1][1] = (srch << 16u) / dsth; xf.matrix[1][2] = 0;
		xf.matrix[2][0] = 0; xf.matrix[2][1] = 0; xf.matrix[2][2] = 65536;
		XRenderSetPictureTransform(drw->dpy, pic, &xf);
	} else {
		Imlib_Image origin = imlib_create_image_using_data(srcw, srch, (DATA32 *)src);
		if (!origin) return None;
		imlib_context_set_image(origin);
		imlib_image_set_has_alpha(1);
		Imlib_Image scaled = imlib_create_cropped_scaled_image(0, 0, srcw, srch, dstw, dsth);
		imlib_free_image_and_decache();
		if (!scaled) return None;
		imlib_context_set_image(scaled);
		imlib_image_set_has_alpha(1);

		XImage img = {
		    dstw, dsth, 0, ZPixmap, (char *)imlib_image_get_data_for_reading_only(),
		    ImageByteOrder(drw->dpy), BitmapUnit(drw->dpy), BitmapBitOrder(drw->dpy), 32,
		    32, 0, 32,
		    0, 0, 0
		};
		XInitImage(&img);

		pm = XCreatePixmap(drw->dpy, drw->root, dstw, dsth, 32);
		gc = XCreateGC(drw->dpy, pm, 0, NULL);
		XPutImage(drw->dpy, pm, gc, &img, 0, 0, 0, 0, dstw, dsth);
		imlib_free_image_and_decache();
		XFreeGC(drw->dpy, gc);

		pic = XRenderCreatePicture(drw->dpy, pm, XRenderFindStandardFormat(drw->dpy, PictStandardARGB32), 0, NULL);
		XFreePixmap(drw->dpy, pm);
	}

	return pic;
}

void
draw_icon(Drw *drw, int x, int y, unsigned int w, unsigned int h, Picture pic)
{
	if (!drw)
		return;
	XRenderComposite(drw->dpy, PictOpOver, pic, None, drw->iconpic, 0, 0, 0, 0, x, y, w, h);
}

void
free_clienticon(Client *c)
{
	if (c->icon != None) {
		XRenderFreePicture(dpy, c->icon);
		c->icon = None;
	}
}

void
update_netwmicon(Client *c)
{
	free_clienticon(c);
	c->icon = get_netwmicon(c->win, &c->icw, &c->ich);
}
