/* cover.h - a small picture out of a JPEG, see cover.c */
#pragma once
enum { COVER = 32, COVER_SQUARES = 160, COVER_ROOM = 3 * COVER_SQUARES * COVER_SQUARES };      /* so many dots at each side; the largest picture is 1280 dots wide and high; so many shorts are needed for the work */
int cover_decode(const unsigned char *d, unsigned n, short *room, unsigned *to);      /* to: COVER x COVER dots, blue first. 0: it is none that can be read, and `to` is as it was */
