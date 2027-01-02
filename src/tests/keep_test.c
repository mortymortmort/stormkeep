/* tests/keep_test.c - "Keep the map on" on the PC: view/keep.c by itself, and view/resize.c as it is in the app, against a stand-in for DiPO.exe's memory, the iPhone's map and gauge.c.
 *   python tests/keep.py
 * Not shown: gauge.c, the display and the iPhone themselves. */
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#define u64 u64_inside
#include "inside30.h"
#undef u64
#include <ihu/ihu.h>
static unsigned now_ms = 1000;
static unsigned test_clock(void) { return now_ms; }
#undef GetTickCount
#define GetTickCount test_clock
#undef Sleep
#define Sleep(ms) ((void)(now_ms += (ms)))
#undef ihu_read_file
#define ihu_read_file(path, n) ((void)(path), *(n) = 0, (void *)0)
#undef wsprintfW
#define wsprintfW(to, ...) (*(to) = 0)
#include "../view/keep.c"
#include "../view/rate.c"
volatile int second_no_size, player_y, player_design; int choices_save(void) { return 1; } int dim_passes(void) { return 2; } int dim_solid_ms(void) { return 0; }
#include "../view/resize.c"

static int checks, fails;
static void check(const char *what, int ok) { checks++; if (!ok) fails++; printf("%s %s\n", ok ? "ok   " : "FAIL ", what); }

/* ---- the stand-ins ---- */
enum { OURS = 0x10000, RING = 0x400000 };
static inside there_is;
static u8 ring_is[INSIDE_RING], room_is[1 << 20];
volatile int gauge_state, gauge_shown, gauge_needs_whole, gauge_hidden, gauge_ask_now, carplay_size, carplay_live, carplay_w, carplay_h, carplay_high;
static int gauge_on, begins, ends, puts_, marks[13], large, smooth, chips_refused, part_wide, night_is, mark_writes, removed, decoder_bad;
int gauge_begin(void) { begins++; if (decoder_bad) return 0; gauge_on = 1; gauge_state = GAUGE_OFF; gauge_shown = 0; gauge_needs_whole = 0; return 1; }
void gauge_end(void) { if (gauge_on) ends++; gauge_on = 0; }
void gauge_stream(void) {}
void gauge_rest(void) { if (gauge_state == GAUGE_SHOWS) gauge_state = GAUGE_OFF; }
u8 *gauge_room(u32 n) { return gauge_on && n < sizeof room_is ? room_is : 0; }
static int fail_with;                                  /* what gauge.c ends with at the next picture; 0: it is shown */
void gauge_put(u32 n, int settings) { (void)n; if (settings) return; puts_++; if (fail_with) { gauge_state = fail_with; gauge_on = 0; } else { gauge_state = GAUGE_SHOWS; gauge_shown = gauge_shown + 1; } }
void gauge_lost(void) {}
void gauge_expect(void) {}
static int peek(u32 at, void *to, u32 n)
{
  if (at >= OURS && at + n <= OURS + sizeof there_is) { memcpy(to, (u8 *)&there_is + (at - OURS), n); return 1; }
  if (at >= RING && at + n <= RING + INSIDE_RING) { memcpy(to, ring_is + (at - RING), n); return 1; }
  return 0;
}
static int poke(u32 at, const void *from, u32 n) { if (at < OURS || at + n > OURS + sizeof there_is) return 0; memcpy((u8 *)&there_is + (at - OURS), from, n); return 1; }
static int which(const wchar_t *n) { const wchar_t *const all[] = { KEEP_ON, KEEP_TRY, RATE_20, RATE_25, LARGE_ON, NO_FILL, RATE_30, RATE_60, KEEP_TRY_2, FINE_APART, APART_20, APART_15, FINE_MIDDLE }; for (int i = 0; i < 13; i++) { int k = 0; while (all[i][k] && all[i][k] == n[k]) k++; if (all[i][k] == n[k]) return i; } abort(); }
int carplay_mark(const wchar_t *n, int on) { marks[which(n)] = on; mark_writes++; return 1; }
int carplay_marked(const wchar_t *n) { return marks[which(n)]; }
void carplay_resize(void) { carplay_size = 2; }
int same30(const outside *o, u32 lib, u32 at) { (void)o; (void)lib; (void)at; return 1; }
static int player_is, line_top, design_is; int look_is(int what) { return what == LOOK_LARGE ? large : what == LOOK_SMOOTH ? smooth : what == LOOK_NIGHT ? night_is : what == LOOK_PLAYER ? player_is : what == LOOK_TOP ? line_top : what == LOOK_DESIGN ? design_is : 0; }
int second_may(void) { return smooth && !chips_refused; }
static int chips_gone; int second_gone(void) { return chips_gone; }
int second_state(void) { return 0; }
static int no_map_said, rejoined;
void carplay_rejoin(void) { rejoined++; }
void carplay_anew(void) { rejoined++; }
void carplay_high_no_map(const char *why) { no_map_said++; carplay_high = HIGH_NO_MAP; }      /* as carplay.c does it, and it lets the iPhone connect again */
void second_begin(const u32 part[4]) { (void)part; }
void second_end(void) {}
volatile int dim_quick;
void gauge_part(const u32 is[4]) { part_wide = is[2] != 0; }
void look_choose(int what, int value) { if (what == LOOK_LARGE) large = value; if (what == LOOK_SMOOTH) smooth = value; if (what == LOOK_PLAYER) player_is = value; }
static u32 url_changes; u32 look_changes(void) { return url_changes; }
static const char *url_is = "m"; static u32 url_changes;
void look_text(char *to, int room) { (void)room; strcpy(to, url_is); }
u32 find30(const outside *o, u32 lib) { (void)o; (void)lib; return 0; }
int still30(const outside *o, u32 lib, u32 at) { (void)o; (void)lib; return at != 0; }
int install30(const outside *o, u32 lib, const wishes *w, u32 *at, u8 *work) { (void)o; (void)lib; (void)w; (void)work; *at = OURS; return IN_PLACE; }
int remove30(const outside *o, u32 lib, u32 at) { (void)o; (void)lib; (void)at; removed++; return 1; }

void log_line(int level, const char *f, ...) { (void)level; (void)f; }
void box_step(const char *f, ...) { (void)f; }
const char *hex_text(char *out, int cap, const u8 *p, u32 n, u32 most) { (void)cap; (void)p; (void)n; (void)most; *out = 0; return out; }
void *dll_function(HANDLE dll, const char *name) { (void)dll; (void)name; return (void *)peek; }
HANDLE dll_load(const char *name) { (void)name; return (HANDLE)1; }

static resize_car the_car;
static int sending, sent;
static void put32(u32 v) { memcpy(ring_is + (there_is.put & (INSIDE_RING - 1)), &v, 4); there_is.put += 4; }
static void picture(void)
{
  u8 body[16] = { 0, 0, 0, 12, 0x41 };
  put32(sizeof body); put32(0);
  for (u32 i = 0; i < sizeof body; i += 4) { u32 v; memcpy(&v, body + i, 4); put32(v); }
  there_is.writing = there_is.put; sent++;
}
static void run(u32 ms) { for (u32 t = 0; t < ms; t += 40) { now_ms += 40; if (sending && t % 80 == 0) picture(); resize_look(&the_car); } }
static u32 tells_fps;                                   /* 0: 15, as an iPhone from before */
static void plug(void)
{
  there_is.session = 0x5000; there_is.sessions++; there_is.infos++; there_is.maps_offered++; there_is.told_width = want[MAP_TEST].map_width; there_is.told_area = want[MAP_TEST].map_area[2]; there_is.told_fps = tells_fps ? tells_fps : 15; there_is.told_dock = 0; there_is.icons_offered++; there_is.came++; there_is.start = there_is.put; there_is.settings_bytes = 20;
  carplay_live = LIVE_YES; sending = 1;
}
static void unplug(void) { there_is.session = 0; there_is.ended = there_is.came; sending = 0; carplay_live = 0; }
static int keeps_rate;
static void app(int keep_mark, int try_mark, int careful)      /* started anew */
{
  memset(&there_is, 0, sizeof there_is); there_is.ring = (u8 *)(uintptr_t)RING;
  phase = OFF; wanted = NO_TEST; mode = 0; there = 0; checked = 0; risky = proven = 0; alone_since = 0; map_state = 0; gauge_state = 0; gauge_shown = 0; gauge_on = 0; sending = 0; fail_with = 0; decoder_bad = 0; begins = ends = puts_ = mark_writes = removed = 0;
  carplay_live = 0; carplay_size = 0; memset(&map, 0, sizeof map); memset(&was, 0, sizeof was);
  marks[0] = keep_mark; marks[1] = try_mark != 0; marks[8] = try_mark == 1;      /* 1: twice in a row, 2: once */
  if (!keeps_rate) marks[2] = marks[3] = marks[4] = marks[6] = marks[7] = 0; large = 0; map_rate = 15; ask_known = no_wide = 0; smooth = chips_refused = 0; map_refused = 0; tells_fps = 0; the_car = (resize_car){ .library = 0x100000, .peek = peek, .poke = poke, .expected = 1 };
  map_first(careful);
}

int main(void)
{
  keeping k; keep_begin(&k);
  unsigned t = 0xFFFFF000u, want_[] = { 5000, 10000, 20000, 40000, 60000 };
  int right = 1;
  for (int i = 0; i < KEEP_IN_A_ROW; i++) { right &= keep_failed(&k, 0, t) == KEEP_WAITS && k.pause == want_[i] && !keep_due(&k, t + k.pause - 1) && keep_due(&k, t + k.pause) && !keep_due(&k, t + k.pause); t += k.pause; }
  check("the pauses double up to a minute, also where the clock goes round, and each is over once", right);
  check("after five in a row it ends", keep_failed(&k, 0, t) == KEEP_ENDS && !k.waits);
  keep_begin(&k); right = 1;
  for (int i = 0; i < 100; i++) { right &= keep_failed(&k, 1, t) == KEEP_WAITS; t += 15000; right &= keep_due(&k, t); }
  check("the car hides its map: no failure, however often", right && !k.row && !k.all);
  keep_begin(&k); int n = 0;
  for (; n < 100; n++) { if (keep_failed(&k, 0, t) == KEEP_ENDS) break; t += 60000; keep_due(&k, t); keep_seen(&k, 1, t); t += 61000; keep_seen(&k, 1, t); if (k.row) break; }
  check("a good minute forgets the row, but one every two minutes is the end after thirty", n == KEEP_IN_ALL);
  keep_begin(&k);
  for (n = 0; n < 500; n++) { if (keep_failed(&k, 0, t) == KEEP_ENDS) break; t += 5000; keep_due(&k, t); for (int i = 0; i < 100; i++) { keep_seen(&k, 1, t); t += 2000; } }
  check("one every three and a half minutes, all day: it stays on", n == 500);

  app(0, 0, 0); run(2000); check("the switch is off: nothing begins by itself", !wanted && phase == OFF && !begins);
  map_turn(1); run(400); plug(); run(2000); check("the map test as it was: the map shows", map_state == MAP_SHOWS && !mark_writes);
  fail_with = GAUGE_NO_DECODER; run(400); check("the map test as it was: a failure ends it", phase == OFF && map_state == GAUGE_NO_DECODER && removed);

  app(1, 0, 0); run(400); check("the switch is on: it begins with the app", phase == ON && mode == MAP_TEST && map_state == RESIZE_WAITS);
  check("and has nothing over CarPlay", !resize_covers(400, 40));
  plug(); run(400); check("the map shows, and the mark is there meanwhile", map_state == MAP_SHOWS && marks[1]);
  run(61000); check("after a minute the mark is gone", map_state == MAP_SHOWS && !marks[1]);
  int writes = mark_writes; run(600000); check("ten minutes: still there, and nothing more is written to the disk", map_state == MAP_SHOWS && mark_writes == writes && begins == 1);
  sending = 0; run(300000); sending = 1; run(400); check("the iPhone's map stands still for five minutes: nothing ends, nothing is written", map_state == MAP_SHOWS && mark_writes == writes);

  fail_with = GAUGE_NO_DECODER; run(200); int before = puts_; check("the decoder fails: the test goes on, the map waits", phase == ON && keeps.waits && map_state == MAP_COMES && !gauge_on && !removed);
  fail_with = 0; run(4000); check("nothing is given to the decoder in the pause", puts_ == before && keeps.waits);
  run(2000); check("then the map is there again, by itself", map_state == MAP_SHOWS && gauge_on && begins == 2);
  check("what had piled up is not caught up with", puts_ - before < 40);
  fail_with = GAUGE_NO_DISPLAY; run(400000); check("the car always takes its display back: it gives up, and the pointers are put back", phase == OFF && map_state == GAUGE_NO_DISPLAY && removed && begins <= 8);
  int b = begins; run(600000); check("and stays off", begins == b && !wanted && !marks[1]);
  check("the switch is still on for the next start", marks[0]);

  app(1, 0, 0); run(400); plug(); run(400); gauge_state = GAUGE_LEFT; gauge_on = 0; run(400); check("the car's map is not back: never tried again", phase == OFF && map_says() == GAUGE_LEFT && begins == 1);
  app(1, 0, 0); run(400); plug(); run(400); fail_with = GAUGE_NO_DECODER; run(200); gauge_state = GAUGE_LEFT; run(20000); check("the same, found out in the pause", phase == OFF && begins == 1);

  app(1, 0, 0); run(400); plug(); run(20000); unplug(); run(400); check("unplugged: it waits for the iPhone, and the mark is gone", phase == ON && map_state == RESIZE_WAITS && !marks[1]);
  plug(); run(2000); check("plugged in again: the map is back", map_state == MAP_SHOWS && phase == ON);
  fail_with = GAUGE_NO_DECODER; run(200); fail_with = 0; unplug(); run(20000); plug(); run(2000); check("unplugged in the pause, and plugged in after it: the map is back", map_state == MAP_SHOWS);
  fail_with = GAUGE_NO_DECODER; run(200); fail_with = 0; unplug(); run(400); plug(); run(11000); check("another stream has begun in the pause: the map is back", map_state == MAP_SHOWS);
  fail_with = GAUGE_NO_PLACE; run(300000); check("the driver hides the map for five minutes: still tried", phase == ON); fail_with = 0; run(16000); check("shown again: the map is back", map_state == MAP_SHOWS);
  map_turn(0); run(3000); check("Stop: it ends", phase == OFF && !wanted && removed); run(60000); check("and does not begin again", phase == OFF);
  map_turn(1); run(400); there_is.map_on = 1; run(1000); check("tapped again with the same iPhone: the map is back", map_state == MAP_SHOWS);
  fail_with = GAUGE_NO_DECODER; run(200); map_turn(0); run(3000); check("Stop in a pause: it ends", phase == OFF); 

  app(1, 0, 0); run(400); the_car.library = 0x100000; plug(); sending = 0; run(120000); check("CarPlay without a map for two minutes: it goes on waiting", phase == ON && map_state == MAP_ASKED); sending = 1; run(400); check("Maps is opened: the map shows", map_state == MAP_SHOWS);
  app(1, 1, 0); run(5000); check("the last run died with the map: nothing begins by itself, and the mark is used up", phase == OFF && !wanted && !marks[1] && marks[0]);
  map_turn(1); run(400); check("a tap begins it all the same", phase == ON);
  app(1, 2, 0); run(400); check("it was only once, as after a drive of less than a minute: the map begins, and that is noted", phase == ON && marks[8] && !marks[1]); plug(); run(400); check("the first mark is there again meanwhile", marks[1] && marks[8]); run(61000); check("a good minute: all is forgotten", map_state == MAP_SHOWS && !marks[1] && !marks[8]);
  keeps_rate = 1; app(1, 0, 0); map_choose_rate(RATE_FULL); app(1, 2, 0); run(400); check("and it has its speed still", map_rate == RATE_FULL && phase == ON); app(1, 1, 0); run(400); check("not after two", map_rate == RATE_USUAL && phase == OFF && !marks[8]); keeps_rate = 0;
  app(1, 0, 1); run(5000); check("the last start ended badly: nothing begins by itself", phase == OFF && !wanted);
  app(1, 0, 0); the_car.library = 0; run(20000); check("the car's library is not there yet: it waits", phase == OFF && wanted == MAP_TEST && !map_state); the_car.library = 0x100000; run(400); check("and begins when it is", phase == ON);
  app(1, 0, 0); the_car.library = 0; run(61000); check("it never comes: said after a minute", phase == OFF && !wanted && map_state == RESIZE_OTHER_CAR);
  app(1, 0, 0); run(400); plug(); run(400); check("the iPhone that connects next hears of the map", resize_placed());
  for (int i = 0; i < 2; i++) { resize_gone(); check("DiPO.exe has ended: the map is kept on, and there is no mark", phase == OFF && wanted == MAP_TEST && !marks[1] && !resize_placed()); unplug(); run(3000); check("not at once", phase == OFF); run(6000); check("it begins with the new one", phase == ON && resize_placed()); plug(); run(400); }
  resize_gone(); check("a third time it is off, without a mark", phase == OFF && !wanted && !marks[1] && resize_placed());
  ended = 0; carplay_high = HIGH_ON; app(1, 0, 0); map_rate = RATE_FULL; look_choose(LOOK_SMOOTH, 1); run(400); wishes *hw = &want[MAP_TEST];
  check("with High resolution the map is as large as CarPlay's picture, and 30 are asked for, not 60", hw->map_width == HIGH_W && hw->map_height == HIGH_H && map_told == RATE_CHIPS && map_wide());
  check("the iPhone draws in the middle of it, on whole blocks", hw->map_area[2] == MAP_W && hw->map_area[3] == MAP_H && !(hw->map_area[0] % 16) && !(hw->map_area[1] % 16) && hw->map_area[0] + MAP_W <= HIGH_W && hw->map_area[1] + MAP_H <= HIGH_H);
  carplay_high = HIGH_FAILED; run(20000); check("the finer picture is given up: the map begins anew in the usual size", phase == ON && hw->map_width == FULL_W && hw->map_height == FULL_H && map_told == RATE_FULL);
  { int had = map_rate; map_rate = RATE_FULL; rate_look slow = { .came = 160, .shown = 62, .passed = 100, .late = 0, .ms = RATE_LOOK_MS }; chips_gone = 1; for (int i = 0; i < 40; i++) map_load(&slow); check("the chips were turned down, and the processor is slow with the large picture: the chosen 60 stays", map_rate == RATE_FULL); chips_gone = 0; map_rate = had; }
  carplay_high = HIGH_OFF; run(400); plug(); run(2000); check("(the map is on in the usual size)", phase == ON && placed);
  carplay_high = HIGH_ON; check("High resolution is turned on while the map is on: the iPhone is not made to connect again before the map is ready for it", !resize_placed()); int early = 0; for (int i = 0; i < 100 && !resize_placed(); i++) { run(40); early |= resize_placed() && hw->map_width != HIGH_W; }
  check("and then both are of one size", !early && resize_placed() && phase == ON && hw->map_width == HIGH_W && hw->map_height == HIGH_H && map_told == RATE_CHIPS); int same = begins; run(20000); check("once, and not again and again", begins <= same + 1 && hw->map_width == HIGH_W);
  carplay_high = HIGH_OFF; run(20000); check("turned off again: the usual size", phase == ON && hw->map_width == FULL_W && resize_placed());
  carplay_high = HIGH_ON; app(1, 0, 0); map_rate = RATE_FULL; look_choose(LOOK_SMOOTH, 1); run(400); no_map_said = 0; tells_fps = 30; plug(); run(3000); check("(the map is there beside High resolution)", map_state == MAP_SHOWS && hw->map_width == HIGH_W); sending = 0; run(120000); check("it goes on for minutes, also if it stands still", !no_map_said && carplay_high == HIGH_ON); unplug(); run(1000);
  carplay_high = HIGH_ON; app(1, 0, 0); map_rate = RATE_FULL; look_choose(LOOK_SMOOTH, 1); run(400); run(60000); check("nobody is connected: High resolution stays", !no_map_said); tells_fps = 30; plug(); sending = 0; run(20000); check("CarPlay is there, and no map yet: it has its time", !no_map_said && carplay_high == HIGH_ON); run(8000);
  check("NO MAP COMES WITH BOTH IN THE DECODER: a size in between for both, and the iPhone is to connect again", !no_map_said && carplay_high == HIGH_ON && rejoined == 1 && marks[12] && !marks[9]); run(2000);
  check("the size in between: the map is a part of it, on whole blocks, and CarPlay is told the same", phase == ON && resize_placed() && hw->map_width == MID_W && hw->map_height == MID_H && !(hw->map_area[0] % 16) && !(hw->map_area[1] % 16) && hw->map_area[0] + MAP_W <= MID_W && hw->map_area[1] + MAP_H <= MID_H && map_told == RATE_CHIPS && map_wide() && map_middle());
  { int b = begins; unplug(); run(1000); sending = 1; tells_fps = 30; plug(); run(3000); check("and there it is, beside High resolution", map_state == MAP_SHOWS && carplay_high == HIGH_ON); run(120000); check("and stays", map_state == MAP_SHOWS && begins <= b + 1 && !no_map_said && rejoined == 1);
    map_piles_up(); run(400); check("the decoder cannot keep up with both: the map by the processor", rejoined == 2 && marks[9] && !marks[12] && !no_map_said); unplug(); fine_apart = 0; fine_middle = -1; marks[9] = 0; marks[12] = 1; rejoined = 0; app(1, 0, 0); map_rate = RATE_FULL; look_choose(LOOK_SMOOTH, 1); run(400); check("the next start knows the size", hw->map_width == MID_W); tells_fps = 30; plug(); sending = 0; run(28000); }
  check("NO MAP COMES THAT WAY EITHER: High resolution stays, and the iPhone is to connect again", !no_map_said && carplay_high == HIGH_ON && rejoined == 1 && marks[9] && !marks[12]); check("but not before the map is ready for it", phase != ON ? !resize_placed() : 1); run(2000);
  check("the map is the small one now, by the processor", phase == ON && resize_placed() && hw->map_width == MAP_W && hw->map_height == MAP_H && map_told == RATE_MOST && !map_wide()); int begun = begins; unplug(); run(1000); sending = 1; tells_fps = 25; plug(); run(3000); check("AND THERE IT IS, beside High resolution", map_state == MAP_SHOWS && carplay_high == HIGH_ON); run(120000); check("and stays", map_state == MAP_SHOWS && begins <= begun + 1 && !no_map_said && rejoined == 1);
  { rate_look slow = { .came = 250, .shown = 60, .passed = 180, .late = 90, .ms = RATE_LOOK_MS }; for (int i = 0; i < 9; i++) map_load(&slow); check("25 are too many for the processor: 20 from the next time, and the chosen speed stays", marks[10] && !marks[11] && map_rate == RATE_FULL); marks[10] = 0; strikes = 0; }
  carplay_high = HIGH_OFF; run(2000); check("High resolution is turned off: the large picture for both again", phase == ON && hw->map_width == FULL_W && map_told == RATE_FULL && map_wide()); unplug(); carplay_high = HIGH_ON; run(2000); check("and on again: at once the way that is known to go", phase == ON && hw->map_width == MAP_W);
  fine_apart = -1; app(1, 0, 0); map_rate = RATE_FULL; look_choose(LOOK_SMOOTH, 1); marks[9] = 1; run(400); check("the next start knows it", hw->map_width == MAP_W); tells_fps = 25; plug(); sending = 0; run(35000); check("no map that way either: it has its time", !no_map_said); run(10000); check("then High resolution goes off by itself, once", no_map_said == 1 && carplay_high == HIGH_NO_MAP); run(2000); check("and the map is to come in the usual size", phase == ON && hw->map_width == FULL_W && resize_placed());
  unplug(); run(1000); tells_fps = 60; plug(); run(3000); check("and there it is", map_state == MAP_SHOWS && no_map_said == 1); unplug();
  map_choose_rate(RATE_FULL); check("a speed is chosen: all is tried anew", !fine_apart && !marks[9]);
  carplay_high = HIGH_ON; app(1, 0, 0); map_rate = RATE_FULL; look_choose(LOOK_SMOOTH, 1); run(400); no_map_said = rejoined = 0; tells_fps = 30; plug(); run(200); chips_refused = 1; run(200); check("the chips refuse the two: the other way at once", !no_map_said && rejoined == 1 && marks[9]); chips_refused = 0; unplug(); fine_apart = 0; marks[9] = 0; tells_fps = 0; carplay_high = HIGH_OFF; app(1, 0, 0); map_rate = RATE_FULL; look_choose(LOOK_SMOOTH, 1); run(400);
  u32 all_of_it = hw->map_safe[3]; look_choose(LOOK_PLAYER, 1); run(20000); check("what is free is high enough for iOS to place the turn and the arrival time by itself, also beside the song's line", (PLAYER_Y - MAP_Y) * 0.3 * MAP_WIDE_MM / MAP_W > 115 * 0.153 && all_of_it >= PLAYER_Y - MAP_Y);
  check("the song's line is turned on while the map is on: the next connection knows of it", phase == ON && hw->map_safe[3] == PLAYER_Y - MAP_Y && resize_placed());
  design_is = DESIGN_PILL; run(20000); check("a pill is chosen while the map is on: it is one, in the same place", phase == ON && player_design == DESIGN_PILL && player_y == PLAYER_Y); design_is = DESIGN_CARD; run(20000); check("a card: it gets its rows, and the iPhone others for them", phase == ON && player_design == DESIGN_CARD && player_y == PLAYER_CARD_Y && hw->map_safe[3] == PLAYER_CARD_Y - CARD_MAP_Y && hw->map_safe[3] >= 327); design_is = 0; run(20000); check("a line again", player_design == DESIGN_LINE && player_y == PLAYER_Y && hw->map_safe[3] == PLAYER_Y - MAP_Y); look_choose(LOOK_PLAYER, 0); run(20000); check("and off", hw->map_safe[3] == all_of_it); unplug();
  { static const int N[SIZES_ALL] = { 8, 6, 9, 7, 5 }; int well = 1, near_it = 1; for (design_is = 0; design_is < DESIGNS; design_is++) for (int top = 0; top < 2; top++) for (int fine = 0; fine < 2; fine++) for (int k = 0; k < SIZES_ALL; k++) {      /* each size of the letters, with the line below and above, in each picture */
      carplay_high = fine ? HIGH_ON : HIGH_OFF; look_choose(LOOK_LARGE, k); line_top = top; look_choose(LOOK_PLAYER, 1); app(1, 0, 0); look_choose(LOOK_LARGE, k); map_rate = RATE_CHIPS; look_choose(LOOK_SMOOTH, 1); run(400);
      const u32 *a = want[MAP_TEST].map_area, *s = want[MAP_TEST].map_safe; u32 w = want[MAP_TEST].map_width, h = want[MAP_TEST].map_height; int n = N[k];
      well &= a[2] == (u32)(GAUGE_W * n / 8) && a[3] == (u32)(GAUGE_H * n / 8) && !(a[0] & 1) && !(a[1] & 1) && a[0] + a[2] <= w && a[1] + a[3] <= h && !(s[1] & 1) && !(s[3] & 1) && s[0] >= a[0] && s[1] >= a[1] && s[0] + s[2] <= a[0] + a[2] && s[1] + s[3] <= a[1] + a[3];
      int from = (int)(s[1] - a[1]) * 8 / n, to = (int)(s[1] + s[3] - a[1]) * 8 / n; near_it &= player_design == design_is && (top ? from >= player_y + player_high() - 1 && to <= 382 : to <= player_y + 1) && player_y + player_high() <= 380 && to - from >= 326; if (!well || !near_it) { printf("      size %d, top %d, fine %d: %u,%u %ux%u of %ux%u; free %u,%u %ux%u\n", k, top, fine, a[0], a[1], a[2], a[3], w, h, s[0], s[1], s[2], s[3]); break; } }
    check("letters of each size: the map is in the picture, at even places, and what is free in it", well); check("the song's line, below or above: the iPhone leaves it free, and has enough rows for the arrival time", near_it);
    design_is = 0; second_no_size = 1; map_live(&(rate_look){ .ms = 5000, .shown = 100 }); check("the chips refuse a size: the usual one from the next connection on", look_is(LOOK_LARGE) == SIZE_NORMAL && !second_no_size); line_top = 0; large = 0; look_choose(LOOK_PLAYER, 0); carplay_high = HIGH_ON; app(1, 0, 0); map_rate = RATE_FULL; look_choose(LOOK_SMOOTH, 1); run(400); }
  u32 seen = hw->map_safe[3]; carplay_high = HIGH_OFF; look_choose(LOOK_PLAYER, 1); app(1, 0, 0); map_rate = RATE_FULL; look_choose(LOOK_SMOOTH, 1); run(400); check("the song's line has its place below what is to be read", hw->map_safe[3] < seen && hw->map_safe[1] - hw->map_area[1] + hw->map_safe[3] <= PLAYER_Y && PLAYER_Y + PLAYER_H <= MAP_H); look_choose(LOOK_PLAYER, 0); look_choose(LOOK_SMOOTH, 0);
  app(1, 0, 0); run(400); plug(); run(400); resize_end(); check("the app is closed in the first minute: no mark is left", !marks[1] && marks[0]);
  app(0, 0, 0); map_keep(1); run(400); check("the switch begins it", phase == ON && marks[0]); map_keep(0); plug(); run(400); check("switched off: this one goes on", map_state == MAP_SHOWS && !marks[0]); fail_with = GAUGE_NO_DECODER; run(400); check("but does not come back", phase == OFF);
  app(1, 0, 0); run(400); plug(); run(2000); gauge_shown = 0; fail_with = GAUGE_NO_DECODER; run(200); decoder_bad = 1; run(10000); check("the decoder cannot begin again: it ends", phase == OFF && map_state == GAUGE_NO_DECODER);

  { /* rate.c */
    int k = 0; rate_look well = { 5000, 100, 5, 0, 200, 95, 0 }, slow = { 5000, 100, 40, 0, 0 }, late = { 5000, 100, 0, 1, 0 }, crowded = { 5000, 100, 0, 0, 2500 }, brief = { 900, 10, 10, 1, 900 };
    check("rate: a good minute changes nothing", ({ int n = 0; for (int i = 0; i < 12; i++) n += rate_too_many(&k, 25, &well); !n && !k; }));
    check("rate: one bad line is forgiven", !rate_too_many(&k, 25, &slow) && !rate_too_many(&k, 25, &well) && !k);
    check("rate: three bad ones, of each kind, are too many", !rate_too_many(&k, 25, &slow) && !rate_too_many(&k, 25, &late) && rate_too_many(&k, 25, &crowded) && !k);
    check("rate: a short line does not count", !rate_too_many(&k, 25, &brief) && !k);
    check("rate: only the five", rate_known(20) == 20 && rate_known(25) == 25 && rate_known(30) == 30 && rate_known(60) == 60 && rate_known(45) == 15 && rate_known(0) == 15);
    check("rate: below them", rate_below(60) == 30 && rate_below(30) == 15 && rate_below(25) == 20 && rate_below(20) == 15);
    rate_look chips = { 5000, 150, 0, 0, 0, 148, 1 }, half = { 5000, 150, 0, 0, 0, 60, 1 };
    check("rate: by the chips all is well", ({ int n = 0; for (int i = 0; i < 40; i++) n += rate_too_many(&k, 30, &chips); !n && !k; }));
    check("rate: they have a minute to begin", ({ int n = 0; for (int i = 0; i < 11; i++) n += rate_too_many(&k, 30, &slow); !n; }) && rate_too_many(&k, 30, &slow) && !k);
    check("rate: and fewer than half are too few", ({ int n = 0; for (int i = 0; i < 11; i++) n += rate_too_many(&k, 30, &half); !n; }) && rate_too_many(&k, 30, &half) && !k);
    app(1, 0, 0); run(400); check("rate: 15 at first", want[MAP_TEST].map_fps == 15 && map_rate == 15);
    map_choose_rate(25); plug(); run(2000); check("rate: a choice while the map is on waits", want[MAP_TEST].map_fps == 15 && map_state == MAP_SHOWS); for (int i = 0; i < 9; i++) map_load(&late); check("rate: and what is seen meanwhile is not about it", map_rate == 25);
    map_turn(0); run(3000); map_turn(1); run(400); check("rate: it counts from the next time", want[MAP_TEST].map_fps == 25);
    for (int i = 0; i < 9; i++) map_load(&late); check("rate: too many, so 20 the next time, and not two steps at once; this one goes on", map_rate == 20 && want[MAP_TEST].map_fps == 25);
    map_turn(0); run(3000); map_turn(1); run(400); check("rate: 20", want[MAP_TEST].map_fps == 20); for (int i = 0; i < 9; i++) map_load(&slow); check("rate: and 15 after that", map_rate == 15);
    map_turn(0); run(3000); map_turn(1); run(400); for (int i = 0; i < 99; i++) map_load(&late); check("rate: never less than 15", map_rate == 15 && want[MAP_TEST].map_fps == 15);
    keeps_rate = 1; map_choose_rate(20); map_large(1); app(1, 0, 0); run(400); check("rate: it and large text are kept over a restart", want[MAP_TEST].map_fps == 20 && want[MAP_TEST].map_width == MAP_W * 3 / 4 && large);
    app(1, 1, 0); run(400); check("rate: the last run died with the map, so 15 again", map_rate == 15 && !marks[2] && !marks[3]); app(1, 0, 0); run(400); check("rate: and it stays", want[MAP_TEST].map_fps == 15); keeps_rate = 0;
    app(1, 0, 0); the_car.library = 0x100000; map_choose_rate(20); map_choose_rate(25); check("rate: one mark only", !marks[2] && marks[3]);
  }
  { /* what the page says about the map's speed */
    app(1, 0, 0); map_choose_rate(20); map_turn(0); run(3000); map_turn(1); run(400); check("live: a new test begins at nothing, and knows what was asked for", map_told == 20 && !map_now && !map_best);
    map_live(&(rate_look){ 5000, 95, 0, 0, 0, 95 }); check("live: 95 in 5 s are 19", map_now == 19 && map_best == 19); map_live(&(rate_look){ 5010, 60, 10, 0, 0, 50 }); check("live: what was not drawn does not count, and the best stays", map_now == 10 && map_best == 19);
    map_live(&(rate_look){ 800, 80, 0, 0, 0, 80 }); check("live: a short time says nothing", map_now == 10); map_live(&(rate_look){ 5000, 0, 0, 0, 0 }); check("live: a map that stands still", !map_now && map_best == 19); map_choose_rate(15); unplug();
  }
  { /* by the unit's video chips */
    app(1, 0, 0); map_choose_rate(30); map_turn(0); run(3000); map_turn(1); run(400);
    check("chips: 30 are asked for in a picture as large as CarPlay's, and the map is a part of it", want[MAP_TEST].map_fps == 30 && want[MAP_TEST].map_width == FULL_W && want[MAP_TEST].map_height == FULL_H && want[MAP_TEST].map_area[2] == MAP_W && part_wide && smooth && marks[6] && !marks[7]);
    tells_fps = 30; plug(); run(2000); check("chips: the map shows", map_state == MAP_SHOWS && map_told == 30);
    map_live(&(rate_look){ 5000, 148, 0, 0, 0, 147, 1 }); check("chips: the page hears that they draw, and how many", map_now == 29 && map_chips);
    keeps_rate = 1; app(1, 0, 0); run(400); check("chips: kept over a restart", want[MAP_TEST].map_fps == 30 && map_rate == 30 && smooth);
    app(1, 0, 0); chips_refused = 1; map_turn(0); run(3000); map_turn(1); run(400); check("chips: this unit's cannot: 15 by the processor, in the small picture, and the choice stays", want[MAP_TEST].map_fps == 15 && want[MAP_TEST].map_width == MAP_W && !part_wide && map_rate == 30);
    app(1, 1, 0); run(400); check("chips: the last run died with the map: 15 again", map_rate == 15 && !smooth && !marks[6]);
    app(1, 0, 0); map_choose_rate(60); map_turn(0); run(3000); map_turn(1); run(400); check("chips: 60, a trial", want[MAP_TEST].map_fps == 60 && marks[7] && !marks[6]);
    rate_look poor = { 5000, 200, 0, 1, 0, 40, 1 }; dim_quick = 1; for (int i = 0; i < 12; i++) map_load(&poor); check("chips: too many: only our own pictures stop, and the choice stays", map_rate == RATE_FULL && !dim_quick && !marks[6] && marks[7]);
    { rate_look fine = { 5000, 150, 0, 0, 0, 150, 1 }; quick_may = 1; map_live(&fine); int early = dim_quick; run(QUICK_AGAIN_MS + 1000); map_live(&fine); check("chips: and after two minutes there are some again", !early && dim_quick); }
    dim_quick = 1; for (int i = 0; i < 24; i++) map_load(&poor); check("chips: too many also without ours: 30 the next time", map_rate == 30 && marks[6] && !marks[7]);
    tells_fps = 60; plug(); sending = 0; run(62000); check("chips: no map in the large picture within a minute: once more", wanted == MAP_TEST || phase == ON); unplug(); run(3000);
    check("chips: and then in the small one", phase == ON && want[MAP_TEST].map_width == MAP_W && want[MAP_TEST].map_fps == 15); tells_fps = 15; plug(); run(2000); check("chips: which comes", map_state == MAP_SHOWS); keeps_rate = 0; unplug();
  }
  { /* wireless adapters: the iPhone is behind them */
    app(1, 0, 0); run(400);
    for (int i = 0; i < 2; i++) { plug(); sending = 0; run(6000); unplug(); run(4000); } check("adapter: two that break off are nothing", phase == ON && !map_refused);
    plug(); sending = 0; run(6000); unplug(); run(4000); check("adapter: the third: CarPlay goes on without the map, and the page knows why", phase == OFF && !wanted && map_refused && map_state == MAP_NONE && removed && marks[0]);
    plug(); sending = 0; run(60000); check("adapter: and stays without it", phase == OFF); unplug(); map_turn(1); run(400); check("adapter: a tap tries it again", phase == ON && !map_refused);
    app(1, 0, 0); run(400); for (int i = 0; i < 9; i++) { plug(); run(6000); unplug(); run(4000); } check("adapter: with a map that comes, short drives do no harm", phase == ON && !map_refused);
    app(1, 0, 0); run(400); for (int i = 0; i < 9; i++) { plug(); sending = 0; run(30000); unplug(); run(4000); } check("adapter: nor connections that last, without a map", phase == ON && !map_refused);
    app(1, 0, 0); run(400); for (int i = 0; i < 3; i++) { plug(); sending = 0; run(5000); } run(400); plug(); sending = 0; run(400); check("adapter: one connection right after the other", phase != ON && map_refused); unplug();
  }
  { /* light or dark: the iPhone's side counts what it hears, and the car says its own word in between */
    app(1, 0, 0); run(400); int heard = 0; u32 last = 9;
#define HEAR(ms) for (u32 e = 0; e < (ms); e += 40) { if (there_is.night_wanted) { there_is.night_wanted = 0; heard++; last = there_is.night; } run(40); }
    plug(); there_is.screen_up = 1; HEAR(60000); check("night: auto: nothing is said, the car does it", !heard && !there_is.night);
    night_is = NIGHT_DARK; HEAR(400); check("night: dark, at once", heard == 1 && last == NIGHT_DARK); last = 9; HEAR(16000); check("night: and again, as the car may have said something else", heard == 2 && last == NIGHT_DARK);
    night_is = NIGHT_LIGHT; HEAR(400); check("night: light, at once", heard == 3 && last == NIGHT_LIGHT); unplug(); there_is.screen_up = 0; HEAR(60000); check("night: nobody is there to hear it", heard == 3 && there_is.night == NIGHT_LIGHT);
    plug(); there_is.screen_up = 1; HEAR(400); check("night: the next connection hears it", heard == 4); night_is = NIGHT_BY_CAR; HEAR(60000); check("night: auto again: the car's word counts from then on", heard == 4 && there_is.night == NIGHT_BY_CAR && map_state == MAP_SHOWS); unplug();
  }
  { /* what the map shows: the iPhone's side writes down each address that it is told */
    char told[12][URL_BYTES]; int n = 0; u32 at[12];
#define LISTEN(ms) for (u32 e = 0; e < (ms); e += 40) { if (there_is.show_wanted) { there_is.show_wanted = 0; if (n < 12) { strcpy(told[n], there_is.map_url[there_is.url_now % URLS]); at[n++] = now_ms; } } there_is.key_wanted = 0; run(40); }
#define VIEW(u) { url_is = u; url_changes++; }
    const char *both = "maps:/car/instrumentcluster?showETA=yes", *map_only = "maps:/car/instrumentcluster/map?showETA=yes", *card = "maps:/car/instrumentcluster/instructioncard?showETA=yes";
    url_is = both; app(1, 0, 0); LISTEN(400); plug(); LISTEN(12000); check("view: the map is there", map_state == MAP_SHOWS); n = 0;
    VIEW(map_only); LISTEN(3000); check("view: map only, at once", n == 1 && !strcmp(told[0], map_only)); VIEW(card); LISTEN(3000); check("view: turn only, at once", n == 2 && !strcmp(told[1], card));
    VIEW(both); LISTEN(3000); check("view: back to both: the map alone first, and then both", n == 4 && !strcmp(told[2], map_only) && !strcmp(told[3], both) && at[3] - at[2] >= BRIDGE_MS && at[3] - at[2] < 2000);
    LISTEN(5000); check("view: and nothing more", n == 4); VIEW(card); LISTEN(2000); VIEW(map_only); LISTEN(3000); check("view: from turn only to the map: no way round", n == 6 && !strcmp(told[5], map_only));
    VIEW(card); LISTEN(2000); n = 0; VIEW(both); LISTEN(200); VIEW(card); LISTEN(3000); check("view: tapped on meanwhile: the last one counts", n >= 1 && !strcmp(told[n - 1], card)); n = 0; VIEW(both); LISTEN(3000); check("view: and back again", n == 2 && !strcmp(told[1], both));
    for (int i = 0; i < 9; i++) { VIEW(i % 3 == 0 ? map_only : i % 3 == 1 ? card : both); LISTEN(120); } n = 0; LISTEN(4000); check("view: many quick taps end at the last one", !strcmp(there_is.map_url[there_is.url_now % URLS], both)); check("view: the map is still there", map_state == MAP_SHOWS && phase == ON); url_is = "m"; unplug();
  }
  { /* the size button, with an iPhone that answers after 200 ms and then sends a whole picture */
    u32 due = 0; int no = 0;
#define PHONE(ms) for (u32 e = 0; e < (ms); e += 40) { the_car.pictures++; if (there_is.session && there_is.area_wanted != there_is.area_now) { if (!due) due = now_ms + 200; else if (now_ms >= due) { due = 0; if (no) there_is.area_wanted = there_is.area_now; else { there_is.area_now = there_is.area_wanted; the_car.keys++; } there_is.answers++; } } run(40); }
#define TAP(area) { there_is.asks++; there_is.ask_how = ASK_INDEX; there_is.ask_area = (area); }
    app(0, 0, 0); sending = 0; resize_turn(RESIZE_BY_BUTTON); PHONE(400); check("size: it begins, and waits for an iPhone", phase == ON && mode == BUTTON_TEST && resize_state == RESIZE_WAITS && !map_state && !begins);
    plug(); sending = 0; there_is.areas_offered++; there_is.button = 1; there_is.setups++; the_car.keys++; PHONE(2000); check("size: the iPhone knows both sizes, and CarPlay is large", resize_state == RESIZE_READY && there_is.area_wanted == AREA_FULL);
    int well = 1; for (int i = 0; i < 40 && well; i++) { TAP(i % 2 ? AREA_FULL : AREA_SMALL); PHONE(1500); well = resize_state == (i % 2 ? RESIZE_READY : RESIZE_SMALL) && phase == ON; }
    check("size: forty taps on the iPhone's button: smaller and larger each time", well);
    TAP(AREA_SMALL); PHONE(1500); resize_to(0); PHONE(1500); check("size: a tap below the small one makes it large", resize_state == RESIZE_READY);
    for (int i = 0; i < 5; i++) TAP(i % 2 ? AREA_FULL : AREA_SMALL); PHONE(3000); check("size: five quick taps: the last one counts", resize_state == RESIZE_SMALL);
    the_car.covered = 1; carplay_live = LIVE_ASKED; PHONE(8000); the_car.covered = 0; carplay_live = LIVE_YES; the_car.keys++; there_is.setups++; PHONE(3000); check("size: the reversing camera while it is small: the button still works afterwards", phase == ON && resize_state >= RESIZE_READY && resize_state <= RESIZE_SMALL);
    TAP(AREA_FULL); PHONE(1500); check("size: and large again", resize_state == RESIZE_READY);
    no = 1; TAP(AREA_SMALL); PHONE(2000); check("size: the iPhone says no: CarPlay stays large, and it goes on", phase == ON && resize_state == RESIZE_NO && !resize_covers(300, 700)); no = 0;
    unplug(); PHONE(2000); check("size: unplugged: it waits", phase == ON && resize_state == RESIZE_WAITS); there_is.area_now = there_is.area_wanted = AREA_FULL; plug(); sending = 0; there_is.areas_offered++; the_car.keys++; PHONE(2000); TAP(AREA_SMALL); PHONE(1500); check("size: the next connection: it works", resize_state == RESIZE_SMALL);
    resize_turn(0); PHONE(4000); check("size: turned off while small: CarPlay is large first, and then our code is let go", phase == OFF && there_is.area_now == AREA_FULL && removed); check("size: the map was never begun", !begins);
  }
  { app(0, 0, 0); check("fill: on at first", resize_fills == 1); resize_fill(0); app(0, 0, 0); check("fill: off is kept over a restart", !resize_fills && marks[5]); resize_fill(1); app(0, 0, 0); check("fill: and on", resize_fills && !marks[5]); }
  { /* the size button: whose a finger is */
    int all = 0, some = 0; wanted = BUTTON_TEST;
    for (int is = RESIZE_WAITS; is <= RESIZE_MUTE; is++) for (int y = 0; y < 856; y += 4) for (int x = 0; x < 748; x += 4) { resize_state = is; int ours = resize_covers(x, y); if (is != RESIZE_SMALL) all += ours; else some += ours != (y >= SMALL_H); }
    check("size button: CarPlay is large, and every finger is the iPhone's", !all); resize_state = RESIZE_SMALL; check("size button: CarPlay is small, and what is below is the page's", !some && resize_covers(300, SMALL_H) && !resize_covers(300, SMALL_H - 1)); wanted = NO_TEST; resize_state = 0;
  }
  printf("%d checks, %d failed\n", checks, fails);
  return fails != 0;
}
