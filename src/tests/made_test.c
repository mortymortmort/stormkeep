/* tests/made_test.c - pictures of our own between those of the iPhone (view/between.c), as view/second.c makes them, on the PC: a map that is drawn here, an iPhone that sends 26 of it a second at uneven times, a stand-in for the
 * unit's scaler and for the driver display with its three pictures.
 *   python tests/keep.py
 * Not shown: that the car's scaler takes parts of a picture, how long it needs for them, and how often the display shows a new one. The app looks at the first itself. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ihu/ihu.h>
static unsigned now_ms = 1000;
static unsigned test_clock(void) { return now_ms; }
#undef GetTickCount
#define GetTickCount test_clock
#undef Sleep
#define Sleep(ms) ((void)(now_ms += (ms)))
#undef wsprintfW
#define wsprintfW(to, ...) (*(to) = 0)
static int marks_there;
#ifndef INVALID_FILE_ATTRIBUTES
#define INVALID_FILE_ATTRIBUTES 0xFFFFFFFFu
#endif
#undef GetFileAttributesW
#define GetFileAttributesW(p) ((void)(p), marks_there ? 0u : INVALID_FILE_ATTRIBUTES)
#define APP_VERSION L"test"
#include "../view/between.c"
#undef CAP
#undef ROWS
#include <stdarg.h>
volatile int map_rate = 60; int fmt(char *to, int room, const char *f, ...) { va_list a; va_start(a, f); int n = vsnprintf(to, (size_t)room, f, a); va_end(a); return n; }
volatile int player_y = 346, player_design;
#ifndef GENERIC_READ
#define GENERIC_READ 1
#define FILE_SHARE_READ 1
#define OPEN_EXISTING 3
#endif
static char note_file[200]; static unsigned note_bytes; static int note_there;      /* the one file that second.c has: why the chips were turned down */
HANDLE fake_create(const wchar_t *name, DWORD a, DWORD b, void *c, DWORD how, DWORD e, HANDLE f) { (void)name; (void)a; (void)b; (void)c; (void)e; (void)f; if (how == OPEN_EXISTING) return note_there ? (HANDLE)1 : INVALID_HANDLE_VALUE; note_there = 1; note_bytes = 0; return (HANDLE)1; }
BOOL fake_write(HANDLE h, const void *p, DWORD n, DWORD *put, void *o) { (void)h; (void)o; memcpy(note_file, p, n); *put = note_bytes = n; return 1; }
BOOL fake_close(HANDLE h) { (void)h; return 1; }
static int ReadFile(HANDLE h, void *to, DWORD n, DWORD *got, void *x) { (void)h; (void)x; *got = note_bytes < n ? note_bytes : n; memcpy(to, note_file, *got); return 1; }
#include "../view/second.c"

static int checks, fails;
static void check(const char *what, int ok) { checks++; if (!ok) fails++; printf("%s %s\n", ok ? "ok   " : "FAIL ", what); }

/* ---- the map: streets each way, a card at the top and an arrow. `at`: how far it has gone, in dots at BET_ROW ---- */
static int tilted; static float heading;              /* heading: the map turns around the car by so much, as it does in a curve */
static const bet_box CARD = { 96, 16, 449, 65 }, ARROW = { 302, 226, 37, 42 };
static u32 colour(int x, int y, float at)
{
  if (x >= CARD.x && x < CARD.x + CARD.w && y >= CARD.y && y < CARD.y + CARD.h) return x > 120 && x < 360 && y > 36 && y < 58 && (x / 5 + y / 7) % 2 ? 0xFFFFFFFF : 0xFF28823C;
  if (x >= ARROW.x && x < ARROW.x + ARROW.w && y >= ARROW.y && y < ARROW.y + ARROW.h && abs(x - 320) * 2 <= y - ARROW.y) return 0xFF1478E6;
  float gx = (float)x, gy = (float)y - at;
  if (tilted) { float u = (float)y + 200, z = 450.f * 450.f / u; gx = ((float)x - 320) * 450 / u; gy = -z - at; }
  if (heading != 0) { float c = cosf(heading), s = sinf(heading), ox = gx - 320, oy = tilted ? -(450.f * 450.f / ((float)y + 200)) + 450.f * 450.f / 450.f : (float)y - 250, k = tilted ? 200050.f : 250.f; gx = 320 + ox * c - oy * s; gy = (tilted ? -450.f : k) + ox * s + oy * c - at; }
  int kx = (int)floorf(gx), ky = (int)floorf(gy);
  int street = ((kx % 130) + 130) % 130 < 9 || ((ky % 97) + 97) % 97 < 8, avenue = ((kx % 390) + 390) % 390 < 17, water = ((kx / 130 * 7 + (ky - 100000) / 97 * 5) % 6 + 6) % 6 == 0;
  return street || avenue ? 0xFFFFFFFF : water ? 0xFFEFDCBD : 0xFFE0EBEF;
}
enum { FILMS = 4 };
static u32 film[FILMS][FULL_W * 4 / 4 * FULL_H];
static unsigned film_no[FILMS], newest;
static float film_at[FILMS];
static void draw_film(unsigned no, float at)
{
  int k = no % FILMS;
  film_no[k] = no; film_at[k] = at; newest = no;
  for (int y = 0; y < BET_H; y++) for (int x = 0; x < BET_W; x++) film[k][(240 + y) * FULL_W + 48 + x] = colour(x, y, at);
}
/* ---- the unit ---- */
static u32 screen[3][BET_W * BET_H];
static int shown = 1, scaler_is, quick_look = 1;       /* scaler_is: 0 right, 1 takes no parts, 2 puts parts somewhere else, 3 is slow */
static unsigned flips, flip_at[4096]; static float flip_pos[4096];
volatile int dim_quick, gauge_ask_now, graph30_two, carplay_high; const wchar_t *g_data = L"";
static int smooth_on = 1;
static u32 song_line[PLAYER_W * PLAYER_H]; static int has_line; const u32 *player_strip(void) { return has_line ? song_line : 0; }      /* the song's line, which lies over the map in what is on show; its time changes each second */
static int mirror_on; int look_is(int what) { return what == LOOK_MIRROR ? mirror_on : what == LOOK_SMOOTH && smooth_on; }
volatile int graph30_mirrors, fine_middle; static unsigned first_n; static u32 first_place;
int graph30_first_done(unsigned number, unsigned *at) { if (!first_n) return 0; if (!number) number = first_n; if (first_n - number > 1) return 0; *at = first_place + number % 2; return (int)number; }
int carplay_mark(const wchar_t *n, int on) { (void)n; (void)on; return 1; }
void log_line(int level, const char *f, ...) { (void)level; (void)f; }
int gauge_urgency(void) { return 252; }
void thread_urgency(int p) { (void)p; }
unsigned graph30_second_run(void) { return 7; }
static int never_is; int graph30_second_never(void) { return never_is; }
void graph30_second_bad(void) {}
void graph30_second_tell(void *e) { (void)e; }
int graph30_second_give(unsigned run, const u8 *s, u32 ns, const u8 *p, u32 n, unsigned number) { (void)run; (void)s; (void)ns; (void)p; (void)n; (void)number; return 1; }
int graph30_second_done(unsigned number, unsigned *at) { if (!number) number = newest; if (film_no[number % FILMS] != number || !number) return 0; *at = number % FILMS; return (int)number; }
int graph30_with_renderer(renderer_use *use, void *about) { return use(0, 0, about); }
static int orders, bad_orders;
int scaler_draw(void *r, int (*readable)(const u8 *, u32), void *about)
{
  scaler_job *j = about; (void)r; (void)readable;
  int part = j->w != BET_W || j->h != BET_H; u32 to = j->to / 4, n = to / (BET_W * BET_H), off = to % (BET_W * BET_H), ty = off / BET_W, tx = off % BET_W;
  orders++; bad_orders += (j->x | j->y) & 1 || (j->w | j->h | j->to_w | j->to_h) & 3 || j->x + j->w > FULL_W || j->y + j->h > FULL_H || tx + j->to_w > BET_W || ty + j->to_h > BET_H || !j->w || !j->h || j->to_line != BET_W || (int)n == shown;
#ifdef SCALER_TAKES
  j->ms = SCALER_TAKES; now_ms += j->ms;
#else
  j->ms = part ? 0 : 3; now_ms += j->ms;
#endif
  if (j->x + j->w > FULL_W || j->y + j->h > FULL_H || (carplay_high == HIGH_ON && j->x != 48)) return SCALER_OTHER;
  if (part && scaler_is == 1) { j->error = 31; return SCALER_REFUSED; }
  if (part && scaler_is == 2) tx = tx > 8 ? tx - 8 : 0;
  for (u32 y = 0; y < j->to_h; y++) for (u32 x = 0; x < j->to_w && tx + x < BET_W; x++) screen[n][(ty + y * 1) * BET_W + tx + x] = film[j->from][(j->y + y * j->h / j->to_h) * FULL_W + j->x + x * j->w / j->to_w];
  return SCALER_DONE;
}
const volatile u32 *dim_live_dots(int next) { if (next == 0 && scaler_is == 3) now_ms += 25; return screen[next ? (shown + 1) % 3 : shown]; }
#include "../view/pace.h"
static pace paced;
u32 dim_live_due(void) { return pace_due(&paced); }
static int solid_takes;                                /* the fourth bytes, set by the processor: so many ms */
int dim_solid_ms(void) { return solid_takes; }
int dim_live_scaled(dim_writer *write, void *about, int solid)
{
  int n = (shown + 1) % 3;
  if (!write((u32)(n * BET_W * BET_H * 4), about)) return DRAW_SAME;
  if (solid) now_ms += solid_takes;
  { int early = (int)(pace_due(&paced) - now_ms); if (early > 0 && early <= 18) now_ms += (unsigned)early + (rand() % 3 == 0); }      /* a sleep may end 1 ms late */
  pace_shown(&paced, now_ms);
  if (has_line) for (int y = 0; y < PLAYER_H; y++) for (int x = 0; x < PLAYER_W; x++) screen[n][(PLAYER_Y + y) * BET_W + PLAYER_X + x] = x > 380 && (x / 4 + y / 5 + now_ms / 1000) % 3 ? 0xFFFFFFFF : x < 300 && (x / 6 + y / 9) % 2 ? 0xFFA9B4D6 : 0xFF101626;
  shown = n; now_ms += 1;
  if (flips < 4096) flip_at[flips++] = now_ms;
  return DRAW_DONE;
}
int dim_live_try(dim_writer *w, void *a, const u8 *y, const u8 *u, const u8 *v, int r, int ur, int al, dim_check *c) { (void)w; (void)a; (void)y; (void)u; (void)v; (void)r; (void)ur; (void)al; (void)c; return 0; }

static int broken(void)                                /* dots of the card and the arrow that are not where they belong */
{
  int n = 0;
  for (int y = CARD.y; y < CARD.y + CARD.h; y += 2) for (int x = CARD.x; x < CARD.x + CARD.w; x += 2) n += screen[shown][y * BET_W + x] != colour(x, y, 0);
  for (int y = ARROW.y; y < ARROW.y + ARROW.h; y++) for (int x = 320 - (y - ARROW.y) / 2; x <= 320 + (y - ARROW.y) / 2; x++) n += screen[shown][y * BET_W + x] != colour(x, y, 0);
  return n;
}
typedef struct { int shown, made, wrong; } result;
static int make_it_solid;
static result drive(int quick, int scaler, int is_tilted, float speed, int secs)      /* what the last ten seconds were like */
{
  static unsigned number;
  u32 part[4] = { 48, 240, BET_W, BET_H };
  float at = 0; unsigned next, begin = now_ms, end = now_ms + (unsigned)secs * 1000, from = end - 10000; result r = { 0, 0, 0 }; unsigned made = 0;
  srand(5); scaler_is = scaler; tilted = is_tilted; dim_quick = quick;
  memset(&sum, 0, sizeof sum); memset(&own, 0, sizeof own); memset(&is, 0, sizeof is); memset(film_no, 0, sizeof film_no); newest = 0; number = 0; flips = 0; orders = bad_orders = 0;
  second_begin(part); is.state = SECOND_RUNS; is.proven = 1; trial = 0; (void)begin; is.solid = make_it_solid;
  for (next = now_ms; now_ms < end;) {
    if (now_ms >= next) {
      at = speed * (float)(next - begin) / 1000; draw_film(++number, at);
      unsigned given = second_give((const u8 *)"", 0, (const u8 *)"", 1, number == 1, next); if (given != number) abort();
      next += 29 + (unsigned)(rand() % 20);
    }
    if (now_ms >= from && !made) made = second_made() + 1;
    if (second_new() || second_moved()) { u32 came; if (second_draw(&came) == DRAW_DONE && now_ms >= from) { r.shown++; r.wrong += broken() > 40; } } else now_ms += 1;
  }
  r.shown /= 10; r.made = (int)(second_made() + 1 - made) / 10;
  return r;
}
static result drive_solid(float speed, int secs) { make_it_solid = 1; result r = drive(1, 0, 0, speed, secs); make_it_solid = 0; return r; }
int main(void)
{
  result r;
#define SAY(t) printf("      %s: %d a second, %d of them ours, %d with something wrong\n", t, r.shown, r.made, r.wrong)
  r = drive(0, 0, 0, 170, 20); SAY("30, a fast road"); check("made: not with the usual speeds", !r.made && r.shown >= 24 && r.shown <= 28 && !r.wrong);
  r = drive(1, 0, 0, 170, 20); SAY("60, a fast road"); check("made: a fast road: 45 at least, and the card and the arrow stay", r.shown >= 45 && !r.wrong && own.proofs == PROOFS && own.state == 1); check("made: each order is one that the scaler may get, and never into the picture that is on show", orders > 1000 && !bad_orders);
  r = drive(1, 0, 0, 60, 25); SAY("60, in town"); check("made: in town", r.shown >= 40 && !r.wrong);
  r = drive(1, 0, 1, 170, 25); SAY("60, tilted, a fast road"); check("made: a tilted map", r.shown >= 40 && !r.wrong && !bad_orders);
  r = drive(1, 0, 0, 0, 20); SAY("60, at a light"); check("made: standing still: nothing is made", !r.made && !r.wrong);
  has_line = 1; r = drive(1, 0, 0, 170, 20); SAY("60, a fast road, with the song's line"); check("made: with the song's line as well", r.shown >= 45 && !r.wrong && own.proofs == PROOFS && own.state == 1);
  r = drive(1, 0, 1, 170, 25); SAY("the same, tilted"); check("made: and tilted", r.shown >= 40 && !r.wrong && !bad_orders); r = drive(1, 2, 0, 170, 20); check("made: a scaler that does something else is still seen", !r.made && own.state == -1); has_line = 0;
  r = drive(1, 1, 0, 170, 20); SAY("the scaler takes no parts"); check("made: a scaler that takes no parts: the iPhone's pictures go on", !r.made && r.shown >= 24 && !r.wrong && own.state == -1 && !refused);
  r = drive(1, 2, 0, 170, 20); SAY("the scaler puts parts somewhere else"); check("made: a scaler that does something else with them: seen before anybody else does, and nothing is made", !r.made && r.shown >= 24 && !r.wrong && own.state == -1 && !refused);
  r = drive(1, 2, 1, 170, 25); SAY("the same, tilted"); check("made: also with a tilted map", !r.made && !r.wrong && own.state == -1);
  r = drive(1, 3, 0, 170, 20); SAY("the memory is slow to read"); check("made: looking takes too long: given up for this run", !r.made && r.shown >= 15 && own.state == -2);
  { unsigned n = 0, t0; u32 came; result r;               /* 0.14.1: what kept it at 30 */
    r = drive(1, 0, 0, 90, 20); int plain = r.shown; int was = is.solid;
    solid_takes = 5; memset(&own, 0, sizeof own); r = drive_solid(90, 20); printf("      the fourth bytes by the processor, 5 ms: %d a second, %d ours (without: %d)\n", r.shown, r.made, plain); check("made: a see-through picture does not turn ours off", r.shown >= 50 && !r.wrong);
    solid_takes = 14; r = drive_solid(90, 20); check("made: only if that takes too long", !r.made); solid_takes = 0; is.solid = was; (void)n; (void)t0; (void)came; }
  { u32 came; unsigned stop; drive(1, 0, 0, 90, 20); between_anew(); bet_move at0 = own.at; for (stop = now_ms + 3000; now_ms < stop;) if (second_new() || second_moved()) second_draw(&came); else now_ms++;      /* parked: the iPhone sends nothing */
    is.state = SECOND_OFF; second_test(); second_test_tick(); check("test: asked for on our own page, where the chips do not draw: it waits", second_tested() == TEST_WAITS && second_test_note(now_ms)); now_ms += 20000; is.state = SECOND_RUNS; is.since = now_ms; second_test_tick(); check("test: not at once", second_tested() == TEST_WAITS); now_ms += 4500; second_test_tick(); check("test: CarPlay is there again: it runs by itself", second_tested() == TEST_RUNS); unsigned from = (unsigned)flips; for (stop = now_ms + 9500; now_ms < stop;) { second_test_tick(); if (second_new() || second_moved()) second_draw(&came); else now_ms++; }
    printf("      the display's own test, parked: %d a second\n", second_tested()); check("test: 55 and more a second in a parked car, and the map is back in its place", second_tested() >= 55 && between_none(own.at)); (void)at0; (void)from;
    unsigned drawn = sum.drawn; for (stop = now_ms + 2000; now_ms < stop;) { second_test_tick(); if (second_new() || second_moved()) second_draw(&came); else now_ms++; } check("test: then it is quiet", sum.drawn == drawn);
    check("test: its result is on the driver display", second_test_note(now_ms) != 0); now_ms += 31000; check("test: and goes", !second_test_note(now_ms)); map_rate = 30; second_test(); check("test: at 30 it says so at once", second_tested() == TEST_NOT_QUICK); map_rate = 60; dim_quick = 0; second_test(); second_test_tick(); second_test_tick(); check("test: without Smoothest it says so", second_tested() == TEST_NOT_QUICK); dim_quick = 1; is.state = SECOND_OFF; second_test(); second_test_tick(); now_ms += 91000; check("test: and without the chips, after a while", second_tested() == TEST_NO_CHIPS); }
  { /* the chips were turned down: the report says why, and the test does not wait for them (a driver's photo, 2 January 2027) */
    char t[400]; u32 part[4] = { 8, 216, 720, 432 }; memset(&is, 0, sizeof is); refused = 0; second_no_size = 0; test_says = 0; map_rate = 60; dim_quick = 1; second_begin(part); second_opens(); is.state = SECOND_TRIES; second_test(); check("test: while they are tried it waits", second_test_note(now_ms) && second_tested() == TEST_WAITS);
    second_report(t, sizeof t); check("report: they are being tried", strstr(t, "being tried") && strstr(t, "720 x 432"));
    refuse("their pictures are not like ours"); const char *note = second_test_note(now_ms); check("test: they are turned down: it ends at once, and says what to do", second_tested() == TEST_NO_CHIPS && note && strstr(note, "replug"));
    second_report(t, sizeof t); printf("      %s", t); check("report: and why", strstr(t, "OFF, refused") && strstr(t, "their pictures are not like ours, 720 x 432") && second_gone());
    why_is[0] = 0; looked = 0; looked_like[0] = 0; look(); second_report(t, sizeof t); check("report: also after a restart", strstr(t, "their pictures are not like ours, 720 x 432"));
    second_no_size = 0; refused = 0; u32 usual[4] = { 48, 240, BET_W, BET_H }; second_begin(usual); refuse("the scaler does not take our orders"); now_ms += 40000; second_test(); note = second_test_note(now_ms); check("test: with the usual size it leads to the report", note && strstr(note, "report")); refused = 0; test_says = 0; why_is[0] = looked_like[0] = 0; }
  { /* the mirror: CarPlay's own picture between the gauges, 60 a second, while the iPhone's map goes on coming behind it */
    u32 came; tilted = 0; dim_quick = 1; memset(&own, 0, sizeof own); memset(&is, 0, sizeof is); is.proven = 1; memset(film_no, 0, sizeof film_no); newest = 0; u32 part[4] = { 48, 240, BET_W, BET_H }; second_begin(part); is.state = SECOND_RUNS; first_place = FILMS - 2; first_n = 0; mirror_on = 2;
    static u32 car[2][8]; unsigned number = 0, next = now_ms, next_car = now_ms, begun = flips, drew = 0, wrong = 0; int stalled = 0; unsigned t0 = now_ms;
    while (now_ms - t0 < 10000) {
      if (now_ms >= next) { draw_film(++number, 0); second_give((const u8 *)"", 0, (const u8 *)"", 1, number == 1, next); next += 33; stalled |= second_stalls(); }
      if (now_ms >= next_car) { unsigned k = first_place + (first_n + 1) % 2; for (int y = 0; y < FULL_H; y += 1) for (int x = 0; x < FULL_W; x += 1) film[k][y * FULL_W + x] = (first_n + 1) * 65793u ^ (u32)(y * 3 + x); first_n++; next_car += 17; }
      if (second_new() || second_moved()) { second_draw(&came); drew++; u32 x0 = (FULL_W - GAUGE_W) / 2 & ~1, y0 = (FULL_H - GAUGE_H) / 2 & ~1; for (u32 y = 0; y < BET_H; y += 37) for (u32 x = 0; x < BET_W; x += 41) wrong += screen[shown][y * BET_W + x] != film[first_place + mirror_seen % 2][(y0 + y) * FULL_W + x0 + x]; } else now_ms++;
    }
    (void)car; printf("      the mirror: %u a second, %u dots wrong\n", (flips - begun) / 10, wrong); check("mirror: CarPlay's picture, 55 and more a second, dot for dot, and nothing stalls", drew / 10 >= 55 && !wrong && !stalled && graph30_mirrors);
    unsigned drawn = sum.drawn; for (unsigned stop = now_ms + 2000; now_ms < stop;) { if (second_new() || second_moved()) second_draw(&came); else now_ms++; } check("mirror: CarPlay stands still: nothing is drawn", sum.drawn - drawn <= 1);
    mirror_on = 0; draw_film(++number, 0); check("mirror: off: the iPhone's map again, at once", second_new() && second_draw(&came) == DRAW_DONE && !graph30_mirrors && own.at.y16 == 0 && !broken());
    mirror_on = 1; carplay_high = HIGH_ON; first_n++; for (int i = 0; i < 40; i++) { if (second_new()) second_draw(&came); now_ms += 17; first_n++; } check("mirror: CarPlay's picture is smaller than it should be: the map again, and the chips go on", !mirrors() && is.state == SECOND_RUNS && !refused); carplay_high = 0; mirror_on = 3; check("mirror: another part is tried again", mirrors() == 3); mirror_on = 0; second_new(); bad_orders = 0; }
  { int tests = 0, ends = 0, wrong = 0, back = 0; u32 came; is.state = SECOND_RUNS; srand(77);      /* anything, in any order */
    for (int q = 0; q < 20; q++) {
      unsigned stop; u32 part[4] = { 48, 240, BET_W, BET_H }; tilted = rand() % 2; dim_quick = rand() % 8 != 0; solid_takes = rand() % 14; scaler_is = 0; has_line = rand() % 2; memset(&own, 0, sizeof own); memset(&is, 0, sizeof is); is.proven = 1; memset(film_no, 0, sizeof film_no); newest = 0;
      second_begin(part); is.state = SECOND_RUNS; is.solid = rand() % 2; float speed = (float)(rand() % 160), at = 0; unsigned number = 0, next = now_ms, gap = 28 + (unsigned)rand() % 30; int sends = 1, lost_at = rand() % 5 ? 0 : rand() % 9000, asked = 0; unsigned t0 = now_ms;
      for (stop = now_ms + 13000; now_ms < stop;) {
        if (sends && now_ms >= next) { at = speed * (float)(next - t0) / 1000; draw_film(++number, at); second_give((const u8 *)"", 0, (const u8 *)"", 1, number == 1, next); next += gap; }
        if (!asked && now_ms - t0 > 1500) { asked = 1; tests++; second_test(); if (rand() % 2) sends = 0; }
        if (lost_at && now_ms - t0 > (unsigned)lost_at) { second_lost(); lost_at = 0; }
        second_test_tick();
        if (second_new() || second_moved()) { second_draw(&came); } else now_ms++;
        (void)second_tested();
      }
      int says = second_tested(); if (says == TEST_WAITS) { now_ms += 91000; says = second_tested(); } ends += says != TEST_RUNS && says != TEST_WAITS; if (!second_soon() || is.state != SECOND_RUNS || sends) back++; else back += between_none(own.at) || between_moves(); wrong += says > 62; if (is.state == SECOND_RUNS && !tilted && sends) wrong += broken() > 60;
    }
    has_line = 0; tilted = 0; dim_quick = 1; solid_takes = 0; printf("      %d runs with anything: %d tests ended, %d wrong, %d orders that must not be\n", tests, ends, wrong, bad_orders);
    check("test: it ends, whatever happens meanwhile, and leaves nothing wrong behind", ends == tests && !wrong && back == tests && !bad_orders); }
  { u32 part[4] = { 48, 240, BET_W, BET_H }; const u8 *n = (const u8 *)"";      /* High resolution is turned on: for a moment the two have not the same size */
    memset(&is, 0, sizeof is); refused = 0; second_begin(part); second_opens(); second_opened(1); never_is = TWO_SIZES; for (int i = 0; i < 1000; i++) { second_give(n, 0, n, 1, 1, now_ms); now_ms += 30; } check("sizes: half a minute with two sizes gives nothing up", !refused && second_may());
    never_is = 0; second_opens(); second_opened(1); second_give(n, 0, n, 1, 1, now_ms); check("sizes: then both go on together", !refused && is.feeding);
    never_is = TWO_SIZES; for (int i = 0; i < 2500; i++) { second_give(n, 0, n, 1, 1, now_ms); now_ms += 30; } check("sizes: if it stays so the processor draws the map", refused); refused = 0; never_is = 1; second_opens(); second_give(n, 0, n, 1, 1, now_ms); check("sizes: what it said of the last one does not count", !refused); second_opened(1); second_begin(part); second_give(n, 0, n, 1, 1, now_ms); check("sizes: but what it says of this one", refused); refused = 0; never_is = 0; }
  marks_there = 1; memset(&own, 0, sizeof own); check("made: what an earlier run has found does not count for ever", may_make() && own.state == 1); marks_there = 0;
  printf("%d checks, %d failed\n", checks, fails);
  return fails != 0;
}
