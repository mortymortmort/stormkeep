/* player.h - a line below the iPhone's map between the gauges: the song, who it is by, and how long it has been playing. Only drawing and counting, nothing of the unit: tests/player_test.c runs it on a PC */
#pragma once
#include "util.h"
#ifdef __cplusplus
extern "C" {
#endif
/* In dots of the map. The gauges cover what is left and right of it, and what is below. The iPhone is told not to put anything there that has to be read, see size_map() */
enum { PLAYER_X = 96, PLAYER_Y = 346, PLAYER_W = 448, PLAYER_H = 34 };      /* seen in a car, 29 December 2026: the map can be seen down to row 380 or so. At 324 to 364 it lay where Apple Maps has the arrival time */
enum { PLAYER_TOP = 8 };                               /* where it is if the owner wants it above the map: what the iPhone may use begins below it then */
extern volatile int player_y;                          /* the row it begins at. It changes only while no map is on, see size_map() */
/* How it looks, and so where it is and what of the map is seen beside it. CARD has two rows of words. 327 rows of the map have to be free for iOS to show an arrival time (look.c), and 380 or so can be seen: that leaves 44 for it */
enum { DESIGN_LINE, DESIGN_PILL, DESIGN_CARD, DESIGNS };
enum { PLAYER_MOST = 44, PLAYER_CARD_Y = 336, PLAYER_CARD_TOP = 6, PILL_IN = 40, PILL_ROUND = 17, CARD_ROUND = 10, ROUND_MOST = 17, EDGE_PARTS = 16 };      /* MOST: rows of a strip, whatever the design; PILL_IN: so much narrower at each side */
extern volatile int player_design;                     /* changes together with player_y */
static inline int player_in(void) { return player_design == DESIGN_PILL ? PILL_IN : 0; }
static inline int player_wide(void) { return PLAYER_W - 2 * player_in(); }
static inline int player_high(void) { return player_design == DESIGN_CARD ? PLAYER_MOST : PLAYER_H; }
static inline int round_part(int wide, int high, int round, int x, int y)      /* how much of this dot is inside, in EDGE_PARTS: 0 to 16. In eighths of a dot, at 4 x 4 places of it */
{
  int n = 0;
  if (x < 0 || y < 0 || x >= wide || y >= high) return 0;
  if (x >= wide - round) x = wide - 1 - x;
  if (y >= high - round) y = high - 1 - y;
  if (x >= round || y >= round) return EDGE_PARTS;
  for (int k = 0; k < 16; k++) { int a = 8 * (round - x) - 1 - 2 * (k & 3), b = 8 * (round - y) - 1 - 2 * (k >> 2); n += a * a + b * b <= 64 * round * round; }
  return n;
}
static inline int player_part(int x, int y)            /* the same for a dot of the strip: what is not inside is the map's */
{
  return player_design == DESIGN_LINE ? EDGE_PARTS : round_part(player_wide(), player_high(), player_design == DESIGN_PILL ? PILL_ROUND : CARD_ROUND, x - player_in(), y);
}
enum { SONG_ROOM = 96, SONG_LATE_MS = 3250 };          /* LATE: so long a song has played when the car hears of it. From a car, 29 December 2026: the time was 3 or 4 seconds behind the iPhone's */
enum { CALL_NONE, CALL_COMES, CALL_GOES_OUT, CALL_ON, CALL_WAITS };
typedef struct { u16 name[SONG_ROOM]; int state; } call_is;      /* name: or the number; empty: neither is known */
typedef struct { u16 title[SONG_ROOM], artist[SONG_ROOM]; int plays, wound; } song;      /* plays: 1 it does, 0 it is paused; wound: somebody winds it, so its time is not known any more */

int player_letters(const void *file, u32 bytes);       int player_faces(void);                                /* how many of the three are there */
/* view/letters.bin; 1: it is one. It stays where it is */
int player_letters_of(int which, const void *file, u32 bytes);      /* 0: that one; 1 and 2: smaller ones, for CARD */
void player_song(const song *s, u32 now);              /* what the car knows now; 0: there is none. On one thread, about twice a second */
void player_cover(const u32 *dots);                    /* of the song that is there: COVER x COVER dots, cover.h; 0: none. Another song begins without one. They are copied. On the same thread */
void player_call(const call_is *c, u32 now);           /* a call takes the song's place for as long as it is there; 0: there is none. On the same thread */
void player_tick(u32 now);                             /* as often as can be, on the same thread: what is on its way fades over. Without it all comes at once */
void player_shows(int bar, int next, int rate);        /* how far the song is, what comes next, and how many pictures a second the map has, below 0: that is not wanted */
enum { LINE_DARK, LINE_LIGHT, LINE_FULL, LINE_NIGHT };      /* NIGHT: dark, and its letters are, too */
void player_looks(int colour, int style);              /* one of the page's colours, and LINE_ */
void player_brief(int on);                             /* the song goes after some seconds, until something changes */
void player_info(const char *text);                    /* what is there while there is no song; 0: nothing */
void player_note(const char *text);                    /* takes the song's place while it is there; 0: nothing to say. With '!' in front it stands out */
void player_pops(int on);                              /* a new song stands out for a moment */
const u32 *player_strip(void);                         /* PLAYER_W x PLAYER_MOST dots, blue first, of which player_high() rows count; 0: nothing is to be there. Any thread; good for a second */
u32 player_changes(void);                              /* another number: the strip is another one */
#ifdef __cplusplus
}
#endif
int player_readable(const u16 *t);                     /* 1: most of it can be written with our letters */
