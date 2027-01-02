/* song_car.h - for player_test.c: DiPO.exe's memory as view/song.c expects it, with each of the ways in which a text may begin */
#include <ihu/ihu.h>
#ifndef GENERIC_READ
#define GENERIC_READ 0x80000000
#endif
#include "../view/unit.h"
static u8 mem[65536]; enum { BASE = 0x300000, GLOBAL = 0, MANAGER = 0x100, STORE_AT = 0x400, TEXTS = 0x1000 };
int carplay_read(u32 at, void *to, u32 n) { if (at < BASE || at + n > BASE + sizeof mem) return 0; memmove(to, mem + at - BASE, n); return 1; }
u32 carplay_manager(void) { return BASE + GLOBAL; }
volatile int carplay_sound = 2;
static int player_on = 1, extra[LOOK_CHOICES]; int look_is(int what) { return what >= LOOK_BAR || what == LOOK_ACCENT ? extra[what] : player_on; }
volatile int map_now; volatile char car_lines[SAYS_ALL][64]; static int hour_is = 12; void GetLocalTime(void *t) { ((WORD *)t)[4] = (WORD)hour_is; } volatile int log_private;
static u8 disk[2][40000]; static u32 disk_n[2]; static int disk_there[2], disk_bad, saves;      /* 0: the file, 1: the new one */
HANDLE thread_start(const char *name, DWORD (*f)(void *), void *arg, u32 stack, int prio) { f(arg); return (HANDLE)(intptr_t)9; }
const wchar_t *g_data = L""; wchar_t g_base[260];
#undef ReadFile
#undef CreateFileW
#undef CloseHandle
#undef wsprintfW
#undef WriteFile
#undef FlushFileBuffers
#undef DeleteFileW
#undef MoveFileW
#undef GetLastError
static int read_letters_file(void *to, unsigned n, DWORD *got) { FILE *f = fopen("view/letters.bin", "rb"); *got = fread(to, 1, n, f); fclose(f); return 1; }
static int path_new, path_songs;
static HANDLE open_it(u32 how) { if (!path_songs) return (HANDLE)(intptr_t)5; if (how & 0x40000000) { disk_n[path_new] = 0; disk_there[path_new] = 1; return (HANDLE)(intptr_t)(6 + path_new); } return disk_there[path_new] ? (HANDLE)(intptr_t)(6 + path_new) : INVALID_HANDLE_VALUE; }
static int read_it(HANDLE h, void *to, unsigned n, DWORD *got) { int k = (int)(intptr_t)h - 6; if (k < 0) return read_letters_file(to, n, got); *got = disk_n[k] < n ? disk_n[k] : n; memmove(to, disk[k], *got); return 1; }
static int write_it(HANDLE h, const void *p, u32 n, DWORD *put) { int k = (int)(intptr_t)h - 6; if (disk_bad) return 0; memmove(disk[k], p, n); disk_n[k] = n; *put = n; saves++; return 1; }
static int path_is(int more) { path_songs = 1; path_new = more; return 0; }
#define CreateFileW(p, how, ...) ((void)(p), open_it(how))
#define ReadFile(h, to, n, got, o) read_it(h, to, n, got)
#define WriteFile(h, p, n, put, o) write_it(h, p, n, put)
#define FlushFileBuffers(h) 1
#define DeleteFileW(p) ((void)(p), disk_there[path_new] = 0, 1)
#define MoveFileW(a, b) (memmove(disk[0], disk[1], sizeof disk[0]), disk_n[0] = disk_n[1], disk_there[0] = 1, disk_there[1] = 0, 1)
#define GetLastError() 0
#define CloseHandle(h) (path_songs = 0, 1)
#define wsprintfW(to, f, ...) path_of(f, #__VA_ARGS__)

#undef wsprintfW
#define wsprintfW(to, f, ...) path_of(sizeof #__VA_ARGS__ > 14, ##__VA_ARGS__, L"", L"")
static int path_of(int three, const wchar_t *a, const wchar_t *b, const wchar_t *c, ...) { return b && b[0] == 's' ? path_is(c && c[0] == '.') : 0; }
void *ihu_alloc(size_t n) { return calloc(1, n); }
#include <stdarg.h>
void log_line(int level, const char *f, ...) { char t[600]; va_list a; va_start(a, f); vsnprintf(t, sizeof t, f, a); va_end(a); told_name += strstr(t, "555") || strstr(t, "Anna") || strstr(t, "Weeknd"); (void)is_logged; }
const char *second_test_note(u32 now) { (void)now; return 0; }
#include "../view/song.c"
#include "cover_jpg.h"
static void w32(u32 at, u32 v) { memmove(mem + at, &v, 4); }
static void text_at(u32 field, u32 room, int how, const char *t)      /* a text of eight bytes at `field`, whose letters are at `room` */
{
  u16 w[SONG_ROOM]; wide(w, t); u32 n = 0; while (w[n]) n++;
  memset(mem + room, 0, 512); w32(field, BASE + 0xF000); w32(field + 4, BASE + room);
  u32 at = room;
  if (how < FAR) { for (int i = 0; i < how; i++) w32(room + 4 * i, i == 0 ? 1 : n); at = room + 4 * how; }      /* how often it is used, how long it is */
  else { for (int i = 0; i < 3; i++) w32(room + 4 * i, 3 + i); w32(room + 4 * (how - FAR), BASE + room + 0x40); at = room + 0x40; }
  memmove(mem + at, w, 2 * n + 2);
}
static void car_song(int which, int how, const char *title, const char *artist, int plays)
{
  u32 e = STORE_AT + ENTRIES + EACH * which;
  w32(GLOBAL, BASE + MANAGER); w32(MANAGER, BASE + STORE_AT); w32(MANAGER + WHICH, which); w32(MANAGER + PLAYS, plays); mem[MANAGER + FROM_PHONE] = 1;
  w32(e + KIND, 1); text_at(e + TITLE, TEXTS + 0x400 * which, how, title); text_at(e + ARTIST, TEXTS + 0x400 * which + 0x200, how, artist);
}
static int says(const char *title, const char *artist) { u16 a[SONG_ROOM], b[SONG_ROOM]; return player_strip() && same(now_on.is.title, wide(a, title)) && same(now_on.is.artist, wide(b, artist)); }
/* the cable is taken out and put in again: DiPO.exe has emptied the place, and passes over the first song that it is told */
static void in_again(u32 *t, u32 away) { w32(STORE_AT + ENTRIES + EACH * *(u32 *)(mem + MANAGER + WHICH) + KIND, 0); w32(MANAGER + PLAYS, 0); mem[MANAGER + FROM_PHONE] = 0; for (u32 k = 0; k < away; k += 500) song_look(*t += 500, 0); }
static void on(u32 *t, int n) { for (; n; n--) song_look(*t += 250, 1); }
static void connected_again(void)
{
  u32 t = 40000000; int always = 1, gone = 1;
  way = NOT_YET; sure = 0; memset(mem, 0, sizeof mem); car_song(1, 2, "Harbor", "The Pier", 1); on(&t, 200); check("again: a song", says("Harbor", "The Pier"));
  for (int k = 0; k < 50; k++) {
    in_again(&t, 1000 + 997 * k); gone &= !player_strip(); on(&t, 4); w32(MANAGER + PLAYS, 1); on(&t, 12); always &= says("Harbor", "The Pier") && !now_on.begun; on(&t, 400); always &= says("Harbor", "The Pier") && !now_on.begun;
    if (k % 3 == 0) { car_song(1, 2, "Harbor", "The Pier", 1); on(&t, 3); always &= says("Harbor", "The Pier"); }
  }
  check("again: fifty times out and in, and the car is told nothing: the line is there each time, without a time", always); check("again: and none without an iPhone", gone);
  car_song(2, 2, "Lanterns", "Kite", 1); on(&t, 3); check("again: the next song, with its time", says("Lanterns", "Kite") && now_on.begun);
  in_again(&t, 3000); w32(MANAGER + PLAYS, 1); on(&t, 14); car_song(3, 2, "Other One", "Kite", 1); on(&t, 3); check("again: another name soon after: that one, and no wrong time", says("Other One", "Kite") && !now_on.begun);
  in_again(&t, 700000); w32(MANAGER + PLAYS, 1); on(&t, 14); check("again: after a long time: only that there is music", says("Music", "")); on(&t, 80); car_song(4, 2, "Morning", "Kite", 1); on(&t, 3); check("again: and then the next song", says("Morning", "Kite") && now_on.begun);
  in_again(&t, 3000); on(&t, 40); check("again: the car has the sound: no line", !player_strip()); carplay_sound = 0; on(&t, 8); check("again: nobody knows who has it: the one from before, paused", says("Morning", "Kite") && !now_on.is.plays); carplay_sound = 1; on(&t, 14); check("again: the iPhone has it, and the car was told nothing: it plays", says("Morning", "Kite") && now_on.is.plays); carplay_sound = 2; on(&t, 160); check("again: then the radio", !player_strip()); w32(MANAGER + PLAYS, 1); on(&t, 12); check("again: it plays later", says("Morning", "Kite")); w32(MANAGER + PLAYS, 2); on(&t, 40); check("again: a pause: it stays for a while", player_strip() != 0); on(&t, 200); check("again: for long, and the sound is the car's: no line", !player_strip()); carplay_sound = 1; w32(MANAGER + PLAYS, 1); on(&t, 12); w32(MANAGER + PLAYS, 2); on(&t, 1200); check("again: a pause of five minutes, and the sound is the iPhone's: it is there", player_strip() != 0); on(&t, 1600); check("again: and after more than ten it is not", !player_strip()); carplay_sound = 2;
  in_again(&t, 3000);
}
/* Skipped, and DiPO.exe empties the place of the new song some ms later, as the old one's cover did not come over */
static void skipped(void)
{
  static const char *const T[] = { "Harbor", "Lanterns", "Morning", "Other One", "Halo", "One", "Stay" };
  u32 t = 70000000; int wrong = 0, late = 0, slow = 0, missed = 0, old = 0;
  for (int how = 0; how < WAYS_ALL; how++) {
    way = NOT_YET; sure = 0; memset(mem, 0, sizeof mem); manager_now = 0; car_song(0, how, T[6], "Kite", 1); for (int i = 0; i < 300; i++) { t += 5; song_glance(t); song_look(t, 1); } wrong += !says(T[6], "Kite");
    for (int n = 0; n < 70; n++) {
      int which = (n + 1) % 5, gone_after = n % 7 == 6 ? 0 : 20 + n % 60; u32 e = STORE_AT + ENTRIES + EACH * which, from = t, seen = 0;
      car_song(which, how, T[n % 7], "Kite", 1); if (!gone_after) { w32(e + KIND, 0); text_at(e + TITLE, TEXTS + 0x400 * which, how, ""); text_at(e + ARTIST, TEXTS + 0x400 * which + 0x200, how, ""); }
      for (; t - from < 9000;) {
        t += 4 + t % 3; if (gone_after && (int)(t - from) > gone_after) { w32(e + KIND, 0); text_at(e + TITLE, TEXTS + 0x400 * which, how, ""); text_at(e + ARTIST, TEXTS + 0x400 * which + 0x200, how, ""); }
        song_glance(t); song_look(t, 1); if (gone_after && says(T[n % 7], "Kite")) { if (!seen) seen = t; } else if (seen) late++;
      }
      if (gone_after) { missed += !seen; slow += seen && seen - from > 600; } else old += !says("Music", "");
    }
  }
  printf("      skipped %d times: %d missed, %d shown late, %d went back\n", 70 * WAYS_ALL, missed, slow, late);
  check("skipped: the new name is there within 0.6 s, also if the car empties its place 20 ms later", !missed && !slow && !late && !wrong); check("skipped: a name that nobody could read: it says Music, and not the song before", !old);
}
static int covered(void) { u32 c = cover.dots[16 * COVER + 16], k = cover.dots[0]; return cover.is && (c >> 16 & 255) > 180 && (c & 255) < 110 && (k >> 16 & 255) < 70; }      /* the red disc of cover_jpg.h */
static void covers(void)
{
  enum { JPG = 0x8000, HOLDER = 0x7000 };
  u32 t = 90000000; const u32 hold = STORE_AT + COVER_HOLDS, n = sizeof COVER_JPG;
  for (int k = 0; k < 4; k++) {                        /* its address is in the holder, or in what that leads to; and the JPEG may have something before it */
    u32 ahead = k & 1 ? 16 : 0;
    way = NOT_YET; sure = 0; memset(mem, 0, sizeof mem); manager_now = 0; extra[LOOK_COVER] = 1; song_look(t += 500, 0);
    memmove(mem + JPG + ahead, COVER_JPG, n); for (int i = 0; i < 20; i++) w32(hold + 4 * i, i * 77); if (k < 2) w32(hold + 20, BASE + JPG); else { w32(hold + 12, BASE + HOLDER); w32(HOLDER + 8, BASE + JPG); }
    car_song(0, 1, "Harbor", "The Pier", 1); w32(MANAGER + COVER_NUMBER, 1); w32(MANAGER + COVER_STATE, 1); on(&t, 30); check("cover: on its way: none yet", !cover.is && says("Harbor", "The Pier"));
    w32(MANAGER + COVER_STATE, 2); on(&t, 16); check("cover: it is there", covered());
    w32(MANAGER + COVER_NUMBER, 2); w32(MANAGER + COVER_STATE, 1); mem[JPG + ahead] = 0; car_song(1, 1, "Lanterns", "Kite", 1); on(&t, 8); check("cover: the next song begins without the one before", says("Lanterns", "Kite") && !cover.is);
    mem[JPG + ahead] = 0xFF; w32(MANAGER + COVER_STATE, 2); on(&t, 4); check("cover: and has its own", covered());
    car_song(2, 1, "Morning", "Kite", 1); on(&t, 6); check("cover: a song of the same album: not at once", says("Morning", "Kite") && !cover.is); on(&t, 14); check("cover: but then the same one", covered());
    w32(MANAGER + COVER_NUMBER, 3); w32(MANAGER + COVER_STATE, 3); car_song(3, 1, "Halo", "Kite", 1); on(&t, 40); check("cover: it did not come over: none", !cover.is && says("Halo", "Kite"));
    memset(mem + JPG, 0x55, n + 16); w32(MANAGER + COVER_NUMBER, 4); w32(MANAGER + COVER_STATE, 2); car_song(4, 1, "Stay", "Kite", 1); on(&t, 40); check("cover: what is there is no picture: none, and the song goes on", !cover.is && says("Stay", "Kite"));
    memmove(mem + JPG + ahead, COVER_JPG, n); memset(mem + JPG + ahead + 400, 0xFF, n - 400); w32(MANAGER + COVER_NUMBER, 0); car_song(0, 1, "One", "Kite", 1); on(&t, 40); check("cover: a broken one: none", !cover.is && says("One", "Kite"));
    memmove(mem + JPG + ahead, COVER_JPG, n); w32(MANAGER + COVER_NUMBER, 1); car_song(1, 1, "Hello", "Kite", 1); on(&t, 8); check("cover: and a good one again", covered()); extra[LOOK_COVER] = 0; on(&t, 2); check("cover: turned off: none", !cover.is); extra[LOOK_COVER] = 1; on(&t, 16); check("cover: and on again", covered());
    for (player_design = 0; player_design < DESIGNS; player_design++) { on(&t, 8); w32(MANAGER + PLAYS, 2); on(&t, 8); w32(MANAGER + PLAYS, 1); on(&t, 8); } player_design = 0; on(&t, 4);
  }
  extra[LOOK_COVER] = 0;
}
static void in_the_car(void)
{
  skipped(); covers();
  connected_again();
  u32 t = 50000000; int well = 0, goes = 0;
  for (int how = 0; how < WAYS_ALL; how++) {
    way = NOT_YET; sure = 0; memset(mem, 0, sizeof mem); song_look(t += 500, 1);
    car_song(0, how, "Blinding Lights", "The Weeknd", 1); for (int i = 0; i < 4; i++) song_look(t += 500, 1);
    well += says("Blinding Lights", "The Weeknd"); car_song(1, how, "As It Was", "Harry Styles", 1); song_look(t += 500, 1); song_look(t += 500, 1); goes += says("As It Was", "Harry Styles") && now_on.begun;
  }
  check("in the car: each way in which a name may begin is found out", well == WAYS_ALL); check("and the next song is read by it", goes == WAYS_ALL);
  w32(MANAGER + PLAYS, 2); song_look(t += 500, 1); check("paused", !now_on.is.plays && player_strip()); mem[MANAGER + FROM_PHONE] = 0; song_look(t += 500, 1); for (int i = 0; i < 80; i++) song_look(t += 500, 1); check("the radio plays: no line", !player_strip()); mem[MANAGER + FROM_PHONE] = 1; song_look(t += 500, 1); check("and back", player_strip() != 0);
  { u32 e = STORE_AT + ENTRIES + EACH * 1, ms; w32(MANAGER + PLAYS, 1); song_look(t += 500, 1); ms = played(t); w32(e + KIND, 0); mem[MANAGER + FROM_PHONE] = 0; memset(mem + TEXTS + 0x400, 0, 0x400);
    int there = 1; for (int i = 0; i < 400; i++) { song_look(t += 500, 1); there &= says("As It Was", "Harry Styles"); } check("the car empties the song's place while it plays: the line stays, and its time goes on", there && played(t) == ms + 200000);
    w32(MANAGER + PLAYS, 4); song_look(t += 500, 1); check("it is wound: still there, and no pause", player_strip() && now_on.is.plays);
    car_song(2, way, "Next One", "Somebody", 1); song_look(t += 500, 1); song_look(t += 500, 1); check("the next song takes its place", says("Next One", "Somebody") && now_on.begun);
    w32(STORE_AT + ENTRIES + EACH * 2 + KIND, 0); w32(MANAGER + PLAYS, 0); song_look(t += 500, 1); check("it is stopped: a little longer", player_strip() != 0); for (int i = 0; i < 80; i++) song_look(t += 500, 1); check("and then no line", !player_strip());
    car_song(3, way, "As It Was", "Harry Styles", 1); song_look(t += 500, 1); song_look(t += 500, 1); check("until there is one again", says("As It Was", "Harry Styles")); }
  { /* forty hours of songs: the five places again and again, names that are caught half written, places that are emptied, and texts that lie another way when they are written over */
    static const char *const T[] = { "Halo", "Blinding Lights", "As It Was", "One", "Hello", "Good 4 U", "Somebody That I Used To Know", "Levitating", "Stay", "Heat Waves", "Creepin'" }, *const A[] = { "Beyonce", "The Weeknd", "Harry Styles", "U2", "Adele", "Olivia Rodrigo", "Gotye", "Dua Lipa", "The Kid LAROI", "Glass Animals", "Metro Boomin" };
    int wrong = 0, late = 0, off = 0, which = 3, how = way; srand(21);
    for (int n = 0; n < 700; n++) {
      int k = n % 11, secs = 150 + rand() % 90, use = n > 5 && rand() % 3 == 0 ? rand() % FAR : how; which = (which + 1) % 5; const char *was = T[(n + 10) % 11], *was_by = A[(n + 10) % 11];
      car_song(which, use, was, A[k], 1); song_look(t += 250, 1); if (n) wrong += !says(was, was_by);      /* caught between the two */
      u32 e = STORE_AT + ENTRIES + EACH * which; w32(e + KIND, 0); song_look(t += 250, 1); if (n) wrong += !says(was, was_by); car_song(which, use, T[k], A[k], 1);
      u32 from = t; for (int i = 0; i < secs * 4; i++) { song_look(t += 250, 1); if (i > 1) late += !says(T[k], A[k]); if (i == secs * 2 && rand() % 4 == 0) { w32(e + KIND, 0); memset(mem + TEXTS + 0x400 * which, 0, 0x400); } }
      int d = (int)(played(t) - (t - from)) - SONG_LATE_MS; off += d < -1500 || d > 1500;
    }
    printf("      700 songs: %d times a wrong name, %d times not the right one, %d times a wrong time\n", wrong, late, off); check("700 songs one after the other: always the right name and time", !wrong && !late && !off); }
  song_look(t += 500, 0); check("the iPhone is gone: no line", !player_strip()); song_look(t += 500, 1); player_on = 0; song_look(t += 500, 1); check("turned off: no line", !player_strip()); player_on = 1;
  srand(9); int odd = 0; for (int i = 0; i < 3000; i++) { way = NOT_YET; sure = 0; for (u32 k = 0; k < sizeof mem; k++) mem[k] = rand(); if (i & 1) { w32(GLOBAL, BASE + MANAGER); w32(MANAGER, BASE + STORE_AT); w32(MANAGER + WHICH, rand() % 6); mem[MANAGER + FROM_PHONE] = 1; w32(STORE_AT + ENTRIES + KIND + EACH * (rand() % 5), 1); } for (int k = 0; k < 3; k++) song_look(t += 500, 1); odd += player_strip() != 0; }
  check("memory full of anything: it is read without harm, and nothing is shown of it", odd < 30); printf("      %d of 3000\n", odd);
}
