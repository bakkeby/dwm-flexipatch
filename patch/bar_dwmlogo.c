int width_dwmlogo(Bar *bar, BarArg *a) {
	return dwmlogowidth;
}

int draw_dwmlogo(Bar *bar, BarArg *a) {
	const int x = a->x;
	/* draw dwm logo */
	/* we use factor to scale the strokes of the minimum logo:
	 *        #
	 *        #
	 *     #### # #####
	 *     #  # # # # #
	 *     ######## # #
	 */
	const int wfactor = dwmlogowidth/12, hfactor = dwmlogoheight/5;
	const int factor = (wfactor<=hfactor)? wfactor : hfactor;
	/* macro to drw_rect using padding and factor with x, y, w, h */
	DWMLOGOSTROKE(x   , 2, 1, 3);
	DWMLOGOSTROKE(x+1 , 2, 2, 1);
	DWMLOGOSTROKE(x+1 , 4, 7, 1);
	DWMLOGOSTROKE(x+3 , 0, 1, 4);
	DWMLOGOSTROKE(x+5 , 2, 1, 2);
	DWMLOGOSTROKE(x+7 , 2, 1, 2);
	DWMLOGOSTROKE(x+8 , 2, 3, 1);
	DWMLOGOSTROKE(x+9 , 3, 1, 2);
	DWMLOGOSTROKE(x+11, 2, 1, 3);
	return x+dwmlogowidth;
}

int click_dwmlogo(Bar *bar, Arg *arg, BarArg *a) {
	return ClkLogo;
}
