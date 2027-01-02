/* player_test.c - the song's line below the driver map (view/player.c, view/song.c) on a PC. tests/keep.py runs it. With a name behind it, it draws some of them there, for a look */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../view/player.c"
#include "../view/known.c"
#undef near
#include "../view/util.c"
static int checks, fails;
static void check(const char *what, int ok) { checks++; fails += !ok; printf("%s %s\n", ok ? "ok   " : "FAIL ", what); }
static u16 *wide(u16 *to, const char *s) { int n = 0; const u8 *p = (const u8 *)s; while (*p && n < SONG_ROOM - 1) { u32 c = *p++; if (c >= 0xE0) { c = (c & 15) << 12 | (p[0] & 63) << 6 | (p[1] & 63); p += 2; } else if (c >= 0xC0) c = (c & 31) << 6 | (*p++ & 63); to[n++] = (u16)c; } to[n] = 0; return to; }
static song one(const char *title, const char *artist, int plays) { song s; memset(&s, 0, sizeof s); wide(s.title, title); wide(s.artist, artist); s.plays = plays; return s; }
static int lit(const u32 *p, int from, int to) { int n = 0; for (int y = 4; y < PLAYER_H; y++) for (int x = from; x < to; x++) n += p[y * PLAYER_W + x] != GROUND; return n; }
static FILE *out; static int drawn_n;
static void keep(void) { const u32 *p = player_strip(); if (out && p) { for (int i = 0; i < PLAYER_W * PLAYER_H; i++) { u8 c[3] = { p[i] >> 16, p[i] >> 8, p[i] }; fwrite(c, 1, 3, out); } drawn_n++; } }

/* ---- the car's CarPlay program: a manager, a store of five songs, and texts ---- */
#undef memcpy
static int is_logged, told_name;
#include "../tests/song_car.h"
#define TRIED L"car-try"
int carplay_marked(const wchar_t *n) { return 0; } int carplay_mark(const wchar_t *n, int on) { return 1; } void box_step(const char *f, ...) { } HANDLE dll_load(const char *n) { return 0; } void *dll_function(HANDLE d, const char *n) { return 0; }
#define looked car_looked
#define state car_state
#define car_lines car_lines_
#include "../view/car.c"
#undef car_lines
#undef looked
#undef state

/* ---- calls: records of 28 bytes, as DiPO.exe has them ---- */
enum { LIST_AT = 0x8000, WHO_AT = 0x9000 };
static void car_call(int which, int how, int state, const char *number, const char *name)
{
  u32 e = LIST_AT + 28 * which;
  w32(e, state); w32(e + 4, 7 + which); w32(e + 8, 0); text_at(e + 12, WHO_AT + 0x400 * which, how, number); text_at(e + 20, WHO_AT + 0x400 * which + 0x200, how, name);
}
static int colour_of(void) { return player_strip() ? (int)(player_strip()[PLAYER_W * 20 + 4] & 0xFFFFFF) : 0; }
static int named(const char *t) { u16 a[SONG_ROOM]; return call.is.state && same(call.is.name, wide(a, t)); }
static void looks(u32 *t, int n, int calls_n) { for (; n; n--) { call_look(*t += 250, calls_n ? BASE + LIST_AT : 0, BASE + LIST_AT + 28 * calls_n); song_look(*t, 1); } }
static void calls(void)
{
  u32 t = 90000000; int well = 0, bare = 0, none = 0;
  for (int how = 0; how < WAYS_ALL; how++) {
    way = NOT_YET; sure = 0; memset(mem, 0, sizeof mem); looks(&t, 3, 0);
    car_call(0, how, 3, "+1 (555) 010-0142", "Anna Berg"); looks(&t, 2, 1); well += named("Anna Berg") && call.is.state == CALL_COMES && colour_of() == (CALLS & 0xFFFFFF);
    looks(&t, 1, 0); none += !player_strip(); car_call(0, how, 3, "+15550100142", ""); looks(&t, 2, 1); bare += named("+15550100142"); looks(&t, 1, 0);
  }
  check("a call rings: who it is, with each way a text may lie, and before any song", well == WAYS_ALL); check("a number without a name: the number", bare == WAYS_ALL); check("it ends: the line goes at once", none == WAYS_ALL);
  memset(mem, 0, sizeof mem); way = NOT_YET; sure = 0; player_pops(1); car_song(0, 2, "Blinding Lights", "The Weeknd", 1); looks(&t, 8, 0); check("the first song does not stand out", colour_of() == (GROUND & 0xFFFFFF));
  car_song(1, 2, "As It Was", "Harry Styles", 1); looks(&t, 2, 0); check("a new song stands out", says("As It Was", "Harry Styles") && colour_of() == (EDGE & 0xFFFFFF)); keep(); looks(&t, 14, 0); check("still after 3 seconds", colour_of() == (EDGE & 0xFFFFFF)); looks(&t, 6, 0); check("and not after 5", colour_of() == (GROUND & 0xFFFFFF)); keep();
  car_call(0, 2, 3, "+15550100142", "Anna Berg"); looks(&t, 2, 1); check("a call comes while music plays: it has the place", named("Anna Berg") && colour_of() == (CALLS & 0xFFFFFF)); keep();
  car_call(0, 2, 1, "+15550100142", "Anna Berg"); looks(&t, 2, 1); u32 from = call.since; looks(&t, 260, 1); check("it is answered: and its time", call.is.state == CALL_ON && call.since == from && t - from == 65000 && colour_of() == (GROUND & 0xFFFFFF)); keep();
  car_call(1, 2, 3, "+15550100177", "Dr. Müller"); looks(&t, 2, 2); check("a second one rings: that one", named("Dr. Müller")); car_call(1, 2, 1, "+15550100177", "Dr. Müller"); car_call(0, 2, 2, "+15550100142", "Anna Berg"); looks(&t, 2, 2); check("the first one waits: the other", named("Dr. Müller") && call.is.state == CALL_ON);
  looks(&t, 1, 0); check("over: the song is there again, and does not stand out", says("As It Was", "Harry Styles") && player_strip() && colour_of() == (GROUND & 0xFFFFFF));
  car_call(0, 2, 4, "+15550100142", "A name that is much too long for this line, and goes on and on without any end"); looks(&t, 2, 1); check("we call somebody", call.is.state == CALL_GOES_OUT); keep(); looks(&t, 1, 0);
  car_call(0, 2, 3, "", ""); looks(&t, 2, 1); check("a call without a number: a phone call, no name", call.is.state == CALL_COMES && !call.is.name[0]); keep(); looks(&t, 1, 0);
  car_call(0, 2, 6, "+15550100142", "Anna Berg"); looks(&t, 3, 1); check("one that has ended and is still in the list", !call.is.state);
  car_call(0, 2, 3, "+15550100142", "Anna Berg"); looks(&t, 1, 1); check("read once only: not yet", !call.is.state); w32(LIST_AT + 24, 0x10); looks(&t, 1, 1); looks(&t, 1, 0);
  player_on = 0; car_call(0, 2, 3, "+15550100142", "Anna Berg"); looks(&t, 3, 1); check("turned off: nothing", !call.is.state && !player_strip()); player_on = 1; looks(&t, 3, 0);
  srand(12); int odd = 0; for (int i = 0; i < 20000; i++) { for (int k = 0; k < 0x400; k++) mem[LIST_AT + k] = rand(); u32 r = rand(); call_look(t += 250, i & 1 ? BASE + LIST_AT : r * 4u, i & 1 ? BASE + LIST_AT + 28 * (rand() % 9) : r * 4u + rand() % 300); odd += call.is.state && call.is.name[0]; }
  check("a list full of anything: read without harm, and no name out of it", !odd); looks(&t, 2, 0);
  is_logged = 0; check("neither a name nor a number is in the log", !told_name);
}

/* ---- 0.16.0: how far a song is, what comes next, and all that can be chosen ---- */
static int bar_now(void) { const u32 *p = player_strip(); int n = 0; if (!p) return -1; for (int x = 0; x < PLAYER_W; x++) n += p[PLAYER_W + x] == EDGE; return n; }
static void plays(const char *title, const char *artist, int secs);
static u32 drive_t;
/* ---- what the car says, and how it moves: car.c's own words from what the unit gives ---- */
static u32 car_t; static int car_e, car_clock;
#define NOWT() ((u32)(GetTickCount()))
static void fix_is(int speed, int turn, int height, u32 at)      /* as the unit calls it, and then as if that had been at `at` */
{
  car_clock = (int)(at / 1000 % 3600);
  on_fix(0, 1, 1, (int)((u32)height << 16 | (u32)(turn & 0xFFFF)), speed, (int)((u32)(car_clock % 60) << 24 | (u32)(car_clock / 60) << 16), 0, 0, 0);
  fix.at = fix.spoke = at; take_fix(at);
}
static int is_text(const char *a, const char *b) { if (strcmp(a, b)) printf("      \"%s\", not \"%s\"\n", a, b); return !strcmp(a, b); }
static void car_and_road(void)
{
  char t[64]; values v; memset(&v, 0, sizeof v);
  gps.on = 1; car_t = 1000000; memset(&drive, 0, sizeof drive); memset(&moves, 0, sizeof moves); memset(&trip, 0, sizeof trip);
  road_text(t, 64, 1); check("road: nothing yet", !t[0]); force_text(t, 64); check("force: nothing yet", !t[0]); trip_text(t, 64, car_t, 1); check("trip: nothing yet", !t[0]);
  for (int i = 0; i <= 600; i++) fix_is(2000, 3150, 250 + i / 2, car_t += 1000);      /* ten minutes north west with 20 m/s, up by 0.5 m on 20 m: 2.5 % */
  road_text(t, 64, 1); check("road: where to, how high, how steep", is_text(t, "NW    1804 ft    Uphill 3%")); road_text(t, 64, 0); check("road: in meters", is_text(t, "NW    550 m    Uphill 3%"));
  trip_text(t, 64, car_t, 1); check("trip: ten minutes, 12 km", is_text(t, "Trip 0:09    7.4 mi    44 mph")); trip_text(t, 64, car_t, 0); check("trip: in km", is_text(t, "Trip 0:09    12.0 km    72 km/h"));
  force_text(t, 64); check("force: steady", is_text(t, "Steady    max 0.00 g"));
  fix_is(1700, 3150, 550, car_t += 1000); force_text(t, 64); check("force: braking by 3 m/s in a second", is_text(t, "Brake 0.30  max 0.30 g")); fix_is(1700, 3350, 550, car_t += 1000); force_text(t, 64); check("force: a bend to the right of 20 degrees a second", is_text(t, "Right 0.60  max 0.60 g")); fix_is(1700, 3350, 550, car_t += 1000);
  fix_is(1700, 50, 550, car_t += 1000); check("force: over north it is a small bend, too", moves.side > 0 && moves.side < 95); fix_is(1700, 50, 550, car_t += 1000); fix_is(1700, 1850, 550, car_t += 1000); check("force: what no car can do is not shown", !moves.side && moves.most < 100);
  fix_is(0, 0, 550, car_t += 1000); fix_is(0, 0, 550, car_t += 1000); check("road: a car that stands keeps its direction", moves.direction == 1851); { static const satellite s[8]; memset(&fix.anew, 0, 0); on_fix(0, 0, 0, 0, 0, 0, 0, s, 8); fix.at = car_t += 1000; take_fix(car_t); } road_text(t, 64, 1); check("road: no satellites, nothing is said", !t[0]);
  u32 cm = trip.cm; for (int i = 0; i < 1700; i++) fix_is(0, 0, 550, car_t += 1000); fix_is(1000, 0, 550, car_t += 1000); check("trip: a stop of less than half an hour belongs to it", trip.cm >= cm); for (int i = 0; i < 1900; i++) fix_is(0, 0, 550, car_t += 1000); check("trip: a longer one ends it", !trip.begun);
  fix_is(1000, 0, 550, car_t += 1000); take_fix(car_t += 6000); check("road: the receiver is silent", !moves.speaks); srand(5); for (int i = 0; i < 200000; i++) { fix_is(rand() % 12000 - 500, rand() % 4000 - 100, rand() % 12000 - 1000, car_t += 100 + (u32)rand() % 4000); road_text(t, 64, i & 1); if (strlen(t) > 40) car_e++; trip_text(t, 64, car_t, i & 1); if (strlen(t) > 44) car_e++; force_text(t, 64); if (strlen(t) > 40) car_e++; } check("whatever the receiver says: short words, and nothing breaks", !car_e);
  u8 tires[4] = { 100, 100, 98, 99 }; tires_text(t, 64, tires, 1); check("tires: in psi", is_text(t, "FL 36   FR 36   RL 36   RR 36 psi")); check("tires: in bar", tires_text(t, 64, tires, 0) && is_text(t, "FL 2.5  FR 2.5  RL 2.5  RR 2.5")); check("tires: all well", tire_low(tires) == -1); tires[2] = 78; check("tires: one has a quarter less", tire_low(tires) == 2); tires[2] = 85; check("tires: rear ones may have a little less", tire_low(tires) == -1); tires[1] = 70; check("tires: too low by itself", tire_low(tires) == 1); tires[0] = 0; check("tires: no sensors, no words", tire_low(tires) == -1 && !tires_text(t, 64, tires, 1));
  { u8 d[5] = { 0 }; check("doors: nothing said yet", door_open(d) == -1); memset(d, 1, 5); check("doors: all closed", door_open(d) == -1); d[4] = 2; check("doors: the tailgate", door_open(d) == 4); d[4] = 1; d[0] = 2; check("doors: the driver's", door_open(d) == 0); memset(d, 15, 5); check("doors: a message that says nothing", door_open(d) == -1); }
  /* what stands out */
  { u8 good[4] = { 100, 100, 100, 100 }; memcpy(v.tire, good, 4); v.way_unit = 1; v.way = 300; extra[LOOK_WARN] = 1; extra[LOOK_FAST] = 3; moves.speaks = 1; moves.speed = 3000; u32 s = 5000; int n = 0; warn_text(t, 64, &v, -1, s, 1); check("limit: 67 mph of 75", !t[0]); moves.speed = 3500;
    for (int i = 0; i < 60; i++) { warn_text(t, 64, &v, -1, ++s, 1); if (t[0]) { n++; if (n == 1) check("limit: too fast", is_text(t, "!78 mph. Your limit is 75")); } } check("limit: said for ten seconds, and not again within a minute", n == 10); for (int i = 0; i < 10; i++) { warn_text(t, 64, &v, -1, ++s, 1); n += t[0] != 0; } check("limit: then again", n > 11); moves.speed = 2000; warn_text(t, 64, &v, -1, ++s, 1); check("limit: slower: gone at once", !t[0]);
    n = 0; for (int i = 0; i < 300; i++) { warn_text(t, 64, &v, 4, ++s, 1); if (t[0]) { if (!n++) check("doors: it is said, after five seconds", i >= 4 && is_text(t, "!Tailgate is open")); } } check("doors: once", n == 12); warn_text(t, 64, &v, -1, ++s, 1);
    v.tire[3] = 75; n = 0; for (int i = 0; i < 1700; i++) { warn_text(t, 64, &v, -1, ++s, 1); if (t[0]) { if (!n++) check("tires: it is said, after a minute", i >= 59 && is_text(t, "!Tire low: rear right 27 psi")); } } check("tires: once in half an hour", n == 12); v.tire[3] = 100; warn_text(t, 64, &v, -1, ++s, 1);
    n = 0; for (int w = 60; w > 0; w--) for (int i = 0; i < 60; i++) { v.way = w + (i % 7 == 0); warn_text(t, 64, &v, -1, ++s, 1); if (t[0]) { if (!n) check("fuel: 50 miles", is_text(t, "!Low fuel: 50 mi left")); n++; } } check("fuel: at 50 and at 25 miles, and no more", n == 24); extra[LOOK_WARN] = extra[LOOK_FAST] = 0; }
  gps.on = 0;
  /* on the line */
  { extra[LOOK_TRIP] = extra[LOOK_ROAD] = extra[LOOK_TIRES] = 1; player_on = 0; strcpy((char *)car_lines[SAY_RANGE], "Range 312 mi    24.5 mpg"); strcpy((char *)car_lines[SAY_ROAD], "NW    820 ft    Uphill 4%"); strcpy((char *)car_lines[SAY_TIRES], "FL 36   FR 36   RL 36   RR 36 psi"); strcpy((char *)car_lines[SAY_FORCE], "not wanted");
    int seen[3] = { 0 }, other = 0; for (int i = 0; i < 4 * 72; i++) { song_look(drive_t += 250, 1); seen[0] += !memcmp(wants.info, "Range", 5); seen[1] += !memcmp(wants.info, "NW", 2); seen[2] += !memcmp(wants.info, "FL", 2); other += wants.info[0] == 'n' || !player_strip(); if (i % 32 == 16) keep(); } printf("      in turns: %d %d %d looks\n", seen[0], seen[1], seen[2]); check("lines: in turns, each as long as the others, and only what is wanted", !other && seen[0] > 80 && seen[1] > 80 && seen[2] > 80);
    player_on = 1; plays("Mixed Song", "A", 5); extra[LOOK_MIX] = 0; int over = 0; for (int i = 0; i < 4 * 200; i++) { song_look(drive_t += 250, 1); over += wants.note != 0; } check("mix: off: the song alone", !over); extra[LOOK_MIX] = 1; for (int i = 0; i < 4 * 470; i++) { song_look(drive_t += 250, 1); over += wants.note != 0; } printf("      with music: %d of 1880 looks\n", over); check("mix: seven seconds of each 27", over > 440 && over < 540); extra[LOOK_MIX] = 0;
    extra[LOOK_WARN] = 1; strcpy((char *)car_lines[SAY_WARN], "!Tailgate is open"); for (int i = 0; i < 4; i++) song_look(drive_t += 250, 1); check("a warning takes the place of the song, and stands out", wants.note && (player_strip()[PLAYER_W * 20 + 4] & 0xFFFFFF) == 0xFFB02E); keep(); car_lines[SAY_WARN][0] = 0; for (int i = 0; i < 8; i++) song_look(drive_t += 250, 1); check("and the song is there again", !wants.note && now_on.any); extra[LOOK_WARN] = 0;
    extra[LOOK_HELLO] = 1; hour_is = 8; for (int i = 0; i < 200; i++) song_look(drive_t += 250, 0); int said = 0; for (int i = 0; i < 4 * 60; i++) { song_look(drive_t += 250, 1); if (wants.note) { if (!said++) { check("hello: with the range", is_text(wants.note, "Good morning    Range 312 mi")); keep(); } } } printf("      hello: %d looks\n", said); check("hello: for eight seconds", said >= 26 && said <= 34); for (int i = 0; i < 100; i++) song_look(drive_t += 250, 0); said = 0; for (int i = 0; i < 4 * 60; i++) { song_look(drive_t += 250, 1); said += wants.note != 0; } check("hello: not again when the cable was out for a moment", !said); extra[LOOK_HELLO] = 0;
    extra[LOOK_DIMS] = 1; hour_is = 22; for (int i = 0; i < 130; i++) song_look(drive_t += 250, 1); check("night: darker", calm_look.ground == 0xFF080B12); keep(); hour_is = 12; for (int i = 0; i < 130; i++) song_look(drive_t += 250, 1); check("day: as ever", calm_look.ground == GROUND); extra[LOOK_DIMS] = 0;
    extra[LOOK_SONGS] = 1; u32 c[6]; int differ = 0; for (int i = 0; i < 6; i++) { char n[20]; snprintf(n, sizeof n, "Colour %d", i); plays(n, "B", 3); c[i] = calm_look.edge; for (int k = 0; k < i; k++) differ += c[k] != c[i]; } plays("Colour 2", "B", 3); check("colours: by song, and a song has the same one each time", differ > 5 && calm_look.edge == c[2]); extra[LOOK_SONGS] = 0; song_look(drive_t += 250, 1);
    extra[LOOK_TRIP] = extra[LOOK_ROAD] = extra[LOOK_TIRES] = 0; memset((char *)car_lines, 0, sizeof car_lines); player_on = 1; }
}

static int slot;
static void plays(const char *title, const char *artist, int secs)      /* from its beginning, for so long */
{
  slot = (slot + 1) % 5; car_song(slot, 2, title, artist, 1);
  for (int i = 0; i < secs * 4; i++) song_look(drive_t += 250, 1);
}
static void line(void)
{
  extra[LOOK_BAR] = extra[LOOK_NEXT] = 1; memset(mem, 0, sizeof mem); way = NOT_YET; sure = 0; drive_t = 200000000; known_forget(); player_pops(0);
  plays("First", "A", 30); plays("Song One", "A", 100); check("bar: a song that is heard for the first time has none", bar_now() == PLAYER_W); plays("Song One", "A", 0); plays("Song Two", "A", 0);
  for (int i = 0; i < 80 * 4; i++) song_look(drive_t += 250, 1);
  plays("Song Three", "A", 90); plays("Song One", "A", 50); int half = bar_now(); check("bar: half of a song that is known", half > PLAYER_W / 2 - 4 && half < PLAYER_W / 2 + 20); keep();
  { int most = 0, last = bar_now(); u32 was = changes; for (int i = 0; i < 40; i++) { song_look(drive_t += 250, 1); int is = bar_now(); if (is - last > most) most = is - last; last = is; } check("bar: it moves by two dots at most, and each time that it is looked at", most <= 2 && changes - was >= 38); }
  for (int i = 0; i < 25 * 4; i++) song_look(drive_t += 250, 1); check("next: 12 seconds before the end nothing yet", !now_on.ends); for (int i = 0; i < 4 * 3; i++) song_look(drive_t += 250, 1); check("next: in the last 10 seconds it is said", now_on.ends); keep();
  for (int i = 0; i < 4 * 10; i++) song_look(drive_t += 250, 1); plays("Song Two", "A", 80); plays("Song Three", "A", 90); plays("Song One", "A", 97); { u16 w[SONG_ROOM]; check("next: the same one twice: its name", now_on.ends && known_next(now_on.key) && same(known_next(now_on.key), wide(w, "Song Two"))); } keep();
  for (int i = 0; i < 4 * 3; i++) song_look(drive_t += 250, 1); plays("Song Nine", "A", 80); plays("Song One", "A", 95); check("next: another one came: no name", now_on.ends && !now_on.in_order);
  for (int i = 0; i < 4 * 30; i++) song_look(drive_t += 250, 1); check("bar: the song goes on for longer than it should: no bar that says it is over", now_on.lost && bar_now() == PLAYER_W && !now_on.ends);
  plays("Song Two", "A", 30); w32(MANAGER + PLAYS, 3); song_look(drive_t += 250, 1); w32(MANAGER + PLAYS, 1); song_look(drive_t += 250, 1); check("bar: it was wound: where it is, is not known any more", bar_now() == PLAYER_W);
  /* pictures a second */
  extra[LOOK_RATE] = 1; map_now = 58; song_look(drive_t += 250, 1); check("gauge: beside the song", player_strip() && wants.rate_drawn == 58); keep(); map_now = 30; song_look(drive_t += 250, 1); check("gauge: it follows", wants.rate_drawn == 30); player_on = 0; for (int r = 0; r <= 70; r += 7) { map_now = r; song_look(drive_t += 250, 1); } check("gauge: also without a song", player_strip() && wants.rate_drawn == 70); map_now = 60; song_look(drive_t += 250, 1); keep(); extra[LOOK_RATE] = 0; song_look(drive_t += 250, 1); check("gauge: off, and nothing is left", !player_strip()); player_on = 1;
  /* what the car says */
  { char t[64]; values v; memset(&v, 0, sizeof v); int nothing_ = !car_text(t, 64, &v); v.fuel_unit = MPG_US; v.way_unit = 1; v.fuel = 245; v.way = 312; car_text(t, 64, &v); int us = !strcmp(t, "Range 312 mi    24.5 mpg"); v.fuel_unit = 0; v.way_unit = 0; v.fuel = 9219; car_text(t, 64, &v); int odd = !strcmp(t, "Range 312 km"); v.way = 0xFFFF; int none = !car_text(t, 64, &v); check("car: range and fuel use, and nothing that cannot be right", nothing_ && us && odd && none);
    extra[LOOK_TRIP] = 1; player_on = 0; strcpy((char *)car_lines[SAY_RANGE], "Range 312 mi    24.5 mpg"); song_look(drive_t += 250, 1); check("car: it is there without a song", player_strip() != 0); keep(); player_on = 1; for (int i = 0; i < 4; i++) song_look(drive_t += 250, 1); check("car: a song comes first", now_on.any); extra[LOOK_TRIP] = 0; player_on = 0; song_look(drive_t += 250, 1); check("car: off", !player_strip()); player_on = 1; song_look(drive_t += 250, 1); }
  car_and_road();
  /* a word after two hours */
  extra[LOOK_BREAK] = 1; song_look(drive_t += 900000 + 250, 0); song_look(drive_t += 901000, 0); u32 from = drive_t; int said = 0, wrong_at = 0; for (int i = 0; i < 4 * 7230; i++) { song_look(drive_t += 250, 1); if (wants.note) { if (!said) keep(); said++; wrong_at += drive_t - from < 7199000 || drive_t - from > 7225000; } } printf("      the word after two hours: %d looks\n", said); check("break: once after two hours, for 20 seconds", said >= 76 && said <= 84 && !wrong_at); extra[LOOK_BREAK] = 0;
  /* only when something changes */
  extra[LOOK_BRIEF] = 1; plays("Song Three", "A", 5); check("brief: a new song is there", player_strip() != 0); for (int i = 0; i < 4 * 7; i++) song_look(drive_t += 250, 1); check("brief: and goes after ten seconds", !player_strip()); for (int i = 0; i < 4 * 70; i++) song_look(drive_t += 250, 1); check("brief: and is back for what comes next", player_strip() && now_on.ends); extra[LOOK_BRIEF] = 0;
  /* colours */
  { int differ = 0; u32 seen_c[24]; for (int c = 0; c < 8; c++) for (int st = 0; st < 3; st++) { extra[LOOK_ACCENT] = c; extra[LOOK_LINE] = st; song_look(drive_t += 250, 1); if (!c || c == 4) keep(); seen_c[c * 3 + st] = player_strip()[PLAYER_W * 20 + 4] ^ player_strip()[PLAYER_W * 17 + 16] * 7; for (int k = 0; k < c * 3 + st; k++) differ += seen_c[k] == seen_c[c * 3 + st]; } check("colours: eight themes in three styles, and each is another one", !differ); extra[LOOK_ACCENT] = extra[LOOK_LINE] = 0; song_look(drive_t += 250, 1); }
  /* fades: as in the car, with a tick each 4 ms */
  { u32 was, steps = 0, jumps = 0, still = 0; plays("Song Two", "A", 20); const u32 *p = player_strip(); static u32 last[PLAYER_W * PLAYER_H]; for (int i = 0; i < 100; i++) song_look(drive_t += 4, 1); memmove(last, player_strip(), sizeof last); slot = (slot + 1) % 5; car_song(slot, 2, "Another Name", "Somebody Else", 1); was = changes; (void)p;
    for (int i = 0; i < 400; i++) { song_look(drive_t += 4, 1); const u32 *q = player_strip(); if (changes != was) { was = changes; steps++; int many = 0; for (int k = PLAYER_W * 4; k < PLAYER_W * PLAYER_H; k++) for (int b = 0; b < 24; b += 8) { int d = (int)(q[k] >> b & 255) - (int)(last[k] >> b & 255); if (d < 0) d = -d; if (d > 90) many++; } jumps += many > 300 && fade.on; memmove(last, q, sizeof last); } }
    song *s = &now_on.is; (void)s; still = memcmp(last, sheet, sizeof last) != 0; printf("      a fade has %u pictures, %u of them with a jump\n", steps, jumps); check("fade: from one song to the next in some steps, none of them hard, and it ends right", steps >= 6 && steps <= 16 && !jumps && !still); }
  /* kept */
  { u32 n = known_table()->count; song_look(drive_t += 250, 0); song_look(drive_t += SAVE_MS, 0); static known_all was; memmove(&was, known_table(), sizeof was); check("kept: a file, once the iPhone is gone", saves > 0 && disk_there[0] && !disk_there[1] && n > 3); known_forget(); songs_load(); check("kept: and it is read again", !memcmp(&was, known_table(), sizeof was));
    disk[0][12] ^= 1; disk_n[0] -= 5; known_forget(); songs_load(); check("kept: a file that is cut off counts for nothing", !known_table()->count); disk_bad = 1; int before_n = saves; known_take(&was, 12 + was.count * sizeof(known_song)); changes++; songs_save(); check("kept: the disk is full: no harm", saves == before_n && known_table()->count); disk_bad = 0;
    songs_forget(); song_look(drive_t += 250, 1); check("kept: all is forgotten after a tap, also the file", !known_table()->count && disk_there[0] && disk_n[0] == 12); }
  /* a month: lists in order, in any order, skips, pauses, winding, calls, the app closed and opened */
  { srand(5); int shown_wrong = 0, named_wrong = 0, named_n = 0, bars = 0, ended = 0; char name[40]; int lens[60]; for (int i = 0; i < 60; i++) lens[i] = 90 + rand() % 200; int at = 0, mixed = 0; known_forget();
    for (int n = 0; n < 2500; n++) {
      if (n % 60 == 0) mixed = rand() % 2; at = mixed ? rand() % 60 : (at + 1) % 60; int after = -1, skip = rand() % 5 == 0; if (!mixed) after = (at + 1) % 60;
      snprintf(name, sizeof name, "Track %d", at); int secs = skip ? 5 + rand() % (lens[at] - 5) : lens[at]; slot = (slot + 1) % 5; car_song(slot, 2, name, "Band", 1);
      for (int i = 0; i < secs; i++) { song_look(drive_t += 1000, 1);
        if (i > 1 && now_on.length && !now_on.lost) { bars++; int d = (int)now_on.length / 1000 - lens[at]; if (d > 4 || d < -4) shown_wrong++; }
        if (i > 1 && now_on.ends && i == secs - 1 && !skip) { ended++; const u16 *x = now_on.in_order >= known_least(now_on.key) ? known_next(now_on.key) : 0; if (x) { named_n++; u16 w[SONG_ROOM]; snprintf(name, sizeof name, "Track %d", after); if (after < 0 || !same(x, wide(w, name))) named_wrong++; snprintf(name, sizeof name, "Track %d", at); } }
        if (rand() % 900 == 0) { w32(MANAGER + PLAYS, 2); song_look(drive_t += 250, 1); drive_t += 7000; song_look(drive_t, 1); w32(MANAGER + PLAYS, 1); song_look(drive_t += 250, 1); } }
    }
    printf("      2500 songs: %d of %d seconds with a wrong length; %d ends, %d with a name, %d of those another one came\n", shown_wrong, bars, ended, named_n, named_wrong); check("a month of songs: the length is right in 95 of 100 seconds, and a name in 95 of 100", shown_wrong * 20 < bars && named_wrong * 20 < named_n && named_n > 100 && ended > 500); }
  extra[LOOK_BAR] = extra[LOOK_NEXT] = 0; check("nothing of songs is in the log", !told_name);
}

/* the other two designs. What is not inside the shape is the map's; what is, is never seen through, and nothing is written beside the strip */
static void designs(u8 *big)
{
  static u8 more[2][262144]; static const char *const NAME[] = { "view/letters1.bin", "view/letters2.bin" };
  (void)big;
  for (int i = 0; i < 2; i++) { FILE *f = fopen(NAME[i], "rb"); u32 n = f ? fread(more[i], 1, sizeof more[i], f) : 0; check("the smaller letters are there", player_letters_of(1 + i, more[i], n)); if (f) fclose(f); }
  u32 t = 9000000; int bad = 0, whole = 1, sides = 1;
  player_shows(1, 1, 31); player_pops(1);
  for (int d = 0; d < DESIGNS; d++) {
    player_design = d; player_song(0, t += 500);
    for (int y = 0; y < player_high(); y++) for (int x = 0; x < PLAYER_W; x++) { int p = player_part(x, y); sides &= p == player_part(PLAYER_W - 1 - x, y) && p == player_part(x, player_high() - 1 - y) && p >= 0 && p <= EDGE_PARTS; whole &= x < player_in() + ROUND_MOST || x >= PLAYER_W - player_in() - ROUND_MOST || p == EDGE_PARTS; }
    song s = one("Hey Jude", "The Beatles", 1); player_song(&s, t += 500); s = one("Yesterday", "The Beatles", 1); player_song(&s, t += 500); keep();
    check("design: a song", player_strip() && lit(player_strip(), 80, 300) > 200);
    s.plays = 0; player_song(&s, t += 500); keep(); s.plays = 1; player_song(&s, t += 500);
    for (int st = 0; st < 4; st++) { player_looks(st * 2, st); player_song(&s, t += 500); } player_looks(0, 0);
    call_is c; memset(&c, 0, sizeof c); wide(c.name, "Anna Berg"); c.state = CALL_COMES; player_call(&c, t += 100); u32 mid = player_strip()[PLAYER_W * 8 + 300]; check("design: a call stands out", mid == CALLS); player_call(0, t += 100);
    player_note("!Tailgate is open"); player_song(&s, t += 500); check("design: a warning, too", player_strip()[PLAYER_W * 8 + 400] == 0xFFFFB02E || player_strip()[PLAYER_W * 8 + 380] == 0xFFFFB02E); player_note(0); player_song(&s, t += 500);
    player_info("FL 36  FR 36  RL 35  RR 34 psi"); player_song(0, t += 500); check("design: no song, what the car says", player_strip() != 0); player_info(0);
    srand(5 + d); for (int i = 0; i < 20000; i++) {
      for (int k = 0; k < SONG_ROOM - 1; k++) s.title[k] = rand() % 9 ? 32 + rand() % 400 : 0, s.artist[k] = 32 + rand() % 300;
      s.title[SONG_ROOM - 1] = s.artist[SONG_ROOM - 1] = 0; s.plays = rand() & 1; player_song(&s, t += rand() % 9000); player_tick(t += 20);
      const u32 *q = player_strip(); if (q) for (int y = 0; y < player_high(); y++) for (int x = 0; x < PLAYER_W; x += 13) bad += player_part(x, y) && q[y * PLAYER_W + x] >> 24 != 255; }
  }
  check("design: both sides are alike, and only the ends are round", sides && whole); check("design: any text, and nothing can be seen through", !bad);
  player_design = DESIGN_PILL; look = calm_look; ground(sheet, look.ground, look.edge, look.track); { int seen = 0; u32 was = 0; for (u32 at = 1; at <= RING_STEPS + 1; at++) { draw_ring(sheet, at); u32 n = 0; for (int y = 4; y < 30; y++) for (int x = PILL_IN + 4; x < PILL_IN + 30; x++) n += sheet[y * PLAYER_W + x] == look.edge; seen += n + 2 < was; was = n; } check("design: the ring only grows, and is full at the end", !seen && was > 120); draw_ring(sheet, 0); int lit_now = 0; for (int y = 4; y < 30; y++) for (int x = PILL_IN + 4; x < PILL_IN + 30; x++) lit_now += sheet[y * PLAYER_W + x] == look.edge; check("design: and empty without a length", !lit_now); }
  player_design = DESIGN_LINE; player_pops(0); player_shows(0, 0, -1); player_song(0, t += 500);
}

int main(int argc, char **argv)
{
  static u8 file[262144]; u16 gap[SONG_ROOM]; FILE *f = fopen("view/letters.bin", "rb"); u32 n = f ? fread(file, 1, sizeof file, f) : 0;
  if (argc > 1) { out = fopen(argv[1], "wb"); fprintf(out, "P6\n%d %d\n255\n", PLAYER_W, PLAYER_H * 40); }
  song s = one("Bohemian Rhapsody", "Queen", 1);
  player_song(&s, 0); check("without letters there is nothing", !player_strip());
  check("a file that is cut off is not taken", !player_letters(file, n / 2) && !player_letters(file, 5) && !player_letters("NL01", 4)); check("the letters are there", player_letters(file, n));
  u32 t = 1000, c = player_changes(); player_song(&s, t); const u32 *p = player_strip(); check("a song that was there already: its line", p && player_changes() == c + 1 && lit(p, 40, 300) > 500); check("and no time, as nobody knows it", !lit(p, PLAYER_W - 60, PLAYER_W)); keep();
  c = player_changes(); player_song(&s, t += 500); player_song(&s, t += 500); check("nothing is drawn while nothing changes", player_changes() == c);
  s = one("Hey Jude", "The Beatles", 1); player_song(&s, t += 500); p = player_strip(); check("the next one has its time", lit(p, PLAYER_W - 60, PLAYER_W) > 60 && now_on.begun && played(t) == SONG_LATE_MS);
  c = player_changes(); for (int i = 0; i < 120; i++) player_song(&s, t += 500); check("a minute later, and a new line each second", played(t) == 60000 + SONG_LATE_MS && player_changes() - c >= 60 && player_changes() - c <= 75); keep();
  s.plays = 0; player_song(&s, t += 500); u32 at = played(t); for (int i = 0; i < 40; i++) player_song(&s, t += 500); check("paused: the time stands still", played(t) == at && !now_on.is.plays); keep();
  s.plays = 1; player_song(&s, t += 500); for (int i = 0; i < 20; i++) player_song(&s, t += 500); check("and goes on from there", played(t) == at + 10000);
  song later = one("Dreams", "", 1); player_song(&later, t += 500); later = one("Dreams", "Fleetwood Mac", 1); player_song(&later, t += 1000); check("who it is by comes later: the same song still", played(t) == 1000 + SONG_LATE_MS && now_on.begun);
  s = one("Supercalifragilisticexpialidocious (From \"Mary Poppins\") - Soundtrack Version", "Julie Andrews, Dick Van Dyke & The Pearlies", 1); player_song(&s, t += 500); keep(); u32 a = 0; for (int i = 0; i < PLAYER_W * PLAYER_H; i++) a = a * 31 + player_strip()[i];
  for (int i = 0; i < 11; i++) player_song(&s, t += 500); u32 b = 0; for (int i = 0; i < PLAYER_W * PLAYER_H; i++) b = b * 31 + player_strip()[i]; check("two long names take turns", a != b && now_on.side); keep();
  int tw = width(wide(gap, "0:08")); check("nothing runs into the time", !lit(player_strip(), PLAYER_W - 12 - tw - 13, PLAYER_W - 12 - tw - 1));
  s = one("Dákiti – Señorita Ærø", "Bad Bunny & Jhay Cortez", 1); player_song(&s, t += 500); keep(); check("letters with signs", player_readable(s.title));
  s = one("夜に駆ける", "YOASOBI", 1); player_song(&s, t += 500); keep(); check("a script that is not there: who it is by", !player_readable(s.title) && lit(player_strip(), 40, 200) > 200); s = one("夜に駆ける", "米津玄師", 1); player_song(&s, t += 500); check("neither: Music", lit(player_strip(), 40, 200) > 100);
  int bad = 0; srand(3); for (int i = 0; i < 20000; i++) { for (int k = 0; k < SONG_ROOM - 1; k++) s.title[k] = rand() % 9 ? 32 + rand() % 400 : 0, s.artist[k] = 32 + rand() % 300; s.title[SONG_ROOM - 1] = s.artist[SONG_ROOM - 1] = 0; s.plays = rand() & 1; player_song(&s, t += rand() % 9000); const u32 *q = player_strip(); if (q) for (int k = 0; k < PLAYER_W * PLAYER_H; k += 97) bad += q[k] >> 24 != 255; } check("any text: it stays inside, and nothing can be seen through", !bad);
  c = player_changes(); player_song(0, t); check("no song: the line goes", !player_strip() && player_changes() == c + 1); player_song(0, t += 500); check("once", player_changes() == c + 1);
  in_the_car();
  designs(file);
  calls(); line();
  if (out) { while (drawn_n < 40) { static u8 black[PLAYER_W * PLAYER_H * 3]; fwrite(black, 1, sizeof black, out); drawn_n++; } fclose(out); }
  printf("%d checks, %d failed\n", checks, fails);
  return fails != 0;
}
