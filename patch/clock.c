int width_clock(Bar *bar, BarArg *a) {
	return TEXTWM(clocktext);
}
int draw_clock(Bar *bar, BarArg *a) {
	int x = 0;
	if (atomic_load(&runclock)) {
		pthread_mutex_lock(&clocklock);
		x = drw_text(drw, a->x, a->y, a->w, a->h, lrpad/2, clocktext, 0, True);
		pthread_mutex_unlock(&clocklock);
	}
	return x;
}
int click_clock(Bar *bar, Arg *arg, BarArg *a) {
	return ClkClockText;
}
void *updateclock(void *arg) {
	(void)arg;
	/* we lock the clocktext */
	pthread_mutex_lock(&clocklock);
	/* timestr gets our current time string during update checks */
	char *timestr = malloc(sizeof(clocktext));
	*timestr = '\0';
	/* clocktext is what is printed on the bar, we need to use strcmp below */
	strcpy(clocktext, "dwm");

	while (atomic_load(&runclock)) {
		time_t now = time(NULL);
		struct tm tm;
		if (now != (time_t)-1 && localtime_r(&now, &tm) != NULL) {
			/* the current time goes into timestr */
			strftime(timestr, 32, strftime_format, &tm);
			/* if it is not the same as clocktext then update clocktext */
			if (strcmp(timestr, clocktext)) {
				strcpy(clocktext, timestr);
				pthread_mutex_unlock(&clocklock);
				drawbars();
				pthread_mutex_lock(&clocklock);
			}
		}

		struct timespec deadline;
		clock_gettime(CLOCK_REALTIME, &deadline);
		deadline.tv_sec += clockthreadfrequency;
		while (atomic_load(&runclock)) {
			const int ret = pthread_cond_timedwait(&wakeclock, &clocklock, &deadline);
			/* clockthreadfrequency seconds have elapsed */
			if (ret == ETIMEDOUT)
				break;
			/* the mutex is robust, so this could potentially happen */
			if (ret == EOWNERDEAD) {
				/* kill the clock */
				atomic_store(&runclock, false);
				break;
			}
			/* any other reason for waking, including signal, recheck condition */
		}
	}
	pthread_mutex_unlock(&clocklock);
	free(timestr);

	return NULL;
}
