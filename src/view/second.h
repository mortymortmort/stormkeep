/* second.h - the iPhone's map by the unit's own decoder and scaler: see second.c */
#pragma once
#include "unit.h"
#include "../h264/decoder.h"
/* any thread */
int second_may(void);                                  /* may it be tried? Asked before the iPhone is told how large its map is to be */
void second_begin(const u32 part[4]);                  /* the map is as large as CarPlay's picture, and the iPhone draws in this part of it: x, y, width, height */
void second_end(void);
void second_opens(void);                               /* right before the decoder is opened for CarPlay */
void second_opened(int well);                          /* and right after */
void second_closed(void);                              /* it was closed, and all went well */
void second_tick(u32 t);                               /* again and again, on a thread that always runs: how long has it gone well? */
/* gauge.c's thread */
int gauge_urgency(void);                               /* in gauge.c: how urgent it is now */
enum { SECOND_OFF, SECOND_TRIES, SECOND_RUNS };        /* TRIES: the processor draws, and what the chips make of it is looked at now and then; RUNS: they draw it, and the processor does not even decode it */
int second_state(void);
void second_here(void *event);                         /* this thread's event */
unsigned second_give(const u8 *sets, u32 nsets, const u8 *p, u32 n, int is_whole, u32 came);      /* lengths in front of the units. Gives the picture's number; 0: the unit's decoder does not have it */
void second_missed(void);                              /* a picture was left out */
void second_lost(void);                                /* the processor has to go on */
int second_wants_whole(void);
int second_closed_for_all(void);                       /* the unit's decoder is not there for CarPlay's own picture either: the camera, for one */
int second_alive(void);                                /* RUNS: and the decoder still has the video */
void second_check(const soft_picture *p, unsigned number);      /* our own drawing of that picture, GAUGE_W x GAUGE_H */
int second_new(void);                                  /* RUNS: there is a picture that has not been drawn */
int second_moved(void);                                /* RUNS: the map has moved on since the last picture, so that one is to be drawn again, moved */
int second_soon(void);                                 /* and that may be so again in a moment */
int second_own(void);                                  /* why there are none, OWN_ */
enum { OWN_NOT, OWN_GO, OWN_STILL, OWN_LEARNS, OWN_WIDE, OWN_TURNS, OWN_SLOW, OWN_REFUSED, OWN_SOLID };      /* NOT: not asked for, or the chips do not draw */
unsigned second_made(void);                            /* pictures of our own so far */
int second_draw(u32 *came);                            /* gives DRAW_ */
int second_stalls(void);                               /* RUNS: many pictures went in, and none was drawn */
void second_log(void);
/* the display's own test, any thread: for some seconds the map that is there goes up and down by itself, one dot for each refresh, also in a parked car. So it shows what this display takes, whatever the iPhone sends */
void second_test(void);
enum { TEST_NONE = 0, TEST_RUNS = -1, TEST_NO_CHIPS = -2, TEST_NOT_QUICK = -3, TEST_FAILED = -4, TEST_WAITS = -5 };      /* more than 0: so many pictures a second were shown */
int second_gone(void);                                 /* 1: they do not, until the next start at least */
extern volatile int second_no_size;                    /* 1: the chips did not draw the map with letters of another size: resize.c takes the usual size again */
int second_proven(void);                              /* 1: the chips have drawn the map for a while without trouble, in this version */
int second_tested(void);
const char *second_test_note(u32 now);                 /* for the driver display: what the test does, and for a while how it ended; 0: nothing */
void second_test_tick(void);                           /* gauge.c's thread */
