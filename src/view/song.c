/* song.c - which song CarPlay plays, for player.c. The car's own CarPlay program, DiPO.exe, gets the title and who it is by from the iPhone, for the car's own media page, and keeps the last five. They are only read there; nothing is
 * asked of the iPhone or written.
 *
 * READ in the DiPO.exe of an IHU 3.0 (the one that carplay.c knows by its checksum; notifyTrackInfo at 2B240, setMediaTitle at 26850, setMediaArtistName at 26B78, notifyPlayStateChange at 2AF10): the number at INFO leads to
 * a manager. In that are, first, what leads to the store, which of the five counts, and whether something plays. In the store five entries begin at ENTRIES, with a kind, and texts of eight bytes each: a table of functions, and
 * where the text is. How a text begins there is in another library, which is not at hand. So that is found out in the car: it is one of a few ways, and only a title that reads like one settles it. */
#include "unit.h"
#include "player.h"
#include "known.h"
#include "second.h"

enum { STORE = 0, WHICH = 0xC, PLAYS = 0x20, FROM_PHONE = 0x2F, ENTRIES = 44, EACH = 48, ENTRIES_MOST = 5 };      /* FROM_PHONE: a byte, the car's sound is CarPlay's */
enum { KIND = 4, TITLE = 8, ARTIST = 16, TEXT_AT = 4, IS_MUSIC = 1 };
enum { LOOK_MS = 250, SURE = 2, NOT_YET = -1, LEAST = 2 };
enum { FAR = 5, AFTER_POINTER = 3, WAYS_ALL = FAR + AFTER_POINTER };      /* the text begins 0, 4, ... 16 bytes behind that place, or where one of the first three numbers there leads to */

static int way = NOT_YET, sure, tried;
static int text_by(int how, u32 at, u16 *to)           /* gives how long it is; -1: that is none */
{
  u16 t[SONG_ROOM];
  int n = 0;
  if (!at) return -1;
  if (how < FAR) at += 4u * (u32)how; else if (!carplay_read(at + 4u * (u32)(how - FAR), &at, 4) || at < 0x10000) return -1;
  /* it may end near the end of what can be read, so in pieces */
  for (int done = 0; done < SONG_ROOM; done += 16) {
    if (!carplay_read(at + 2u * (u32)done, t + done, 32)) { if (!done) return -1; t[done] = 0; break; }
    int k = done;
    while (k < done + 16 && t[k]) k++;
    if (k < done + 16) break;
  }
  t[SONG_ROOM - 1] = 0;
  for (; t[n]; n++) if (t[n] < 32 || (t[n] >= 0x7F && t[n] < 0xA0) || (t[n] >= 0xE000 && t[n] < 0xF900) || t[n] >= 0xFFF0) return -1;
  memcpy(to, t, 2u * (u32)(n + 1));
  return n;
}
static void learn(u32 title, u32 artist)               /* the way by which both read best. Twice the same, with other texts or the same ones, and it is that one */
{
  int best = NOT_YET, longest = 0;
  u16 t[SONG_ROOM];
  for (int i = 0; i < WAYS_ALL; i++) {
    int a = text_by(i, title, t), b = text_by(i, artist, t);
    if (a >= LEAST && b >= 0 && a + b > longest) { longest = a + b; best = i; }
  }
  if (best == NOT_YET) { if (!(tried++ % 60)) LOG("[song] there is a song, and its name cannot be read yet"); return; }
  if (best == way) sure++; else { way = best; sure = 1; }
  if (sure == SURE) LOG("[song] names begin in way %d of %d", way, WAYS_ALL);      /* and not what it says: that is nobody's business */
}
/* A name by the known way; if that gives none, by another one. The car uses each of its five places again after five songs, some 20 minutes, and nobody has looked at how its texts lie when they are written over */
static int name_at(u32 at, u16 *to)
{
  int n = text_by(way, at, to);
  if (n > 0) return n;
  for (int i = 0; i < WAYS_ALL; i++) { int k; if (i != way && (k = text_by(i, at, to)) >= LEAST && player_readable(to)) return k; }
  to[0] = 0;
  return n;
}
/* What the iPhone does: 0 stopped, 1 plays, 2 paused, 3 and 4 it is wound. READ at 2E094 (requestStartAudioSource), where 1, 3 and 4 are one case */
static int goes_on(u32 state) { return state == 1 || state == 3 || state == 4; }
static int read_song(song *s, int *plays)              /* 0: there is none now, or it cannot be read; plays: the iPhone plays something, whatever is known of it */
{
  u32 manager = 0, m[12], entry[6];
  u32 at = carplay_manager();
  *plays = 0;
  if (!at || !carplay_read(at, &manager, 4) || !manager || !carplay_read(manager, m, sizeof m)) return 0;
  u32 store = m[STORE], which = m[WHICH / 4];
  *plays = goes_on(m[PLAYS / 4]);
  if (!store || which >= ENTRIES_MOST || (!((const u8 *)m)[FROM_PHONE] && !*plays)) return 0;
  if (!carplay_read(store + ENTRIES + EACH * which, entry, sizeof entry) || entry[KIND / 4] != IS_MUSIC) return 0;
  u32 title = entry[(TITLE + TEXT_AT) / 4], artist = entry[(ARTIST + TEXT_AT) / 4];
  if (sure < SURE) { learn(title, artist); if (sure < SURE) return 0; }
  memset(s, 0, sizeof *s);
  name_at(title, s->title); name_at(artist, s->artist);
  s->plays = *plays; s->wound = m[PLAYS / 4] == 3 || m[PLAYS / 4] == 4;
  return s->title[0] || s->artist[0];
}
static void read_letters(int which, const wchar_t *name)
{
  enum { MOST = 262144 };
  wchar_t path[300];
  DWORD got = 0;
  wsprintfW(path, L"%sapp\\%s", g_base, name);
  HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
  u8 *room = h != INVALID_HANDLE_VALUE ? ihu_alloc(MOST) : 0;
  int ok = room && ReadFile(h, room, MOST, &got, 0) && player_letters_of(which, room, got);
  if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
  if (!ok) LOGE("[song] the letters cannot be read, %d: %u bytes", which, got);
}
static int letters_read;
static void letters_there(void) { if (!letters_read) { letters_read = 1; read_letters(0, L"letters.bin"); read_letters(1, L"letters1.bin"); read_letters(2, L"letters2.bin"); } }
/* A call, READ in the same DiPO.exe: records of 28 bytes one after the other, with its state, a number of its own, then two texts of the same kind as a song's: the telephone number, and the name from the iPhone's contacts. A telephone
 * number has digits only and little else, so it tells by which way texts are read, also if there was no song yet. Neither is ever written into the log */
enum { CALL_EACH = 28, CALL_NUMBER = 12, CALL_NAME = 20, CALLS_MOST = 8, CALL_LOOK_MS = 250 };
static int is_number(const u16 *t, int n)              /* "+1 (555) 010-0000" */
{
  int digits = 0;
  for (int i = 0; i < n; i++) { if (t[i] >= '0' && t[i] <= '9') digits++; else if (t[i] != '+' && t[i] != ' ' && t[i] != '-' && t[i] != '(' && t[i] != ')' && t[i] != '.' && t[i] != '*' && t[i] != '#' && t[i] != 0xA0) return 0; }
  return digits >= 3;
}
static void who_calls(const u32 *r, u16 *to)
{
  static int by = NOT_YET;
  u32 number = r[(CALL_NUMBER + TEXT_AT) / 4], name = r[(CALL_NAME + TEXT_AT) / 4];
  u16 t[SONG_ROOM];
  int how = NOT_YET;
  for (int k = -2; k < WAYS_ALL && how == NOT_YET; k++) {      /* first those that have gone well */
    int i = k == -2 ? by : k == -1 ? (sure >= SURE ? way : NOT_YET) : k;
    int n = i == NOT_YET ? -1 : text_by(i, number, t);
    if (n > 0 && is_number(t, n)) how = i;
  }
  if (how != NOT_YET) by = how; else how = by != NOT_YET ? by : sure >= SURE ? way : NOT_YET;      /* it is withheld */
  to[0] = 0;
  if (how == NOT_YET) return;
  if (text_by(how, name, to) > 0 && player_readable(to)) return;
  int n = text_by(how, number, to);
  if (n <= 0 || !is_number(to, n)) to[0] = 0;
}
static int call_state(u32 s) { return s == 3 ? CALL_COMES : s == 4 ? CALL_GOES_OUT : s == 1 ? CALL_ON : s == 2 ? CALL_WAITS : CALL_NONE; }
void call_look(u32 now, u32 from, u32 to)              /* the records; from 0: there is no list. On the thread of carplay.c, like song_look() */
{
  static const u8 FIRST[] = { [CALL_NONE] = 0, [CALL_WAITS] = 1, [CALL_ON] = 2, [CALL_GOES_OUT] = 3, [CALL_COMES] = 4 };      /* of several, the one that wants something */
  static call_is seen, last;
  call_is is;
  memset(&is, 0, sizeof is);
  if (look_is(LOOK_CALLS) && from && to > from && !((to - from) % CALL_EACH) && (to - from) / CALL_EACH <= CALLS_MOST) {
    u32 r[CALL_EACH / 4], best[CALL_EACH / 4];
    for (u32 at = from; at < to; at += CALL_EACH) {
      if (!carplay_read(at, r, sizeof r)) { is.state = CALL_NONE; break; }
      int s = call_state(r[0]);
      if (FIRST[s] > FIRST[is.state]) { is.state = s; memcpy(best, r, sizeof best); }
    }
    if (is.state && !look_is(LOOK_PLAYER) && is.state != CALL_COMES) is.state = CALL_NONE;      /* the place is only the app's while the song's line is on: else it is taken for the ringing alone */
    if (is.state) { letters_there(); who_calls(best, is.name); }
  }
  /* it may be written just then: twice the same, as with songs. An end counts at once */
  int twice = !memcmp(&is, &seen, sizeof is);
  seen = is;
  if (!is.state) memset(&last, 0, sizeof last); else if (twice) last = is;
  player_call(last.state ? &last : 0, now);
}
/* The place is read while DiPO.exe may be writing it: half of a name, the one before with the next one's artist. So another song counts once it is read twice the same, and one that has lost its title only after a while */
enum { NO_TITLE_MS = 3000 };
static int same_names(const song *a, const song *b) { return !memcmp(a->title, b->title, sizeof a->title) && !memcmp(a->artist, b->artist, sizeof a->artist); }
static int settled(const song *s, const song *shown, u32 now)
{
  static song seen; static u32 since;
  if (shown && same_names(s, shown)) { seen = *s; since = now; return 1; }
  if (!same_names(s, &seen)) { seen = *s; since = now; return 0; }
  return s->title[0] || now - since >= NO_TITLE_MS;
}
/* DiPO.exe empties a song's place in the middle of it: when its picture does not come over whole (NotifyFileTransferGetSize, 2C074, and GetData, 2C450), or a state cannot be read (2AFF0). And its note that the sound is CarPlay's goes
 * with each change of the source (2DF58). In a car the line was gone after some minutes, 29 December 2026. So the last song stays while the iPhone plays, until another one is there, and a little longer if it does not */
enum { KEPT_MS = 8000 };
/* After each new connection DiPO.exe passes over the first song that it is told ("notifyTrackInfo skip", 2B2A8: a byte at 28 that initialize() sets, 29C7C), and when the last iPhone went it emptied the place (29DF4). An iPhone that is connected in the
 * middle of a song may tell it once only, and then nothing was there until the next one: the line was gone, now and then. That the iPhone plays is told in any case. So then the song from before stays, if it is not long ago, without a time, as nobody
 * knows where it is; or only the word that there is music */
enum { COMES_MS = 2000, BACK_MS = 600000, LATE_MS = 10000 };      /* so long the car may take to have it; so long the iPhone may have been away; a name that comes later than this is that of the next song */
/* What was learned about songs is kept in the car, in a file of this app, and nowhere else: names of songs do not go into the logs. Written on a thread of its own, seldom, and whole: a new file, which then takes the place of the old one */
#define SONGS L"songs"
enum { SAVE_MS = 300000 };
static known_all kept_all; static volatile int saving; static volatile u32 forget_asked; static u32 saved_at, saved_change;
static wchar_t *songs_path(wchar_t *to, const wchar_t *more) { wsprintfW(to, L"%s%s%s", g_data, SONGS, more); return to; }
static DWORD save_thread(void *unused)
{
  wchar_t path[300], fresh[300];
  DWORD put = 0, n = 12 + kept_all.count * sizeof(known_song);
  (void)unused;
  HANDLE h = CreateFileW(songs_path(fresh, L".new"), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
  int ok = h != INVALID_HANDLE_VALUE && WriteFile(h, &kept_all, n, &put, 0) && put == n && FlushFileBuffers(h);
  if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
  if (ok) { DeleteFileW(songs_path(path, L"")); ok = MoveFileW(fresh, path); }
  if (ok) LOG("[song] %u songs are known, %u bytes", kept_all.count, n); else LOGE("[song] what is known of songs cannot be kept, error %u", GetLastError());
  __sync_synchronize();
  saving = 0;
  return 0;
}
static void songs_save(void)
{
  if (saving) return;
  saving = 1; saved_change = known_changes();
  memcpy(&kept_all, known_table(), sizeof kept_all);
  HANDLE th = thread_start("songs", save_thread, 0, 0, 252);
  if (th) CloseHandle(th); else saving = 0;
}
static void songs_load(void)
{
  wchar_t path[300];
  DWORD got = 0;
  HANDLE h = CreateFileW(songs_path(path, L""), GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
  if (h == INVALID_HANDLE_VALUE && (h = CreateFileW(songs_path(path, L".new"), GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0)) == INVALID_HANDLE_VALUE) return;
  int ok = ReadFile(h, &kept_all, sizeof kept_all, &got, 0) && known_take(&kept_all, got);
  CloseHandle(h);
  if (!ok) LOGE("[song] what was known of songs cannot be read, %u bytes: it begins anew", got);
}
void songs_forget(void) { forget_asked = 1; }          /* from the page; done where the table is used */
static void songs_look(u32 now, int phone)
{
  static int read;
  if (!read) { read = 1; saved_at = now; songs_load(); saved_change = known_changes(); }
  if (forget_asked && !saving) { forget_asked = 0; known_forget(); songs_save(); saved_at = now; return; }
  if (known_changes() != saved_change && (!phone || now - saved_at >= SAVE_MS)) { saved_at = now; songs_save(); }
}
/* So long on the way with the iPhone. A stop of a quarter of an hour is a break */
enum { WAY_MS = 7200000, NOTE_MS = 20000, BREAK_MS = 900000 };
static const char *way_note(u32 now, int phone)
{
  static u32 since, gone, said, until; static int on; static char text[64];
  if (!phone) { if (on == 1) { on = 2; gone = now; } if (on == 2 && now - gone >= BREAK_MS) on = 0; return 0; }
  if (!on) { since = now; said = 0; }
  if (on != 1) on = 1;
  u32 is = (now - since) / WAY_MS;
  if (is != said) { said = is; until = now + NOTE_MS; fmt(text, sizeof text, "%u h on the way. Time for a break?", is * 2); return look_is(LOOK_BREAK) ? text : 0; }
  return said && (int)(until - now) > 0 && look_is(LOOK_BREAK) ? text : 0;
}
/* What the car says, car.c: one line after the other, each for a while. While music plays only for a moment, now and then */
enum { EACH_LINE_MS = 8000, MIX_EACH_MS = 40000, MIX_MS = 7000, HELLO_AFTER_MS = 4000, HELLO_MS = 8000, HELLO_AGAIN_MS = 3600000, HOUR_LOOK_MS = 30000 };
static int hour_now(u32 now)
{
  static u32 at; static int is = -1;
  if (is >= 0 && now - at < HOUR_LOOK_MS) return is;
  WORD t[8] = { 0 };
  GetLocalTime(t);
  at = now; is = t[4] < 24 ? t[4] : 12;
  return is;
}
static int is_night(int hour) { return hour >= 19 || hour < 7; }
static int car_line(int which, char to[64]) { int k = 0; for (; k < 63 && car_lines[which][k]; k++) to[k] = car_lines[which][k]; to[k] = 0; return k; }
static const char *kept_text(const char *text)         /* player.c knows by the address whether it is another one */
{
  static char room[2][64]; static int which;
  if (!memcmp(room[which], text, sizeof room[0])) return room[which];
  which = !which;
  memcpy(room[which], text, sizeof room[0]);
  return room[which];
}
static int next_line(u32 now, char to[64])             /* 0: none that is wanted says anything */
{
  static const u8 WANTS[] = { [SAY_RANGE] = LOOK_TRIP, [SAY_TRIP] = LOOK_TRIPS, [SAY_ROAD] = LOOK_ROAD, [SAY_FORCE] = LOOK_FORCE, [SAY_TIRES] = LOOK_TIRES };
  static int is; static u32 since;
  int turn = now - since >= EACH_LINE_MS;
  for (int i = turn ? 1 : 0; i <= (int)sizeof WANTS; i++) {
    int k = (is + i) % (int)sizeof WANTS;
    memset(to, 0, 64);
    if (!look_is(WANTS[k]) || !car_line(k, to)) continue;
    if (i) { is = k; since = now; }
    return 1;
  }
  to[0] = 0;
  return 0;
}
static const char *car_note(u32 now, int phone, const char *line)      /* what takes the place of the song: a warning; a word at the beginning; and with MIX one of the lines, now and then */
{
  static u32 since, hello_at, mix_at; static int on, hello;
  char t[64] = { 0 };
  if (!phone) { on = 0; return 0; }
  if (!on) { on = 1; since = mix_at = now; hello = look_is(LOOK_HELLO) && (!hello_at || now - hello_at >= HELLO_AGAIN_MS); }
  if ((look_is(LOOK_WARN) || look_is(LOOK_FAST)) && car_line(SAY_WARN, t)) return kept_text(t);
  if (hello && now - since >= HELLO_AFTER_MS) {
    hello_at = now | 1;
    if (now - since < HELLO_AFTER_MS + HELLO_MS) {
      int h = hour_now(now), k = 0; char range[64];
      const char *s = h >= 5 && h < 12 ? "Good morning" : h >= 12 && h < 18 ? "Good afternoon" : "Good evening";
      if (car_line(SAY_RANGE, range)) { for (; range[k] && !(range[k] == ' ' && range[k + 1] == ' '); k++) ; range[k] = 0; }
      fmt(t, sizeof t, "%s%s%s", s, k && range[0] == 'R' ? "    " : "", k && range[0] == 'R' ? range : "");
      return kept_text(t);
    }
    hello = 0;
  }
  if (now - mix_at >= MIX_EACH_MS + MIX_MS) mix_at = now;
  if (look_is(LOOK_MIX) && line[0] && now - mix_at >= MIX_EACH_MS) return kept_text(line);
  return 0;
}
static volatile int has_phone, has_song, iphone_plays;
int song_report(char *to, int room)                    /* for the page's report: why there is a player on the display, or none. Not what is played */
{
  return fmt(to, room, "PLAYER: song line %s, design %d, in use %d, at row %d, only at a change %d, letters %d of 3 | iPhone %s, it %s, the car %s a song | %s\n", look_is(LOOK_PLAYER) ? "on" : "OFF", look_is(LOOK_DESIGN), player_design, player_y, look_is(LOOK_BRIEF),
    player_faces(), has_phone ? "here" : "not here", iphone_plays ? "plays" : "does not play", has_song ? "has" : "has not", player_strip() ? "DRAWN" : "not drawn");
}
void song_look(u32 now, int phone)                     /* on the thread of carplay.c, which alone reads in DiPO.exe's memory */
{
  static u32 looked;
  static int was, kept, held;
  static u32 lost_at;
  static song last;
  song s;
  int plays;
  player_tick(now);
  if (now - looked < LOOK_MS) return;
  looked = now;
  songs_look(now, phone);
  const char *note = way_note(now, phone), *of_test = phone ? second_test_note(now) : 0;
  static char line[64];
  if (!next_line(now, line)) memset(line, 0, sizeof line);
  const char *of_car = car_note(now, phone, line);
  if (of_test) note = of_test; else if (of_car) note = of_car;
  player_info(phone && line[0] ? line : 0);
  if (phone && (note || look_is(LOOK_PLAYER) || look_is(LOOK_RATE) || line[0])) letters_there();
  player_looks(look_is(LOOK_SONGS) && kept ? (int)(known_key(last.title, last.artist) % 8) : look_is(LOOK_ACCENT), look_is(LOOK_DIMS) && is_night(hour_now(now)) ? LINE_NIGHT : look_is(LOOK_LINE)); player_brief(look_is(LOOK_BRIEF));
  player_shows(look_is(LOOK_BAR), look_is(LOOK_NEXT), phone && look_is(LOOK_RATE) ? map_now : -1); player_note(note);
  static song before; static u32 gone_at, silent_since, stands_since; static int has_before, silent, stands;      /* stands: one stands in for the song that the car has not */
  if (!phone && kept) { before = last; gone_at = now; has_before = 1; }
  if (!phone && has_before && now - gone_at >= BACK_MS) has_before = 0;
  has_phone = phone != 0; if (!phone) has_song = iphone_plays = 0;
  if (!look_is(LOOK_PLAYER) || !phone) { player_song(0, now); was = kept = silent = stands = 0; return; }
  player_pops(look_is(LOOK_POPS));
  int is = read_song(&s, &plays);
  has_song = is; iphone_plays = plays;
  if (is && !settled(&s, kept ? &last : 0, now)) { if (!kept) return; s = last; s.plays = plays; held = 0; }      /* what was there stays until then */
  else if (is) { last = s; kept = 1; held = 0; }
  else if (kept) {
    if (!held || plays) lost_at = now;
    if (!held) { held = 1; LOG("[song] its place is empty, and the iPhone %s: the last one stays", plays ? "plays" : "does not play"); }
    if (now - lost_at < KEPT_MS) { s = last; s.plays = plays; is = 1; } else kept = 0;
  }
  if (is) {
    if (stands && now - stands_since < LATE_MS) player_song(0, now);      /* no new song, but the name of this one: so nobody knows when it began */
    stands = silent = has_before = 0;
  } else if (!plays) {
    if (stands && now - lost_at < KEPT_MS) return;
    silent = stands = 0;
  } else {
    static const u16 MUSIC[] = { 'M', 'u', 's', 'i', 'c', 0 };
    lost_at = now;
    if (!silent) { silent = 1; silent_since = now; }
    if (now - silent_since >= COMES_MS) {
      if (!stands) { stands = 1; stands_since = now; LOG("[song] the iPhone plays, and the car has no name for it: %s", has_before ? "the song from before stands in" : "it says Music"); }
      if (has_before) s = before; else { memset(&s, 0, sizeof s); memcpy(s.title, MUSIC, sizeof MUSIC); }
      s.plays = 1; s.wound = 0;
      player_song(&s, now);
      return;
    }
  }
  if (is != was) LOG("[song] %s", is ? "there is one" : "there is none now");
  was = is;
  player_song(is ? &s : 0, now);
}
