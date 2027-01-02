/* unit.h - what the files of Nemoview share. Everything here is C; the window is C++ (shell.cpp). */
#pragma once
#include <ihu/ihu.h>
#include "util.h"
#include "rate.h"
#ifdef __cplusplus
extern "C" {
#endif

/* ---- log.c ---- */
enum { LOG_ERROR, LOG_INFO, LOG_DETAIL };
void log_start(void);                                  /* data\out\view-NNNN.log */
void log_run(void);                                    /* the thread that writes it */
int log_is_open(const wchar_t *name);
void log_sync(void);                                   /* waits until everything is on the disk: before a step that may end badly */
void log_line(int level, const char *f, ...);          /* from any thread, never waits for the disk */
int log_report(char *to, int room);                    /* log.c: what matters of the log, the newest first, for the page */
#define LOGE(...) log_line(LOG_ERROR, __VA_ARGS__)
#define LOG(...) log_line(LOG_INFO, __VA_ARGS__)
#define LOGD(...) log_line(LOG_DETAIL, __VA_ARGS__)
/* ---- trace.c: the way of each picture, for the log ---- */
enum { PATH_CAME, PATH_IN, PATH_OUT, PATH_SKIPPED, PATH_DRAW, PATH_SEEN, PATH_FINGER, PATH_WINDOW, PATH_DISK, PATH_DISK_DONE, PATH_BACK, PATH_WAY, PATH_DRAW_OLDER, PATH_UNEVEN };      /* it has come from the iPhone; gone into the
                                                        * decoder; come out of it; made way for a newer one; is drawn; is on the screen. A finger; our own window is drawn; the log is written to the disk. BACK: the call into the
                                                        * decoder has come back; WAY: another way of drawing, see ways.c; DRAW_OLDER: like DRAW, but not the newest one; UNEVEN: right
                                                        * after SEEN, the movement up to that one was too short or too long for the time it took, see ways.c */
void trace(int what);                                  /* from any thread, never waits */
void trace_stamp(const void *eight);                   /* the time that comes with a picture, before PATH_CAME */
void trace_size(unsigned bytes);                       /* of the same picture */
void trace_watch(unsigned now, int last);              /* judges and writes; the car's thread */
static inline unsigned screen_steps(unsigned ms) { enum { REFRESHES = 60 }; return (ms * REFRESHES + 500) / 1000; }      /* how many refreshes of the screen that is */
/* ---- ways.c: which picture is drawn next, and when; and how evenly the movement goes on with that ----
 * NEWEST: the newest one, at once. SECOND: the second one after the last, so that each step of the movement is as long as the others. ORDER: each one, in their order; for direct.c, which is quick
 * enough for that. */
enum { WAY_NEWEST, WAY_SECOND, WAY_ORDER, WAYS };
int ways_now(void);
void ways_change(int to);
void ways_end(void);
void ways_anew(void);
void ways_in(unsigned came, unsigned due);             /* a picture goes into the decoder: when it came, when it is to be seen (the same: not known) */
void ways_refused(void);
unsigned ways_out(unsigned now);                       /* one comes out: its number */
void ways_seen(unsigned no, unsigned now);
int ways_many(unsigned now);                           /* 1: more come out of the decoder than with a map */
/* ---- direct.c: a picture straight into the display ---- */
enum { DIRECT_NOT, DIRECT_REFUSED, DIRECT_SOON, DIRECT_ON, DIRECT_SLOW };      /* REFUSED: tried, and it is not to be; SOON: it is compared first; SLOW: it works, but not for each refresh of the screen */
extern volatile int direct_state;
void direct_want(int on);                              /* any thread, at any time */
/* All others by the thread that draws. `ours`: is the plane still up, and nothing on its way to take it down? With 1 the display itself is asked as well: the camera takes it without a word */
typedef int (*plane_ours)(int closely);
void direct_begin(void);                               /* before the first picture of a renderer */
void direct_end(void);                                 /* after the last one: how it went goes into the log */
/* a picture lies at `at`. readable: may so many bytes be read there? */
void direct_check(void *renderer, unsigned at, int (*readable)(const u8 *, u32), plane_ours ours);      /* the renderer has just taken that one: is it the same directly? */
int direct_draw(void *renderer, unsigned at, plane_ours ours);      /* 1: it is seen at the next refresh; 0: the renderer is to draw it; -1: the plane has gone meanwhile, and so the picture is of no use */
unsigned direct_rest(void);                            /* so many ms after the last one a draw is to begin that is to be seen at the refresh after the next; 0: the renderer draws */
unsigned direct_seen(plane_ours ours);                 /* waits for that. When it was; 0: it is not known */
/* ---- box.c: what was done last, for after a restart of the unit ---- */
void box_start(void);                                  /* tells how the last run ended; data\box.log */
void box_run(void);                                    /* a thread with a sign of life */
void box_step(const char *f, ...);                     /* a line for the log that is on the disk when this returns: before a step that may end badly */
void box_end(void);                                    /* this run ends properly */
enum { SEEN_VIEW, SEEN_CAR, SEEN_DECODER, SEEN_GRAPH, SEEN_ALL };
extern volatile u32 box_seen[SEEN_ALL];                /* when these threads last went round */
#define SEEN(who) (box_seen[who] = GetTickCount())
#define STEP_SHOWS "CarPlay is to be shown"            /* the step that begins each picture */
extern char box_last[200];
void carplay_both_ended(void);                         /* the decoder is closed, and all went well */
extern int box_end_was;                                /* how the last run ended. BROKE_OFF: badly, or it cannot be told; IN_PICTURE: badly, and CarPlay's picture was up or on its way */
enum { BOX_WELL, BOX_BROKE_OFF, BOX_IN_PICTURE };
extern volatile unsigned box_slept;                    /* how often the unit has slept while the app was open */

extern const wchar_t *g_data;                          /* "...\0x000000CA\data\" */
extern wchar_t g_out[300];                             /* "...\0x000000CA\data\out" */
extern wchar_t g_base[260];                            /* "...\0x000000CA\" */

typedef struct { int cs[8]; } lock;                    /* CRITICAL_SECTION */
#define lock_init(l) InitializeCriticalSection(l)
#define lock_in(l) EnterCriticalSection(l)
#define lock_out(l) LeaveCriticalSection(l)
void thread_urgency(int priority);                     /* of the thread that calls it */
int processors(void);                                  /* how many cores Windows uses; 0: it does not say */
void processors_busy(char *to, int size);
typedef struct { DWORD size, usage, id, heap, module, threads, parent; LONG priority; DWORD flags; wchar_t exe[260]; DWORD base, key; } process_entry;      /* PROCESSENTRY32 of toolhelp.dll */
void log_programs(void);                               /* load.c: which programs, and which of their threads, had the processor since this was asked last. Nothing is changed. On one thread only */
HANDLE thread_start(const char *name, DWORD (*fn)(void *), void *arg, DWORD stack, int priority);     /* 251: normal; smaller is more urgent */
void *dll_function(HANDLE dll, const char *name);      /* with a line in the log if it is not there */
HANDLE dll_load(const char *name);
extern void *(*copy_fast)(void *, const void *, size_t);    /* the unit's own memcpy */
void touch_stack(int pages);                           /* before a function with large frames runs on a thread */

/* ---- carplay.c ---- */
enum { FULL_X = 10, FULL_Y = 56, FULL_W = 748, FULL_H = 856 };       /* the place an app gets in full view */
enum { HIGH_W = 940, HIGH_H = 1080, MID_W = 880, MID_H = 1008 };      /* more points for the same place, see high_size in carplay.c */
enum { LINK_RIVAL = -3, LINK_OTHER, LINK_CLOSED, LINK_NONE, LINK_READY, LINK_PHONE };
enum { LIVE_NOT_BACK = -5, LIVE_NO_DECODER, LIVE_NO_PICTURE, LIVE_NO_ANSWER, LIVE_NO_RING, LIVE_NO, LIVE_ASKED, LIVE_YES, LIVE_REJOIN };      /* REJOIN: the iPhone connects once more, for the full size; NOT_BACK: it did not */
enum { SHOW_NOT, SHOW, SHOW_UNASKED };                 /* UNASKED: the page wants it by itself, without a tap */
extern volatile int carplay_link;                      /* the unit's CarPlay program: not the one we know, cannot be reached, not found yet, there, there with an iPhone */
extern volatile int carplay_size;                      /* 0: the unit's own; 1: ours from the next connection on; 2: ours; 3: the unit's own from the next connection on */
extern volatile int carplay_live;                      /* below 0: why it ended */
extern volatile int carplay_high;                      /* HIGH_: whether the iPhone is to send the finer picture. NOT: not on this unit; FAILED: off, as it did not go well */
enum { HIGH_NOT = -1, HIGH_OFF, HIGH_ON, HIGH_FAILED, HIGH_NO_MAP };      /* NO_MAP: off, as the driver map did not come with it */
void carplay_high_no_map(const char *why);             /* these two from resize_look */
void carplay_anew(void);                               /* the same, also if its size is right */
void carplay_rejoin(void);                             /* a connected iPhone is to connect once more, if that goes without the cable */
int map_middle(void);                                  /* 1: with High resolution and the driver map both are to have the size in the middle, see resize.c */
void map_piles_up(void);                               /* the pictures pile up before the decoder, which has both videos in the larger size */
extern volatile int fine_middle, fine_apart;                        /* 1: with High resolution the processor draws the driver map, see resize.c */
enum { SMOOTH_OFF, SMOOTH_WAITS, SMOOTH_NOT_YET, SMOOTH_ON, SMOOTH_HALF };      /* WAITS: another trial came first, so it begins the next time that CarPlay opens; NOT_YET: it was to begin, and has not; HALF: only each second picture */
extern volatile int carplay_smooth, carplay_best;      /* for the page: how direct drawing went since CarPlay was opened last, and the most pictures on the screen within a second */
extern volatile int carplay_direct;                    /* CHOICE_: the pictures go into the display directly, see direct.c. NOT: not on this unit; FAILED: off again, as it did not go well */
enum { CHOICE_NOT = -1, CHOICE_OFF, CHOICE_ON, CHOICE_FAILED };
void carplay_choose_direct(int on);                    /* from the next opening on. Kept for the next start */
void carplay_choose_high(int on);                      /* from the iPhone's next connection on. Kept for the next start */
extern volatile int carplay_again;                     /* 1: a connected iPhone can be made to connect once more, for another picture size, without the cable */
extern volatile int carplay_hold;                      /* why the page does not go into full view by itself now: 1 the camera or a call has the screen, 2 the last start ended badly; 0: nothing */
extern volatile int carplay_call;                      /* 1: a phone call goes on, as far as the menu or the iPhone's session tells */
extern volatile int carplay_unseen;                    /* 1: there is a picture, and the app keeps it off the screen, as it is not drawn for the place where CarPlay is now: that none is drawn is no fault */
extern volatile int carplay_covered;                   /* 1: the camera or a call has the screen, also after a start that ended badly */
extern volatile int carplay_x, carplay_y, carplay_w, carplay_h;      /* where the picture is. carplay_w 0: there is none */
int carplay_tell(char *to, int cap);                   /* one line about this unit and how reconnects have gone */
void carplay_start(int opened, int unasked);                        /* 1: somebody has opened the app, so that full view comes in some seconds */
int carplay_read(u32 at, void *to, u32 n);             /* DiPO.exe's memory, on the worker's thread only */
enum { SAY_RANGE, SAY_TRIP, SAY_ROAD, SAY_FORCE, SAY_TIRES, SAY_WARN, SAYS_ALL };
extern volatile char car_lines[SAYS_ALL][64];          /* car.c: what the car says, in words; empty: that is not known, or nothing that is turned on needs it */
void car_end(void);
enum { PRIVATE_PLACE = 2 };
extern volatile int log_private;                       /* log.c: a crash is noted without registers and stack meanwhile */
static inline void keep_private(int what, int on) { if (on) __sync_fetch_and_or(&log_private, what); else __sync_fetch_and_and(&log_private, ~what); }
void car_tick(u32 now);
void songs_forget(void);                               /* song.c: all that was learned about songs, also the file */
void call_look(u32 now, u32 from, u32 to);             /* song.c: the calls that DiPO.exe knows of */
u32 carplay_manager(void);                             /* where it has what leads to the song, see song.c; 0: not known on this unit */
extern volatile int carplay_sound;                     /* carplay.c: who has the sound, as the phone says: 1 it, 2 the car, 0 not known */
int second_report(char *to, int room);                 /* second.c: the same about the chips: whether they draw the map, and if not, why */
int car_report(char *to, int room);                    /* car.c: what is wanted of the car, and what it says */
void song_glance(u32 now);                             /* song.c: a skipped song is not missed. On the thread of carplay.c, as often as it comes round */
int song_report(char *to, int room);                   /* a line for the report: why there is a player on the display, or none */
void song_look(u32 now, int phone);                    /* song.c: on that thread, often */
void carplay_resize(void);                             /* the full size, for the next iPhone that connects; carplay_start does it too */
void carplay_show(int on);                             /* SHOW_: it is shown whenever the app is in full view, until SHOW_NOT or until it fails */
void carplay_full(int on);                             /* whether the app has a place where CarPlay may be: full view, or the open tile on the home screen */
enum { TILE_W = 748, TILE_H = 396 };                   /* what the iPhone draws for the tile: all of its width. The tile has 748 x 397 free (car logs) */
extern volatile u32 carplay_tile;                      /* where the picture is in the tile: x, and y above 16 bits; 0: it is in full view, at carplay_x, carplay_y. One word, as three threads read it */
void carplay_press(void);                              /* a finger has come down on the picture */
void carplay_end(void);                                /* before the program ends: the unit's own size again */
#define WRITE_AT_ONCE 0x80000000u                      /* FILE_FLAG_WRITE_THROUGH: for files that have to be there after a crash */
void carplay_closed(void);                             /* then, after video_end: the filters are gone, or video_failed says that they are not */

void set_start_codes(u8 *p, u32 n);                    /* in place of each unit's length */
/* ---- resize.c: the tests with the iPhone. One at a time ---- */
enum { RESIZE_CAR_ENDED = -7, RESIZE_OLD_ONE, RESIZE_NO_PICTURE, RESIZE_NO_ACCESS, RESIZE_NO_ROOM, RESIZE_SOMEONE_ELSE, RESIZE_OTHER_CAR, RESIZE_OFF, RESIZE_WAITS, RESIZE_READY, RESIZE_SWITCHING, RESIZE_SMALL, RESIZE_NO, RESIZE_MUTE, RESIZE_DONE };      /* below 0: why it ended by itself; the page has the words. NO: the iPhone said no; MUTE: it has not answered */
enum { MAP_ASKED = RESIZE_WAITS + 1, MAP_COMES, MAP_SHOWS, MAP_DONE, MAP_NONE };      /* the map test, whose first states are RESIZE_CAR_ENDED to RESIZE_WAITS as well, and the GAUGE_ ones below 0. ASKED: the iPhone was told of the driver display; SHOWS: its map is there. The last two: the test is over */
enum { RESIZE_FROZEN = RESIZE_CAR_ENDED - 6 };         /* no picture came any more after a change of the size, until the stream had begun anew. Below the GAUGE_ ones, as the page has one list for both tests */
extern volatile int resize_state;
extern volatile int map_state, map_pictures;
int map_says(void);                                    /* map_state, or that the car's map is not back */
extern volatile int resize_both;                       /* this iPhone was told the full size and a part of it. So its picture may have the size of the part, and that says nothing about what it was told. Until its session ends */
typedef struct {
  HANDLE dipo;
  u32 library;                                         /* where DipoClient.dll is in DiPO.exe; 0: not the one we know */
  int (*peek)(u32 at, void *to, u32 bytes), (*poke)(u32 at, const void *from, u32 bytes);
  int expected;                                        /* a cable is in, and full view waits for the picture */
  int covered;                                         /* the camera or a call has the screen */
  u32 pictures, keys;                                  /* how many of CarPlay's own pictures have come in this stream, and how many of them were whole */
} resize_car;
int resize_due(void);                                  /* resize_look has something to do */
int map_wide(void);                                    /* 1: the unit's decoder has the driver map, or is about to get it: both videos have one size then */
int resize_placed(void);                               /* 1: an iPhone that connects now hears of all that is wanted, or nothing is */
int resize_quick(void);                                /* and wants to do it often */
enum { SOUND_OFF, SOUND_WAITS, SOUND_ON, SOUND_OTHER_KIND, SOUND_FAILED = -1, SOUND_OTHER = -2 };      /* WAITS: for music to begin; OTHER_KIND: what plays is not of a kind that it can work on; OTHER: another unit */
extern volatile int sound_state;
void sound_choose(int what, int value);                /* sound.c: LOOK_TONE, LOOK_WIDE, LOOK_EVEN or LOOK_EQ and the next four, on the page's thread; the others on that of carplay.c */
void sound_look(const resize_car *c);
void sound_gone(void);
void sound_end(const resize_car *c);
void resize_look(const resize_car *c);                 /* on the thread of carplay.c, like the next two */
void resize_glance(u32 pictures, u32 keys);            /* between two of these, whenever carplay.c goes round: right after a change it looks closer. The two are as in resize_car */
int resize_stuck(void);                                /* 1, once: CarPlay's picture stands still, and its stream has to begin anew. On the thread of carplay.c, like resize_glance */
void resize_gone(void);                                /* DiPO.exe has ended */
void resize_end(void);                                 /* before the app ends; takes up to four seconds */
extern volatile int resize_damaged;                    /* 1: the library's settings were damaged while they waited, so its memory is, until the unit is restarted */
enum { RESIZE_BY_BUTTON = 2 };
void resize_turn(int which);                           /* the buttons on the page. 0: off; 1: the resize test; RESIZE_BY_BUTTON: with the iPhone's own button for the size instead of steps */
void map_turn(int on);                                 /* that of the map test */
extern volatile int map_keeps;                         /* "Keep driver display on": it begins with the app, and comes back by itself after a failure, see keep.h */
extern volatile int chips_best, chips_last, chips_made, chips_solid, chips_ms;      /* resize.c: how it went the last time that they drew */
extern volatile int map_chips;                         /* for the page: 1: the unit's video chips draw the map now */
extern volatile int map_made;                          /* for the page: how many of map_now were our own, see between.c */
extern volatile int map_refused;                       /* for the page: 1: the connection broke off each time that the map was offered, as with some wireless adapters: CarPlay goes on without it */
extern volatile int map_rate;                          /* pictures a second that the iPhone is asked for, see rate.h */
void map_choose_rate(int rate);                        /* from the page; it is kept, and counts from the next map test on */
void map_large(int on);                                /* "Large text", and it is kept */
extern volatile int map_told, map_now, map_best;       /* for the page: pictures a second that this iPhone was asked for at most, how many were shown in the last seconds, and the most so far */
void map_live(const rate_look *l);                     /* from gauge.c, each few seconds, also if nothing came */
void map_load(const rate_look *l);                     /* from gauge.c: how the last seconds went */
void map_keep(int on);                                 /* that switch */
void map_first(int careful);                           /* what the switch was at the last run. careful: the app has ended soon after its last start, so nothing begins by itself */
void map_zoom(int in);                                 /* 1: the iPhone's map shows less, and larger; 0: more, and smaller */
void resize_to(int small);                             /* a size by hand, instead of the test's own steps: the page's own two keys beside the iPhone's button */
extern volatile int pinch_state;                       /* of the pinch by itself: RESIZE_OFF, RESIZE_WAITS, RESIZE_READY, or why it has ended */
void pinch_turn(int on);                               /* two fingers in CarPlay, from the iPhone's next connection on: with the map and with the tile, and by itself while neither is on */
int pinch_on(void);
int pinch_told(void);                                  /* 1: this iPhone knows of two fingers */
void pinch_second(int down, int x, int y);             /* where the second one is, 0 to PINCH_MOST in the whole picture, while the car passes on the first. On any thread */
enum { PINCH_MOST = 32767 };
void tile_turn(int on);                                /* CarPlay is to go on in the tile, from the iPhone's next connection on. Ends the other tests, as they do with it */
int tile_on(void);
void tile_goes(int in_tile);                           /* the unit has moved the app: the iPhone is to draw for that place. On the page's thread */
int tile_fits(int in_tile);                            /* 1: what the iPhone sends now is drawn for that place */
int resize_covers(int x, int y);                       /* whether the page has something of its own at this place, counted from the corner of full view. On any thread */
void resize_seen(int yes);                             /* what the owner says it looked like */
void map_seen(int yes);
extern volatile int resize_home;                       /* counts the taps on our icon in CarPlay: the page is to come */
extern volatile int resize_full;                       /* and those on the iPhone's own button for the size, in the tile: full view is to come */
int resize_patient(void);                              /* the size was tapped for just now: a stream that ends may be about to begin again in the other size, by itself. On the thread of carplay.c */
enum { SMALL_HIGH = 480 };                             /* SMALL_H in resize.c */
extern volatile int resize_fills;                      /* while CarPlay is small the video plane is only as high as that, and the page is seen below it */
void resize_fill(int on);                              /* from the page; it is kept */
int resize_top(int w, int h);                          /* a picture of this size is only the part: it goes to the top of full view as it is, not into its middle and not over all of it */
/* ---- dim.c: our pictures on the driver display ---- */
enum { DIM_LEFT = -7, DIM_NO_MEMORY, DIM_NO_PLACE, DIM_STUCK, DIM_NO_ANSWER, DIM_OTHER_DRIVER, DIM_NO_DRIVER, DIM_OFF, DIM_LOOKS, DIM_SHOWS, DIM_ASKS, DIM_BUSY };      /* LEFT: the car's map is not back; ASKS: it is over, and was it seen? BUSY: only from dim_live_open */
extern volatile int dim_on, dim_state, dim_way;        /* on: a test picture or the iPhone's map has the display; way: how the picture came there, 1 or 2 */
void dim_start(void);                                  /* the last start may have been ended in the middle of a test */
void dim_turn(int way);                                /* the button on the page: 1, or 2 for the other way at once; 0 ends it */
void dim_seen(int yes);                                /* what the driver says */
int dim_says(void);                                    /* dim_state, or that the display driver does not answer */
void dim_end(void);                                    /* before the app ends; takes up to three seconds */
enum { GAUGE_W = 640, GAUGE_H = 384 };                 /* the iPhone's map */
int dim_live_open(void);                               /* the iPhone's map, for gauge.c */
enum { DRAW_OVER, DRAW_DONE, DRAW_SAME };              /* dim_live_draw: the car wants its display; it is shown; nothing in it is new, so nothing was done */
int dim_live_draw(const u8 *y, const u8 *u, const u8 *v, int row, int uv_row, int all_values);      /* all_values: as in h264/decoder.h */
typedef int dim_writer(u32 to, void *about);           /* draws GAUGE_W x GAUGE_H dots of four bytes, without gaps, from this address of the chips on. 0: it has not */
const volatile u32 *dim_live_dots(int next);           /* what is between the gauges now, or what is being drawn */
extern volatile int dim_quick;                         /* 1: the shorter rest between two pictures, see dim.c */
int dim_live_scaled(dim_writer *write, void *about, int solid);      /* gives DRAW_; SAME: `write` has not drawn. solid: the fourth byte of each dot is set afterwards */
u32 dim_live_due(void);                                 /* when the display takes the next one: a refresh after the last */
typedef struct { int squares, wrong, lively, lively_wrong, coloured, coloured_wrong, clear, untouched, off[3]; } dim_check;      /* clear: so many of the dots looked at have another fourth byte than 255; untouched: nobody has drawn there; off: how much brighter it is than ours, on average, in blue, green and red */
int dim_live_fades(void);                              /* the scaler's last picture is much darker or lighter than the one before, and a soft change goes on */
int dim_live_fade(void);                               /* its next step. Gives DRAW_; SAME: it is not due yet */
int dim_live_try(dim_writer *write, void *about, const u8 *y, const u8 *u, const u8 *v, int row, int uv_row, int all_values, dim_check *c);      /* the same, where nobody sees it, beside our own drawing of the same picture. 0: it could not be tried */
enum { TOOK_COMPARE, TOOK_REST, TOOK_DRIVER, TOOK_WRITE, TOOK_ALL };
void dim_live_took(u32 ms[TOOK_ALL]);                  /* for what the time of dim_live_draw went, since this was asked last */
int dim_live_look(void);
void dim_live_player(void);                            /* the song's line, player.h */
void dim_live_car(u32 *changes, u32 *led);
u32 dim_live_share(void);
const u8 *dim_live_last(void);
int dim_live_hidden(void);
void dim_live_over(void);                              /* what the display has of our page over CarPlay, for the log */
int dim_live_close(void);
void dim_crash(void);                                  /* for log.c */
/* ---- convert.c ---- */
void row_colours(u32 *to, const u8 *y, const u8 *u, const u8 *v, int n, int all_values);      /* n: a multiple of 16 */
u64 rows_new(const u8 *const now[4], u8 *const was[4], int groups);
void copy_groups(u32 *to, const u32 *from, u32 pieces);
void fill_fourth(u32 *at, u32 pieces);
int dim_passes(void);                                  /* dim.c: 0 the fourth bytes are set by the processor, 1 the display begins to pass over them, 2 it does */
int dim_solid_ms(void);                                /* dim.c: so long that takes for a whole map in this car, measured; 0: not known yet */
void larger_row(u8 *to, const u8 *a, const u8 *b, int quarters, int n);
enum { MIX_ALL = 128 };
enum { FADE_MS = 600, FADE_FROM = 40, FADE_STEP_MS = 50 };      /* from a light map to a dark one, and back, it goes softly: so long; how much lighter or darker, of 255, the whole picture has to be; and a step so often, also if the iPhone sends nothing new */
void mix(u8 *to, const u8 *from, const u8 *with, int share, u32 n);
/* ---- look.c: how the owner wants the iPhone's map to be ---- */
enum { LOOK_VIEW, LOOK_ARRIVAL, LOOK_COMPASS, LOOK_LARGE, LOOK_DOCK, LOOK_FINGERS, LOOK_SMOOTH, LOOK_NIGHT, LOOK_MENU, LOOK_ACCENT, LOOK_PLAYER, LOOK_PLACE, LOOK_TONE, LOOK_WIDE, LOOK_EVEN, LOOK_CALLS, LOOK_POPS, LOOK_BAR, LOOK_NEXT, LOOK_RATE, LOOK_BREAK, LOOK_LINE, LOOK_BRIEF, LOOK_MIRROR, LOOK_FIRST, LOOK_TRIP, LOOK_TRIPS, LOOK_ROAD, LOOK_FORCE, LOOK_TIRES, LOOK_WARN, LOOK_FAST, LOOK_MIX, LOOK_TOP, LOOK_DIMS, LOOK_SONGS, LOOK_HELLO, LOOK_DESIGN, LOOK_EQ, LOOK_EQ_LAST = LOOK_EQ + 4, LOOK_LOUD, LOOK_MIXED, LOOK_COVER, LOOK_CHOICES };      /* MIXED: 1: MIX has been looked at since 0.23.0, see choices.c */      /* EQ: five bands of the owner's own sound, each 0, 1 to 6 up, 7 to 12 for 1 to 6 down */
/* LARGE: SIZE_. TRIP: range and fuel use; TRIPS to TIRES: more of what car.c says; WARN: doors, tires, fuel; FAST: a speed of the owner's own, car_limit(); MIX: what the car says also while music plays; TOP: the line is above the map; DIMS: it is
 * darker at night; SONGS: each song has its own colour; HELLO: a word when the iPhone comes */
enum { SIZE_NORMAL, SIZE_LARGE, SIZE_SMALL, SIZE_MEDIUM, SIZE_HUGE, SIZES_ALL };      /* how large the iPhone draws streets, letters and the next turn. The first two are as they were until 0.18.0 */      /* MIRROR: 0 the iPhone's map, 1 to 3 a part of CarPlay's own picture between the gauges, the upper, the middle, the lower one; FIRST: if the unit cannot do both, High resolution goes and not the map's speed */      /* FINGERS: a second finger is passed on, for a pinch: from the iPhone's next connection on, while one of the functions is on. The first three count at once, LARGE from the next map test on, DOCK from the next test with the size on: where CarPlay has its dock, DOCK_ in resize/inside30.h */
enum { CARD_AUTO, CARD_TOP, CARD_LEFT, CARD_RIGHT, CARD_PLACES };      /* where the iPhone puts the next turn and the arrival time */
enum { VIEW_BOTH, VIEW_MAP, VIEW_TURN, VIEWS };        /* the map with the next turn, the map alone, the next turn alone */
void look_choose(int what, int value);                 /* from the page */
int look_is(int what);
/* What was chosen is still so at the next start, see keep.c */
void choices_load(void);                               /* choices.c: before the threads begin */
int choices_save(void);                               /* a tap has changed one of them */
u32 look_changes(void);                                /* counts them, so that others see that there was one */
void look_text(char *to, int room);                    /* the address of it, for the iPhone */
/* ---- gauge.c: decodes the iPhone's map and has it drawn. All but the first three are for the thread of carplay.c ---- */
enum { GAUGE_LEFT = RESIZE_CAR_ENDED - 5, GAUGE_NO_DISPLAY, GAUGE_NO_PLACE, GAUGE_NO_DECODER };      /* below 0: why it ended. LEFT: the car's map is not back */
enum { GAUGE_OFF, GAUGE_SHOWS };
extern volatile int gauge_ask_now;                     /* that is not to wait until some time after the last one: CarPlay has no picture of its own just now that asking could harm */
extern volatile int gauge_state, gauge_shown, gauge_needs_whole;      /* shown: how many pictures were drawn; needs_whole: nothing can be shown before a whole picture comes */
int gauge_begin(void);                                 /* 0: it cannot be */
void gauge_part(const u32 part[4]);                    /* if the map is as large as CarPlay's picture: where in it the iPhone draws, x, y, width, height. Before the first stream */
void gauge_stream(void);                               /* a new stream begins */
void gauge_rest(void);                                 /* the iPhone is gone: the car's map comes back, until pictures come again */
u8 *gauge_room(u32 n);                                 /* where the next picture, of n bytes, is to be written; 0: there is no room */
void gauge_put(u32 n, int settings);                   /* it is there */
void gauge_label(int is);                              /* whether the page has its label over CarPlay now */
void gauge_expect(void);                               /* the iPhone draws again after a pause: if nothing comes soon, the car's map is back until something does */
extern volatile int gauge_hidden;                      /* the car does not show its map, so nobody sees ours */
void gauge_lost(void);                                 /* one is missing, in front of the next one */
void gauge_end(void);
void gauge_close(void);                                /* before the app ends; takes up to three seconds */
/* ---- stick.c: the logs to a USB stick ---- */
enum { STICK_FAILED = -2, STICK_NONE, STICK_NOTHING, STICK_SAVING, STICK_SAVED };
extern volatile int stick_state;
extern volatile int logs_size;                         /* in tenths of a MB, for the page; -1: not known yet */
void logs_look(int clear);                             /* storage.c: counts them; 1: all but this run's go first. On the page's thread, it does not wait */
enum { DOORS = 4 };
enum { DOOR_OFF, DOOR_ALONE, DOOR_OPEN, DOOR_WAS_REACHED, DOOR_WAS_NOT, DOOR_FAILED = -1 };      /* ALONE: it is open, and there is no address to try yet */
extern volatile int door_state, door_hits, door_speed, door_at[DOORS];
void door_end(void);                                   /* the app ends: what the check has set up goes first */
void door_turn(int on);                                /* door.c: can an iPhone in the car's hotspot reach this unit? For ten minutes, on a thread of its own */
void wireless_look(void);                              /* wireless.c: what this unit has that CarPlay without a cable would need, for the log */
void stick_save(void);
/* ---- video.c ---- */
extern volatile int video_failed;                      /* 1: the decoder cannot be had */
extern volatile int video_opening;                     /* 1: it is being opened, which can take seconds: no picture is overdue yet */
extern volatile unsigned window_drawn;                 /* how often Qt has drawn the window */
extern volatile unsigned video_pictures;               /* how many have been decoded */
void video_start(int width, int height, int crop_x, int crop_y, int crop_w, int crop_h);     /* a new stream */
void video_push(const u8 *p, u32 n, u32 ts, u32 due, int config);      /* ts: when it came; due: when the iPhone wants it to be seen, or ts */
int video_room(void);                                  /* how many more video_push takes now */
int video_plane(void);                                 /* 1: DirectShow draws on the unit's video plane */
void video_stop(void);
void video_end(void);                                  /* stop and join decoder/graph cleanup */
/* the newest picture: planes of w x h bytes and w/2 x h/2 pairs; 0: none. Drawing thread only; it stays valid until the next call. */
const u8 *video_take(const u8 **uv, int *w, int *h, int *fresh);
int video_from_graph(const u8 *base, u32 stride, u32 luma_rows);     /* a capture-mode picture from view/graph30.c into the drawing buffers; 0: no room */
/* The last picture of the video plane stays while the camera has the screen: one copy, which the window draws. */
int video_keep_may(void);                                            /* 0: not to be tried. Before anything of that memory is touched, be it by asking whether it can be read */
int video_keep(const u8 *base, u32 stride, u32 luma_rows);           /* graph30.c, before the filters go. base 0: it cannot be read, and an older one does not count any more. 0: none is kept */
int video_kept(int *x, int *y, int *w, int *h);                      /* 1: there is one; its place on the screen */
const u8 *video_kept_take(const u8 **uv, int *w, int *h, int *fresh);      /* like video_take */
extern volatile int video_keeps_none;                                /* 1: the program ended in it once: it is not tried again */
int carplay_mark(const wchar_t *name, int on);                       /* a file in data\\ that says what was begun; 0: it cannot be written */
int carplay_marked(const wchar_t *name);                /* is it there? On any thread */

/* ---- screen.c ---- */
int screen_start(void);
enum { DRAW_PHONE, DRAW_KEPT };                        /* the iPhone's picture, its last one */
void screen_place(int x, int y, int w, int h, int what);
void screen_draw(void);
extern volatile unsigned screen_drawn;

#ifdef __cplusplus
}
#endif
