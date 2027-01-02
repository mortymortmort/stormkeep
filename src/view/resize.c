/* resize.c - the resize test: does the iPhone draw CarPlay in the upper part of the picture only, and in all of it again, while it stays connected?
 *
 * The iPhone has to be told of both areas when it connects, and later which of them counts now. The unit's DipoClient.dll knows neither. So resize/install30.c puts
 * a piece of our code (resize/inside30.c) into the memory of DiPO.exe, next to that library, and has two pointers of the library's server lead there. No file of the unit is
 * changed; a restart of the unit undoes everything. What is seen from here is only what that code notes down, and what the iPhone answers.
 *
 * It is off until "Resize test" or "Size button" is tapped, in each run of the app anew. Then:
 *   waits      the pointers are put in as soon as the car has a server, which it makes anew whenever the iPhone is connected. The iPhone asks for the areas a moment after that:
 *              so carplay.c looks 25 times a second meanwhile
 *   ready      the iPhone has been told of both areas; all of it is as ever
 *   switching  it has been told which one counts, and has not answered yet
 *   small      it has said yes to the small one
 * After a change the iPhone describes its picture anew, and the car's library then throws every picture away until a whole one comes. It asks for one only the first time in a stream, and
 * a change may well bring two descriptions, at its beginning and at its end: in this car, on 28 December 2026, CarPlay became smaller and then stood still. So it is looked at from here whether the library waits (see_library), and a whole picture is asked for (whole_one).
 * While it waits, no other size is asked for: two descriptions without a whole picture between them, and the library gives the same memory back twice (both seen at the desk, tests/desk).
 * The test needs no tap from then on: small, full, small, full (steps), and it is over. The page asks for what was seen only then, as nobody knows whether a button over CarPlay can be reached.
 * The size button is the same without the steps: the iPhone is asked to show its own button for the size, which many cars have. When it is tapped, the iPhone asks for the other area, and our code in
 * DiPO.exe notes that (inside_on_control). From here on it goes like a step. While CarPlay is small, the page has the lower part of full view for itself. No iPhone has been seen to do this yet.
 * The map test goes the same way, but the iPhone is told of a second screen, the driver display, and nothing of areas. Then it sends its own map as a second stream (seen in this car on
 * 28 December 2026: 640 x 384, 16 a second), which our code in DiPO.exe takes. It goes from here to gauge.c, which decodes it and has it drawn between the gauges, until the test is stopped.
 *
 * It ends with a second tap, with the app, or by itself if something is not as expected: then the iPhone is told the full area once more, and the pointers are the car's own again.
 * All of this runs on the thread of carplay.c, except what the page calls. */
#include "player.h"
#include "unit.h"
#include "install30.h"
#include "keep.h"
#include "second.h"

enum { SMALL_H = 480 };                                /* as high as the unit's own CarPlay */
enum { SIZE_MS = 5000 };                               /* so long carplay.c may take to set the full size, of which the small area is a part */
enum { TROUBLE_MS = 1500 };                            /* the car may be about to make or to end its server just then: only what does not work for so long is taken for a failure */
enum { ANSWER_MS = 5000 };                             /* so long an iPhone may take for its answer before the page says that there is none */
enum { PICTURE_MS = 60000 };                           /* so long full view may wait for the first picture with both areas. It takes ten seconds or so */
enum { LEAVE_MS = 1000, END_MS = 4 * LEAVE_MS, END_LOOK_MS = 20 };      /* at the end, for the last change to be through, and then for the iPhone's answer to "the full area"; for all of the end; between two looks at it */
enum { NEW_STREAM_MS = 3000 };                         /* so long the iPhone may be without a stream after a tap on one of the sizes */
enum { STEP_MOST_MS = 1000 };                          /* what counts at most between two looks */
enum { COMMIT_RESERVE = 0x3000, READ_WRITE_RUN = 0x40, RELEASE = 0x8000, PAGE_BYTES = 4096 };      /* Windows' own numbers */
enum { NO_AREA = -1, MOVING = -2 };                    /* MOVING: from one to the other, only for tile_area */
enum { KEYS_X = 304, STOP_END = 494, STATE_END = 736, KEYS_Y = 12, KEYS_END = 88 };      /* where qml/main.qml has "Stop test" in full view, and beside it "Small size". Since 0.1.10 the page has neither, as it does not begin these tests */
enum { ITS_STREAM = 0x1334, STREAM_HEAD = 0x48, STREAM_THING = 0x100, THING_SETTINGS = 0x10, SETTINGS_MOST = 4096 };      /* in the library's session: its stream of CarPlay's pictures. In that: the head of what came last, and what has the new description that waits for a whole picture (where, how long, and two marks: the second one is that the library has asked for a whole picture) */
enum { ITS_CLIENT = 0x5A0D4, KEPT_SETTINGS = 0x60 };   /* in the library, and in what that leads to: its second pointer to the same settings, for a stream that begins without any */
enum { HEAD_WORDS = 32, HEAD_KIND = 1, HEAD_SIZE = 4, HEAD_AREA = 8, KINDS = 6, OTHER_KIND = 3, KIND_PICTURE = 0, KIND_DESCRIPTION = 1 };      /* a head: its length, its kind, the iPhone's clock; and as floating point numbers the picture's size and the area in it. Kinds seen: 0, 1, 2, 4 and 5 */
enum { SETTINGS_SEEN = 48, DESCRIPTIONS_MOST = 12, CLOSE_MS = 3000 };      /* so many of its bytes are compared and logged; so many descriptions are logged after one change; so long after a change it is looked at whenever carplay.c goes round, and as long as the library waits */
enum { WAITS_MS = 80, QUIET_MS = 1500, WHOLE_EACH_MS = 1000, WHOLE_MOST = 8, CALM_MS = 3000 };      /* a whole picture is asked for if the library waits so long, or if nothing has come for so long after a change; again after so long, or at once if one has come and the library waits anew; so often at most, until all has gone well for so long */
enum { BACK_MS = 3000, REOPEN_MS = 20000 };            /* if none of that helps, CarPlay's stream is begun anew: so long its picture has to be there again before the test ends, and so long it may take */
enum { SETTLE_MS = 1000 };                             /* so long after a change the new description may still be on its way */
enum { STEPS = 4, CUT_OFF_MOST = 3, BEGIN_MS = 5000, STEP_MS = 10000 };  /* small, full, small, full; how long the picture is there before the first one; how long each is, from the iPhone's answer on */

enum { MAP_W = GAUGE_W, MAP_H = GAUGE_H, MAP_WIDE_MM = 115, MAP_HIGH_MM = 69, MAP_X = 96, MAP_Y = 16, MAP_SEEN_W = 448, MAP_SEEN_H = 352 };      /* of Sensus-CarPlay-Core, core/map.c, measured on a 3.2: as many dots in a millimetre as on the middle screen, and what can be seen between the gauges */
enum { MAP_FPS_KNOWN = 30 };             /* pictures a second, at most; else those of rate.h. With 30 it sent 22 on average, the head unit drew 16 of them, and in the end it could not keep up (in the car, 28 December 2026). If no map comes with 15, the next test asks for 30 */
/* The unit's decoder can have the map, too (second.c), and then 30 are asked for. It has one stream for both videos, so the map's picture has to be as large as CarPlay's: the iPhone is told to draw in a part of it. That is in the middle,
 * near enough: an iPhone that does not know of such a part would draw in all of it, and the car's place on the map would still be in what is shown */
enum { MAP_MIDDLE_X = 368, MAP_MIDDLE_Y = 432, HIGH_MIDDLE_X = 464, HIGH_MIDDLE_Y = 544, MIDDLE_MIDDLE_X = 432, MIDDLE_MIDDLE_Y = 496 };      /* HIGH_: with High resolution, for which both videos are larger */
enum { MAP_COMES_MS = 60000, MAP_SAYS_MS = 5000 };     /* so long the iPhone may take for its first map after CarPlay is on show, and gauge.c for the first picture between the gauges after that; how often the log says how many came */
enum { HIDDEN_MS = 3000, BACK_WITHIN_MS = 2000 };      /* so long the car has not shown its map when the iPhone is told to stop drawing its own; a whole picture is asked for if none has come so long after it was told to go on */
enum { MAP_EACH = 16, WHOLE_AGAIN_MS = 10000, HEX_LINE = 32 };       /* pictures at each look; an iPhone is asked for a whole picture no more often than that: in Sensus-CarPlay-Core's cars it sometimes ended CarPlay's own picture then */

volatile int resize_state, resize_both, map_state, pinch_state, map_pictures, resize_damaged, resize_home, resize_full;
enum { NO_TEST, SIZE_TEST, MAP_TEST, BUTTON_TEST, TILE_MODE, PINCH_MODE };      /* TILE_MODE: the small area is for the tile on the home screen, and where the app is says which one is wanted; PINCH_MODE: two fingers, and nothing else */
static volatile int wanted;                            /* the test that the page wants */
static int mode;                                       /* the one that is on, or was last */
volatile int map_keeps;                                /* "Keep driver display on": it begins with the app, and comes back by itself */
static keeping keeps;
static int risky, proven;                              /* KEEP_TRY is on the disk: the map has only just begun; proven: the display has gone well for RISK_MS since the last failure */
static int alone_least, ended;                          /* it waits for at least so many ms; ended: how often DiPO.exe has ended with the map on, see resize_gone() */
static u32 risky_since, alone_since;                   /* alone_since: 0, or since when the test waits to begin by itself, with the app */
enum { RISK_MS = 60000, ALONE_MS = 60000 };            /* ALONE: so long the car may take to load its library when it has just been started */
#define RATE_20  L"map-20"                            /* the choice of rate.h; neither file: the usual one */
#define RATE_25  L"map-25"
#define RATE_30  L"map-30"                            /* by the video chips; second.c has marks of its own about whether they can */
#define RATE_60  L"map-60"
#define LARGE_ON L"map-large"                          /* "Large text", for the map that begins with the app */
volatile int chips_best, chips_last, chips_made, chips_solid = -1, chips_ms;      /* the last time that the chips drew the map: a page of ours, from which it is read, is where they do not */
volatile int map_told, map_now, map_best, map_chips, map_made, map_refused;
volatile int map_rate = RATE_USUAL;                    /* what the next map test asks for */
static int rate_now = RATE_USUAL, strikes, ask_known;  /* what this one has asked for; ask_known: none came with the usual one, so MAP_FPS_KNOWN */
#define NO_FILL  L"size-black"                         /* the space below a small CarPlay is not to be ours */
#define KEEP_ON  L"map-keep"                           /* the switch */
#define KEEP_TRY L"map-keep-try"                       /* if the next start finds this, the app or the unit went down with the map: it does not begin by itself then, if that was so twice in a row */
#define KEEP_TRY_2 L"map-keep-try-2"                   /* once is nothing: whoever drives for less than a minute switches the car off just then */
static volatile int wish = NO_AREA;                    /* the area that was tapped for */

static wishes want[] = { [SIZE_TEST] = { .small = { 0, 0, FULL_W, SMALL_H }, .resize_on = 1 },
  [BUTTON_TEST] = { .small = { 0, 0, FULL_W, SMALL_H }, .resize_on = 1, .button_on = BUTTON_IN_BOTH },
  [TILE_MODE] = { .small = { 0, 0, TILE_W, TILE_H }, .resize_on = 1, .button_on = BUTTON_IN_SMALL },      /* in full view a tap on it could do nothing: an app cannot go to the home screen by itself */
  [PINCH_MODE] = { .small = { 0, 0, FULL_W, SMALL_H } },
  [MAP_TEST] = { .small = { 0, 0, FULL_W, SMALL_H }, .map_on = 1 } };
static enum { OFF, ON, LEAVING } phase;
static resize_car car;
static u32 there;                                      /* our code in this DiPO.exe; 0: not there. It stays there when the test ends, and is used again */
static int foreign;                                    /* the code there is of another version of the app: only its pointers may be touched */
static int checked;                                    /* whether an earlier run of the app has left its pointers in this DiPO.exe */
static u32 looked_at, left_at, full_at, small_since, trouble_since, asked_at, tapped_at, waited;      /* full_at: 0, or when the iPhone was told the full area at the end; small_since: iPhones are not told the full size, since then; tapped_at: 0, or when a size was last asked for by a tap */
static struct { int by_hand, done, cut_off; u32 since; } steps;      /* cut_off: how often CarPlay's picture went away in the middle; done: how many have been asked for; since: when the picture came, or the iPhone's answer to the last one */
static int failed_before;                              /* CarPlay had been given up before this one began, and nobody has asked for it again: that says nothing about what the iPhone was told now */
static int first, told, shown, refused, asked, stays;  /* told: an iPhone has been told of the areas in this test; shown: and its picture has come; asked: the area it was asked for last;
                                                        * stays: it refused the full one while its picture was away */
static struct {                                        /* CarPlay's picture on its way through the library, in this test */
  u32 head[HEAD_WORDS], picture_at, any_at, settings, settings_bytes, mark, waits_since, asked_at, then, pictures, keys, moved_at, changed_at, answered_at, session; int unread, switched, is_there;
  u8 seen[SETTINGS_SEEN];
} flow;                                                /* picture_at, any_at: when the last head of a picture, or any head, was seen; settings: which ones wait; seen: the last ones; switched: a change was told, and is not through yet; then: how many pictures there were when a whole one was first asked for; is_there: the library has a stream now */
static struct { u32 kinds[KINDS], descriptions, waits, waited, asks, tries; int asking, fresh; } change;      /* the same since the last change. kinds: how often another head of each was seen; waits, waited: how often and how long the library has waited; asking: a whole picture is asked for, and none has come yet; fresh: the library waits anew since then; tries: how often it was asked for in this wait */
static u32 taken_out, taken_in;                        /* the settings whose second pointer we have taken out, see one_owner; how many sessions there had been then */
static enum { GOES, STUCK, ANEW } still;               /* no request has helped; the stream is begun anew */
static u32 still_since, back_at;
static int begin_anew;                                 /* for carplay.c, see resize_stuck */
static u8 work_room[WORK_BYTES] __attribute__((aligned(INSIDE_ALIGN)));      /* for install30 */
static inside was;                                     /* what our code had noted at the last look: only the part from NOTED on is filled in */
#define NOTED offsetof(inside, resize_on)
#define NOTED_BYTES (offsetof(inside, telling) - NOTED)

static volatile int pinch;                             /* this iPhone knows of two fingers */
static volatile int tile_place = AREA_FULL, tile_anew, tile_area = NO_AREA;      /* the area for the place where the app is; the app was moved, so its picture has to begin with a whole one; what the iPhone draws now; MOVING: not certain, as it has just been told; NO_AREA: it was told of none */

static void say(int is) { if (mode == MAP_TEST) map_state = is; else if (mode == PINCH_MODE) pinch_state = is; else resize_state = is; }
static int has_sizes(void) { return mode != MAP_TEST && mode != PINCH_MODE; }      /* CarPlay's own picture changes its size in this one */
static int without_it(void) { return look_is(LOOK_FINGERS) ? PINCH_MODE : NO_TEST; }      /* what goes on when the one with the map, or the one with the sizes, is turned off */
static void ends_by_itself(void)                       /* and is not wanted any more until it is tapped for again. The pinch goes on without it; if the reason is one for the pinch too, that finds out by itself */
{
  int this = mode;
  if (mode == PINCH_MODE) look_choose(LOOK_FINGERS, 0);
  __atomic_compare_exchange_n(&wanted, &this, without_it(), 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
}

/* ---- what install30.c needs of Windows. IHU 3.0: none of the three has been called in a car before ---- */
static void *(*room_there)(HANDLE, void *, DWORD, DWORD, DWORD);
static BOOL (*free_there)(HANDLE, void *, DWORD, DWORD), (*flush_there)(HANDLE, const void *, DWORD);
static int find_windows(void)
{
  if (room_there && free_there && flush_there) return 1;
  HANDLE core = dll_load("coredll.dll");
  room_there = dll_function(core, "VirtualAllocEx"); free_there = dll_function(core, "VirtualFreeEx"); flush_there = dll_function(core, "FlushInstructionCache");
  return room_there && free_there && flush_there;
}
static void give_back(u32 at)
{
  if (!free_there(car.dipo, (void *)at, 0, RELEASE)) LOGE("[resize] the memory at %x cannot be given back, error %u", at, GetLastError());
}
static u32 room(u32 bytes)                             /* and it is looked at through DiPO.exe before anything is written: it has to be all there, and empty */
{
  static u32 piece[PAGE_BYTES / 4];
  u32 at = (u32)room_there(car.dipo, 0, bytes, COMMIT_RESERVE, READ_WRITE_RUN), empty = !(at & (PAGE_BYTES - 1));
  if (!at) { LOGE("[resize] DiPO.exe gets no %u bytes, error %u", bytes, GetLastError()); return 0; }
  for (u32 done = 0; done < bytes && empty; done += sizeof piece) {
    u32 n = bytes - done < sizeof piece ? bytes - done : sizeof piece;
    empty = (u32)car.peek(at + done, piece, n);
    for (u32 i = 0; i < n / 4 && empty; i++) empty = !piece[i];
  }
  if (!empty) { LOGE("[resize] the memory at %x is not new memory of DiPO.exe, error %u", at, GetLastError()); give_back(at); return 0; }
  LOG("[resize] %u bytes at %x in DiPO.exe", bytes, at);
  return at;
}
static int flush(u32 at, u32 bytes)
{
  if (flush_there(car.dipo, (const void *)at, bytes)) return 1;
  LOGE("[resize] the processor cannot be told of the new code, error %u", GetLastError());
  return 0;
}
static outside windows(void) { return (outside){ car.peek, car.poke, room, give_back, flush }; }
outside resize_outside(const resize_car *c) { car = *c; outside o = windows(); if (!find_windows()) o.room = 0; return o; }      /* for sound.c, on the same thread */

/* ---- what our code has noted ---- */
static int read_notes(inside *now) { return there && car.peek(there + NOTED, (u8 *)now + NOTED, NOTED_BYTES); }
static int tell_ours(u32 at, u32 v, const char *what)  /* one of the values in `inside` that the app may set */
{
  if (car.poke(there + at, &v, sizeof v)) return 1;
  LOGE("[resize] our code in DiPO.exe cannot be told %s, error %u", what, GetLastError());
  return 0;
}
static int set_area(int area) { return tell_ours((u32)offsetof(inside, area_wanted), (u32)area, "which area counts"); }
static void log_notes(const inside *n)
{
  LOG("[resize] infos %u, sessions %u, setups %u; areas offered %u, picture %u; wanted %u, sent %u, now %u; told %u times, %u answers: %u, %u, for a whole picture %u; its button %u times; fingers %u, reports with two %u; error %u", n->infos, n->sessions, n->setups, n->areas_offered, n->screen_up,
      n->area_wanted, n->area_sent, n->area_now, n->tells, n->answers, n->answer[AREA_FULL], n->answer[AREA_SMALL], n->answer[TOLD_MAIN_KEY], n->asks, n->fingers, n->second_reports, n->error);
}
/* ---- CarPlay's own picture ---- */
static int since(u32 then, u32 t) { return (int)(t - then); }      /* with a sign: `then` is t | 1, so that it is never 0, and may be one ahead */
static int after(u32 t) { return flow.changed_at ? since(flow.changed_at, t) : 0; }      /* the last change */
static int whole_number(float f) { enum { MOST = 100000 }; return f > -MOST && f < MOST ? (int)f : -1; }      /* what was read while the library wrote may be anything */
static void see_head(const u32 *head, u32 t)           /* another one than at the last look. Some come and go between two looks */
{
  u32 kind = head[HEAD_KIND] & 0xFF;
  float f[HEAD_WORDS];
  memcpy(f, head, sizeof f); memcpy(flow.head, head, sizeof flow.head);
  change.kinds[kind < KINDS ? kind : OTHER_KIND]++;
  flow.any_at = t;
  if (kind == KIND_PICTURE) flow.picture_at = t;
  if (kind != KIND_DESCRIPTION || change.descriptions++ >= DESCRIPTIONS_MOST) return;
  LOG("[resize] %d ms after the change: A DESCRIPTION, %u bytes, %x; the picture %d x %d, the area %d,%d %d x %d", after(t), head[0], head[HEAD_KIND], whole_number(f[HEAD_SIZE]), whole_number(f[HEAD_SIZE + 1]),
      whole_number(f[HEAD_AREA]), whole_number(f[HEAD_AREA + 1]), whole_number(f[HEAD_AREA + 2]), whole_number(f[HEAD_AREA + 3]));
}
static int are_settings(const u8 *p, u32 n, u32 bytes) /* each unit with its length before it, the first of them of the kind that all settings begin with */
{
  enum { LENGTH = 4, KIND = 31, FIRST_KIND = 7 };
  if (n <= LENGTH) return 0;
  u32 length = (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3];
  return length && length < bytes - LENGTH && (p[LENGTH] & KIND) == FIRST_KIND;
}
static void see_settings(u32 at, u32 bytes, u32 t)     /* others wait than at the last look */
{
  u8 now[SETTINGS_SEEN];
  char line[3 * SETTINGS_SEEN + 16];
  u32 n = bytes < sizeof now ? bytes : sizeof now;
  if (!car.peek(at, now, n)) return;
  int same = bytes == flow.settings_bytes && !memcmp(now, flow.seen, n);
  LOG("[resize] %d ms after the change: settings wait in the library, %u bytes%s%s", after(t), bytes, same ? ", the same as before" : ": ", same ? "" : hex_text(line, sizeof line, now, n, SETTINGS_SEEN));
  if (!are_settings(now, n, bytes)) {                  /* seen in the car on 28 December 2026, after four descriptions within a third of a second */
    LOGE("[resize] these are no settings: the library has given that memory back while it still needs it. The unit has to be restarted before CarPlay is used again");
    resize_damaged = 1;
  }
  memcpy(flow.seen, now, n); flow.settings_bytes = bytes;
}
/* The library has two pointers to the settings that wait. At the next ones it gives that memory back by the first, takes new memory for them, and gives it back by the second as well: if it got the
 * same place again, the new settings are lost, and the decoder gets whatever is there next (seen at the desk with the car's own library, tests/desk). One change may well bring two
 * descriptions. So the second pointer is taken out while settings wait, and put back after that. If the library comes in between, a few bytes stay taken until DiPO.exe ends, no more */
static void one_owner(u32 session, u32 thing, u32 settings)
{
  static const u32 none = 0;
  u32 client = 0, kept = 0, still_waits = 0;
  if (!settings && !taken_out) return;
  if (!session) { taken_out = 0; return; }             /* it has ended, and with it perhaps what they belong to */
  if (!car.peek(car.library + ITS_CLIENT, &client, sizeof client) || !client || !car.peek(client + KEPT_SETTINGS, &kept, sizeof kept)) return;
  if (!settings) {
    /* Put back only what is surely still there. It would be gone if others had come: then the library has their pointer here, until the session ends. Our code in DiPO.exe notes that end before the library
     * tidies up. So if there was nothing here a moment ago, and the session goes on, nothing has happened to them. Else they are left alone */
    inside now;
    int there_still = !kept && read_notes(&now) && now.session == session && now.sessions == taken_in;
    if (there_still && !car.poke(client + KEPT_SETTINGS, &taken_out, sizeof taken_out)) LOGE("[resize] the library's second pointer to its settings cannot be put back, error %u", GetLastError());
    taken_out = 0;
    return;
  }
  if (kept && kept != settings) return;
  if (kept && !car.poke(client + KEPT_SETTINGS, &none, sizeof none)) { LOGE("[resize] the library's second pointer to its settings cannot be taken out, error %u", GetLastError()); return; }
  int others = car.peek(thing + THING_SETTINGS, &still_waits, sizeof still_waits) && still_waits && still_waits != settings;      /* just now: the library has given back those that we saw. If none wait any more, they are still there */
  taken_out = others ? 0 : settings; taken_in = was.sessions;
}
static void see_library(u32 session, u32 t)            /* The session may be gone meanwhile: then nothing is there, or what is there does not look like it */
{
  u32 stream = 0, thing = 0, head[HEAD_WORDS] = { 0 }, its[3] = { 0 };
  int read = session && car.peek(session + ITS_STREAM, &stream, sizeof stream);
  int is = read && stream && car.peek(stream + STREAM_HEAD, head, sizeof head) && car.peek(stream + STREAM_THING, &thing, sizeof thing), unknown = session && !is && (!read || stream);
  if (is && thing && !car.peek(thing + THING_SETTINGS, its, sizeof its)) { unknown = 1; memset(its, 0, sizeof its); if (!flow.unread++) LOG("[resize] what the library has at %x cannot be read, error %u", thing, GetLastError()); }
  flow.is_there = is && thing;
  if (flow.is_there && memcmp(head, flow.head, sizeof head)) see_head(head, t);
  int waits = its[0] && its[1] && its[1] <= SETTINGS_MOST;
  u32 mark = its[2] >> 8 & 0xFF;
  if (mark && !flow.mark) LOG("[resize] %d ms after the change: the library itself has asked for a whole picture. It does not do so again in this stream", after(t));
  flow.mark = mark;
  if (waits && its[0] != flow.settings) see_settings(its[0], its[1], t);
  flow.settings = waits ? its[0] : 0;
  if (!unknown) one_owner(session, thing, flow.settings);      /* what cannot be read says nothing about what waits */
  if (flow.waits_since && (!waits || car.keys != flow.keys)) {      /* over; or a whole one has come, and it already waits for the next one */
    u32 ms = t - flow.waits_since;
    change.waited += ms; flow.waits_since = 0;
    if (ms >= WAITS_MS) LOG("[resize] the library has waited %u ms for a whole picture", ms);
  }
  if (waits && !flow.waits_since) { flow.waits_since = t | 1; change.waits++; change.fresh = 1; }
  if (car.keys != flow.keys) { flow.keys = car.keys; LOG("[resize] %d ms after the change: a whole picture has come, number %u%s", after(t), car.keys, waits ? ", and the library waits for another" : ""); }
  if (car.pictures != flow.pictures) { flow.pictures = car.pictures; flow.moved_at = t; }
}
static void log_flow(const char *what, u32 t)
{
  LOG("[resize] %s: %u pictures and %u whole ones so far, the last one %u ms ago; the library waited %u times, %u ms%s; a whole picture was asked for %u times, and by the library itself %s", what, car.pictures, car.keys,
      t - flow.moved_at, change.waits, change.waited, flow.waits_since ? " and still does" : "", change.asks, flow.mark ? "once" : "not yet");
  LOG("[resize] seen in the library since the change, at least: %u heads of pictures, the last %d ms ago; %u descriptions; %u, %u and %u of the kinds 2, 4 and 5, %u others; the last thing had %x %x %x %x", change.kinds[KIND_PICTURE],
      flow.picture_at ? since(flow.picture_at, t) : -1, change.kinds[KIND_DESCRIPTION], change.kinds[2], change.kinds[4], change.kinds[5], change.kinds[OTHER_KIND], flow.head[0], flow.head[1], flow.head[2], flow.head[3]);
}
static const char *no_reason(u32 t)                    /* no picture comes, and the library does not wait */
{
  return flow.picture_at && since(flow.picture_at, t) < QUIET_MS ? "pictures reach the library, but it does not pass them on"
       : flow.any_at && since(flow.any_at, t) < 2 * QUIET_MS ? "the iPhone sends something, but no pictures: it may have nothing new to show" : "nothing at all reaches the library: the iPhone may have nothing new to show";
}
/* After a change: a whole picture is asked for until pictures come again. 0: none do, and the library waits */
static int whole_one(int answered, u32 t)
{
  if (change.asking && car.pictures != flow.then && !flow.waits_since) { LOG("[resize] pictures come again, %u ms after a whole one was asked for; %u whole ones so far", t - flow.asked_at, car.keys); change.asking = flow.switched = 0; }
  if (change.asks && !change.asking && !flow.waits_since && since(flow.asked_at, t) >= CALM_MS) change.asks = 0;
  if (answered && flow.switched && !flow.answered_at) flow.answered_at = t | 1;
  int waits = flow.waits_since && since(flow.waits_since, t) >= WAITS_MS;
  int quiet = flow.is_there && flow.switched && flow.answered_at && since(flow.answered_at, t) >= QUIET_MS && since(flow.moved_at, t) >= QUIET_MS;
  if (flow.switched && flow.answered_at && !change.asking && !waits && !quiet && since(flow.answered_at, t) >= 2 * QUIET_MS) flow.switched = 0;      /* it goes on by itself */
  if (!waits && !quiet && !change.asking) return 1;
  int last = change.asks == WHOLE_MOST;
  if (change.asks && since(flow.asked_at, t) < WHOLE_EACH_MS && (last || !waits || !change.fresh)) return 1;
  if (last && waits) return 0;
  if (last) { log_flow(no_reason(t), t); change.asks = change.asking = flow.switched = 0; return 1; }
  if (!change.asking) { log_flow(waits ? "the library waits for a whole picture" : "no picture comes after the change", t); flow.then = car.pictures; change.asking = 1; }
  if (change.fresh) change.tries = 0;
  u32 how = change.tries++ % 2 ? KEY_NAMED : KEY_PLAIN;      /* both should reach the same screen */
  LOG("[resize] a whole picture is asked for, %s", how == KEY_NAMED ? "by the screen's name" : "as the library does");
  tell_ours((u32)offsetof(inside, main_key_wanted), how, "that a whole picture is wanted");
  change.asks++; change.fresh = 0; flow.asked_at = t | 1;
  return 1;
}
static void ask_for(int area, u32 t)
{
  if (area == AREA_SMALL) box_step("the iPhone is told that only %u x %u of %u x %u count", want[mode].small[2], want[mode].small[3], FULL_W, FULL_H);
  else LOG("[resize] the iPhone is told that all of the picture counts");
  /* Without a transition: with one of 300 ms the iPhone sent up to four new descriptions for one change, the picture was away for 0.8 to 1.2 s, and once the library's memory was damaged; without one there were two, and it was away
   * for 0.3 s (in the car, 28 December 2026) */
  tell_ours((u32)offsetof(inside, switch_ms), 0, "how long the change takes");
  if (!set_area(area)) return;
  memset(&change, 0, sizeof change);
  flow.answered_at = 0; flow.switched = 1; flow.changed_at = t | 1; flow.moved_at = t;
  asked = area; asked_at = t; refused = 0;
}

/* ---- the end of the test ---- */
static void go_on_drawing(void);
static void risk(int is) { if (is != risky) { risky = is; risky_since = GetTickCount(); carplay_mark(KEEP_TRY, is); if (!is) carplay_mark(KEEP_TRY_2, 0); } }
static void leave(int why, u32 t)
{
  risk(0);
  LOG("[resize] the test ends (%d)", why);
  if (why != RESIZE_OFF) ends_by_itself();
  if (mode == MAP_TEST) { gauge_end(); second_end(); go_on_drawing(); }
  phase = LEAVING; left_at = t; full_at = 0; asked = tile_area = NO_AREA; pinch = 0; say(why);
}
static void leaving(u32 t)
{
  inside now;
  outside o = windows();
  if (there) {
    int is = !foreign && has_sizes() && read_notes(&now) && now.session && now.screen_up, small = is && (now.area_sent != AREA_FULL || now.area_now != AREA_FULL);
    if (!full_at) {                                    /* not while the library waits, nor while the last change may still bring a description */
      see_library(is ? now.session : 0, t);
      int soon = small && flow.changed_at && since(flow.changed_at, t) < SETTLE_MS;
      if ((flow.waits_since || soon) && t - left_at < LEAVE_MS) return;
      full_at = t | 1;
      if (flow.waits_since) LOG("[resize] the library still waits for a whole picture: the iPhone is not told the full area any more"); else if (!foreign) { tell_ours((u32)offsetof(inside, switch_ms), 0, "how long the change takes"); set_area(AREA_FULL); }      /* without a transition there is one description, not two */
    }
    if (small && !flow.waits_since && since(full_at, t) < LEAVE_MS) return;
    if (small) LOG("[resize] the iPhone has not said yes to the full area");
    one_owner(is ? now.session : 0, 0, 0);             /* all is the library's own again, also if it still waits */
    if (remove30(&o, car.library, there)) LOG("[resize] the library's pointers are its own again. An iPhone that is connected keeps the areas until it is unplugged");
    else if (since(full_at, t) < 2 * LEAVE_MS) return;
    else { LOGE("[resize] the library's pointers cannot be put back: the unit has to be restarted"); say(RESIZE_NO_ACCESS); }
  }
  phase = OFF;
}

/* ---- our icon in CarPlay, with every one of them: a tap on it brings the page ---- */
static void own_icon(wishes *w)
{
  static const struct { const wchar_t *file; u32 side; } PICTURE[ICONS] = { { L"app\\carplay-120.png", 120 }, { L"app\\carplay-180.png", 180 }, { L"app\\carplay-256.png", 256 } };      /* made by build.py; LIVI has these sizes too */
  static const u8 *kept[ICONS];
  static DWORD bytes[ICONS];
  for (int i = 0; i < ICONS; i++) {
    if (!kept[i]) {
      wchar_t path[320];
      wsprintfW(path, L"%s%s", g_base, PICTURE[i].file);
      kept[i] = ihu_read_file(path, &bytes[i]);
      if (!kept[i]) { LOGE("[icon] %S cannot be read, error %u", path, GetLastError()); continue; }
    }
    w->icon[i].from = kept[i]; w->icon[i].bytes = bytes[i]; w->icon[i].side = PICTURE[i].side;
  }
  w->icon_on = 1;
}
static void see_icon(const inside *now)
{
  if (now->icons_offered != was.icons_offered) LOG("[icon] the iPhone was told of our icon, %u times so far", now->icons_offered);
  if (now->home_taps == was.home_taps) return;
  LOG("[icon] OUR ICON IN CARPLAY WAS TAPPED, number %u: the page comes", now->home_taps);
  resize_home++;
}

/* ---- the test ---- */
static void size_map(void);
static void map_begin(void);
static u32 night_there;                                /* what our code in DiPO.exe has been told about light and dark; NIGHTS: nothing since this began */
static void begin(u32 t)
{
  int which = wanted;
  if (!which) return;                                  /* just now tapped for the end */
  mode = which;
  LOG("[resize] the %s test begins; DipoClient.dll at %x", mode == MAP_TEST ? "map" : mode == BUTTON_TEST ? "size button" : mode == TILE_MODE ? "home tile" : mode == PINCH_MODE ? "two fingers" : "resize", car.library);
  if (!car.library) { say(RESIZE_OTHER_CAR); ends_by_itself(); return; }
  if (!find_windows()) { say(RESIZE_NO_ROOM); ends_by_itself(); return; }
  if (foreign || !read_notes(&was)) memset(&was, 0, sizeof was);      /* the code may be there from before, with its notes */
  first = 1; told = shown = refused = stays = 0; failed_before = carplay_live < 0; asked = wish = NO_AREA; small_since = trouble_since = tapped_at = waited = 0; asked_at = t;
  memset(&steps, 0, sizeof steps); steps.by_hand = mode == BUTTON_TEST || mode == TILE_MODE; tile_area = NO_AREA; pinch = 0; memset(&flow, 0, sizeof flow); memset(&change, 0, sizeof change);
  flow.pictures = car.pictures; flow.keys = car.keys; flow.moved_at = t; taken_out = 0; still = GOES; begin_anew = 0;
  if (mode == MAP_TEST && !gauge_begin()) { say(GAUGE_NO_DECODER); ends_by_itself(); return; }
  phase = ON; say(RESIZE_WAITS); night_there = NIGHTS;
  if (mode == MAP_TEST) size_map();
  own_icon(&want[mode]);
  want[mode].dock = mode == PINCH_MODE || carplay_high == HIGH_ON ? DOCK_BY_IPHONE :      /* its place is told in dots of the usual size */
    (u32)look_is(LOOK_DOCK); want[mode].fingers_on = mode == PINCH_MODE || look_is(LOOK_FINGERS);
  if (want[mode].fingers_on) LOG("[touch] the iPhone is to hear of two fingers");
  if (mode == MAP_TEST) want[mode].resize_on = want[mode].dock != DOCK_BY_IPHONE;      /* the dock's place is told with the two areas for the size. Without a wish for it the iPhone hears nothing of them, as in 0.1.9; with one, CarPlay stays in the full one */
  if (want[mode].dock) LOG("[resize] CarPlay's dock is to be %s", want[mode].dock == DOCK_BELOW ? "at the bottom" : "at the driver's side");
  map_begin();
  carplay_resize();
}
static int failure(int is)                             /* what the page says about it */
{
  switch (is) {
    case IN_OTHER_LIBRARY: return RESIZE_OTHER_CAR;
    case IN_SOMEONE_ELSE: return RESIZE_SOMEONE_ELSE;
    case IN_OLD_ONE: return RESIZE_OLD_ONE;
    case IN_NO_ACCESS: case IN_BAD_WISH: return RESIZE_NO_ACCESS;
    default: return RESIZE_NO_ROOM;                    /* no memory; not whole; crooked */
  }
}
static int placed;                                     /* our code is where the iPhone's next connection finds it */
static void put_in_place(u32 t)
{
  outside o = windows();
  int is = still30(&o, car.library, there);
  if (is == 1 || (!is && !first)) { trouble_since = 0; placed = is == 1; return; }
  placed = 0;
  if (!carplay_size) {                                 /* install30 would not refuse: the small area fits into the unit's own size as well */
    if (!small_since) small_since = t | 1;
    if ((int)(t - small_since) < SIZE_MS) return;
    LOGE("[resize] the full size has not been set");
    leave(RESIZE_NO_ACCESS, t);
    return;
  }
  small_since = 0;
  if (is && !trouble_since) box_step("our code goes into DiPO.exe, for the iPhone's next connection");
  u32 before = there;
  is = install30(&o, car.library, &want[mode], &there, work_room);
  first = 0;
  if (is == IN_NOT_YET) return;
  if (is == IN_PLACE) { placed = 1; LOG("[resize] our code is at %x%s, and the server leads there", there, there == before ? " as before" : ""); trouble_since = 0; return; }
  if (!trouble_since) { trouble_since = t | 1; LOG("[resize] it cannot be put in place yet: %d", is); }
  if ((is == IN_NO_ACCESS || is == IN_SOMEONE_ELSE || is == IN_BAD_WISH) && (int)(t - trouble_since) < TROUBLE_MS) return;
  LOGE("[resize] our code cannot be put in place: %d", is);
  leave(failure(is), t);
}
static int no_picture(u32 t, int offered, const inside *now)      /* 1: the iPhone was told of something new, and CarPlay's own picture has not come: the test is over */
{
  if (offered && carplay_live == LIVE_YES) shown = 1;
  if (carplay_live >= 0) failed_before = 0;
  if (!told || shown || failed_before) return 0;
  if (car.expected && !car.covered) waited += t - looked_at < STEP_MOST_MS ? t - looked_at : STEP_MOST_MS;
  if (waited <= PICTURE_MS && carplay_live != LIVE_NO_PICTURE && carplay_live != LIVE_NO_ANSWER) return 0;
  LOGE("[resize] the iPhone was told of %s, and no picture has come (%d, %u ms): %u sessions", mode == MAP_TEST ? "a second screen" : mode == PINCH_MODE ? "two fingers" : "two areas", carplay_live, waited, now->sessions);
  leave(RESIZE_NO_PICTURE, t);
  return 1;
}
/* The next step by itself, while CarPlay's picture is there: its area; NO_AREA: not now. An iPhone that says no or nothing is asked for all steps all the same: that is what the test is to find out */
static int next_step(int ready, int answered, u32 t)
{
  if (!ready) {                                        /* it begins anew when the picture is back, but not for ever: the steps themselves may be what takes it away */
    if (steps.done && ++steps.cut_off >= CUT_OFF_MOST) { LOG("[resize] CarPlay's picture went away %d times during the steps", steps.cut_off); leave(RESIZE_DONE, t); }
    steps.since = 0; steps.done = 0; return NO_AREA; }
  if (steps.by_hand) return NO_AREA;
  if (!steps.since) steps.since = t | 1;
  if (!answered && t - asked_at <= ANSWER_MS) { steps.since = t | 1; return NO_AREA; }
  if ((int)(t - steps.since) < (steps.done ? STEP_MS : BEGIN_MS)) return NO_AREA;
  if (flow.waits_since) return NO_AREA;                /* whole_one sees to that */
  if (steps.done) log_flow("the end of this step", t);
  if (steps.done == STEPS) { leave(RESIZE_DONE, t); return NO_AREA; }
  steps.since = t | 1;
  int area = steps.done++ % 2 ? AREA_FULL : AREA_SMALL;
  LOG("[resize] step %d of %d; CarPlay's picture is %d x %d", steps.done, STEPS, carplay_w, carplay_h);
  return area;
}
static int anew(int picture, u32 t)                    /* no request has helped, and carplay.c begins the stream anew, as a tap on the button did in the car on 28 December 2026. 1: the test is over */
{
  if (!picture) { still = ANEW; back_at = 0; begin_anew = 0; }      /* or the camera has come first */
  else if (still == ANEW && !back_at) { back_at = t | 1; LOG("[resize] CarPlay's picture is there again, %d ms after it was given up", since(still_since, t)); }
  if (back_at && !flow.waits_since && since(back_at, t) >= BACK_MS) { leave(RESIZE_FROZEN, t); return 1; }
  if (car.covered || !car.expected) still_since = t | 1;      /* the camera, a call, the home screen: that time does not count */
  if (since(still_since, t) < REOPEN_MS && carplay_live != LIVE_NO_PICTURE && carplay_live != LIVE_NO_ANSWER) return 0;
  LOGE("[resize] CarPlay's picture has not come back");
  leave(RESIZE_NO_PICTURE, t);
  return 1;
}
static int is_hex(u8 c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }
static void log_bytes(const char *what, const u8 *p, u32 n)
{
  char line[3 * HEX_LINE + 16];                        /* hex_text leaves some room free */
  LOG("%s, %u bytes:", what, n);
  for (u32 i = 0; i < n; i += HEX_LINE) LOG("%s %u: %s", what, i, hex_text(line, sizeof line, p + i, n - i < HEX_LINE ? n - i : HEX_LINE, HEX_LINE));
}
/* The screen's name in it is made of the address of a radio, "02:11:22:33:44:55" (seen in a car). People send their logs, and it tells one car or iPhone from all others, so it is not written down */
static void hide_addresses(u8 *p, u32 n)
{
  enum { NAME = 12, REST = 3 };                        /* an address without its colons; and what may be left of one at the end of what we have */
  u32 i;
  for (u32 at = 0; at < n; at += i + 1) {
    for (i = 0; at + i < n && (is_hex(p[at + i]) || p[at + i] == ':' || p[at + i] == '-'); i++) { }
    if (i >= NAME || (at + i == n && i > REST)) memset(p + at, 'x', i);
  }
}
/* The iPhone's own button for the size was tapped: the area that it wants. If it does not say which, in a way that we know, it is the other one: there are only two */
static int its_button(const inside *now)
{
  static const char *const HOW[] = { "in a way that we do not know", "as a number", "as the index in an area", "as an index" };
  u8 raw[ASK_BYTES];
  u32 n = now->ask_bytes < sizeof raw ? now->ask_bytes : sizeof raw;
  int known = now->ask_how > ASK_UNKNOWN && now->ask_how <= ASK_INDEX && now->ask_area < AREAS, area = known ? (int)now->ask_area : now->area_wanted == AREA_SMALL ? AREA_FULL : AREA_SMALL;
  LOG("[resize] THE IPHONE'S BUTTON FOR THE SIZE, number %u: it says %u, %s; that is the %s area", now->asks, now->ask_area, HOW[now->ask_how <= ASK_INDEX ? now->ask_how : ASK_UNKNOWN], area == AREA_SMALL ? "small" : "full");
  if (n && car.peek(there + (u32)offsetof(inside, ask_raw), raw, n)) { hide_addresses(raw, n); log_bytes("[resize] its request", raw, n); }
  if (now->ask_bytes > n) LOG("[resize] that was only the beginning of %u bytes", now->ask_bytes);
  return area;
}
/* An iPhone hears of two fingers only when it connects. One that connected with the wish is right, also if the library could not say it: then it stays with one, and connecting again would not help */
static int fingers_fit(const inside *now)
{
  static u32 said;                                     /* the last session that was looked at */
  if (now->session && now->fingers && now->sessions != said && now->fingers != FINGERS_WANTED) {
    said = now->sessions;
    if (now->fingers == FINGERS_TOLD) LOG("[touch] this iPhone knows of two fingers"); else LOGE("[touch] the library's touch screen is not as expected: this iPhone has one finger");
  }
  pinch = now->session && now->fingers == FINGERS_TOLD;
  return !now->fingers == !want[mode].fingers_on;
}
/* While the plane is away the filters throw everything away, and then begin with a whole picture. A change of the size brings one (car, 28 December 2026: 0.2 to 0.5 s after it). If none has come a moment
 * after the iPhone has said yes, or if there was nothing to change, it is asked for */
static struct { u32 keys, at; int waits, changed, picture; } fresh;      /* keys: as many had come when the app moved; at: since when the iPhone draws for the place */
enum { COMES_BY_ITSELF_MS = 400 };
static void moved(void) { fresh.keys = car.keys; fresh.at = 0; fresh.waits = 1; fresh.changed = 0; }
static void whole_for_tile(int picture, u32 t)
{
  if (mode != TILE_MODE) { fresh.waits = fresh.picture = 0; return; }
  if (picture && !fresh.picture && tile_place == AREA_SMALL) moved();      /* a new stream's first picture was for full view */
  fresh.picture = picture;
  if (!picture || !fresh.waits) return;
  if (car.keys != fresh.keys && tile_area == tile_place) { fresh.waits = 0; return; }
  if (tile_area != tile_place) { fresh.changed = 1; fresh.at = 0; return; }
  if (!fresh.at) fresh.at = t | 1;
  if (fresh.changed && since(fresh.at, t) < COMES_BY_ITSELF_MS) return;
  fresh.waits = 0;
  LOG("[tile] no whole picture has come since the move: it is asked for");
  tell_ours((u32)offsetof(inside, main_key_wanted), KEY_PLAIN, "that a whole picture is wanted");
}
static void follow(u32 t)
{
  static inside now;
  if (!read_notes(&now)) { if (!told) resize_state = RESIZE_WAITS; return; }
  if (memcmp((const u8 *)&now + NOTED, (const u8 *)&was + NOTED, offsetof(inside, settings_bytes) - NOTED)) log_notes(&now);      /* what follows is the map's, and may go on from an earlier test */
  int knows = now.areas_offered && now.told_dock == want[mode].dock && fingers_fit(&now) && (!want[mode].button_on || now.button == want[mode].button_on);      /* an iPhone from another test has the areas, but not this one's button, nor its small area; or it knows another place for the dock: it has to connect again (the reviews of 28 Dec) */
  int offered = now.session && knows, picture = carplay_live == LIVE_YES;
  int new_one = now.sessions != was.sessions;
  if (new_one) refused = stays = 0;
  if (picture) stays = 0;
  if (!picture || now.setups != was.setups) change.asks = change.asking = flow.switched = 0;      /* another stream comes then, with a whole picture */
  if (knows && (now.session || now.infos != was.infos)) told = 1;      /* it may be gone already */
  if (now.asks != was.asks) {                          /* the last one counts, if there were more since the last look */
    int area = its_button(&now);
    if (mode == BUTTON_TEST) wish = area;
    else if (mode != TILE_MODE) LOG("[resize] this test has its own steps, so nothing is changed");
    else if (tile_place == AREA_SMALL && area == AREA_FULL) { LOG("[tile] full view comes"); resize_full++; }
    else LOG("[tile] the app is in full view, or it said the tile: nothing is changed, only the home button leads there");
  }
  if (now.answers != was.answers) LOG("[resize] the iPhone has answered, %u ms after it was told", t - asked_at);
  see_icon(&now);
  was = now;
  if (asked != NO_AREA && now.area_wanted != (u32)asked) { LOG("[resize] the iPhone said no"); refused = 1; stays = !picture; asked = NO_AREA; }      /* our code has taken the wish back */
  if (asked != NO_AREA && now.area_now == (u32)asked) asked = NO_AREA;

  flow.session = offered ? now.session : 0;
  see_library(flow.session, t);
  if (offered && picture && still != STUCK && !whole_one(asked == NO_AREA, t)) {
    LOGE("[resize] CarPlay's picture stands still%s", still ? ", once more" : ": its stream is let go, and asked for again");
    log_flow("the end", t);
    if (still) { leave(RESIZE_NO_PICTURE, t); return; }
    still = STUCK; still_since = t | 1; back_at = 0; begin_anew = 1;
  }
  if (!offered || new_one) { still = GOES; begin_anew = 0; }      /* unplugged: the test goes on with the next connection */
  if (still && anew(picture, t)) return;
  int tapped = flow.waits_since || still ? NO_AREA : __atomic_exchange_n(&wish, NO_AREA, __ATOMIC_SEQ_CST);      /* it stays wished for */
  if (mode == TILE_MODE) {
    int place = tile_place, again = __atomic_exchange_n(&tile_anew, 0, __ATOMIC_SEQ_CST);
    if (again) moved();
    if (flow.waits_since || still) { if (again) tile_anew = 1; }      /* not now, but it stays wished for */
    else if (offered && picture && now.area_wanted != (u32)place && (again || !refused)) tapped = place;      /* one that has said no is asked once more after the next move, not at each look */
  }
  if (offered && picture && tapped != NO_AREA) steps.by_hand = 1;
  int step = still ? NO_AREA : next_step(offered && picture, asked == NO_AREA, t);
  if (phase != ON) return;                             /* that was the last one */
  if (step != NO_AREA) tapped = step;
  if (offered && picture && (tapped == AREA_FULL || tapped == AREA_SMALL) && now.area_wanted != (u32)tapped) { ask_for(tapped, t); now.area_wanted = (u32)tapped; tapped_at = t | 1; }
  /* Without a picture the full area counts again: nobody knows with which one it would come back */
  else if (!picture && !stays && !flow.waits_since && now.area_wanted != AREA_FULL) { ask_for(AREA_FULL, t); now.area_wanted = AREA_FULL; }

  if (offered) resize_both = 1;
  tile_area = !offered || !picture ? NO_AREA : still || flow.waits_since || now.area_now != now.area_wanted ? MOVING : (int)now.area_now;
  whole_for_tile(offered && picture, t);
  if (no_picture(t, offered, &now)) return;
  resize_state = !offered ? RESIZE_WAITS : still ? RESIZE_SWITCHING : now.area_wanted != now.area_now ? t - asked_at > ANSWER_MS ? RESIZE_MUTE : RESIZE_SWITCHING : now.area_now == AREA_SMALL ? RESIZE_SMALL : refused ? RESIZE_NO : RESIZE_READY;
}

/* ---- two fingers, and nothing else ---- */
static void follow_pinch(u32 t)
{
  static inside now;
  if (!read_notes(&now)) { if (!told) say(RESIZE_WAITS); return; }
  if (memcmp((const u8 *)&now + NOTED, (const u8 *)&was + NOTED, offsetof(inside, settings_bytes) - NOTED)) log_notes(&now);
  int knows = fingers_fit(&now), offered = now.session && knows;
  if (knows && (now.session || now.infos != was.infos)) told = 1;
  see_icon(&now);
  was = now;
  if (offered && now.fingers == FINGERS_REFUSED) { LOGE("[touch] so there is nothing left to do"); leave(RESIZE_OTHER_CAR, t); return; }
  if (!no_picture(t, offered, &now)) say(offered ? RESIZE_READY : RESIZE_WAITS);
}

/* ---- the iPhone's map ---- */
static struct { u32 ring, at, streams, pictures, keys, bytes, largest, lost, unread, first_at, shown_at, said_at, said, whole_at, no_settings; } map;      /* streams: how many had begun at the last look; lost: how often the ring was read too late; whole_at: when a whole picture was last asked for, or 0; no_settings: gauge.c has to be told them from what our code in DiPO.exe has kept */
static volatile int zoom;                              /* what was tapped for: ZOOM_IN, ZOOM_OUT, or 0 */
static void want_whole(u32 t) { map.whole_at = t | 1; gauge_ask_now = 0; tell_ours((u32)offsetof(inside, key_wanted), 1, "that a whole picture is wanted"); }
static struct { u32 hidden_at, back_at, pictures; int on, never, asks; } pause;      /* on: the iPhone has been told to stop drawing its map; never: that ended its stream; asks: nothing came after the pause */
static u32 look_told;                                  /* which of the owner's choices our code in DiPO.exe has; counted from 1 */
static int no_wide;                     /* no map has come from an iPhone that was told of the large picture, or of so many: the next test asks in another way */
static int has_line(void) { static const u8 ITS[] = { LOOK_PLAYER, LOOK_RATE, LOOK_TRIP, LOOK_TRIPS, LOOK_ROAD, LOOK_FORCE, LOOK_TIRES }; for (u32 i = 0; i < sizeof ITS; i++) if (look_is(ITS[i])) return 1; return 0; }
enum { BELOW_LINE = PLAYER_TOP + PLAYER_H + 2, SEEN_BELOW = 328 };      /* with the line above the map: as many rows as an arrival time needs, see look.c */
enum { CARD_MAP_Y = 8, BELOW_CARD = PLAYER_CARD_TOP + PLAYER_MOST + 2 };      /* the card is higher: so the iPhone gets the rows that are missing above, where the map can be seen as well */
static int design(void) { return has_line() ? look_is(LOOK_DESIGN) : DESIGN_LINE; }
static u32 seen_high(void) { return !has_line() ? MAP_SEEN_H : look_is(LOOK_TOP) ? SEEN_BELOW : design() == DESIGN_CARD ? PLAYER_CARD_Y - CARD_MAP_Y : PLAYER_Y - MAP_Y; }      /* the song has its line below it, or above */
static u32 eighths_of(int wide)                        /* so many eighths of the dots the iPhone gets for the same place. It draws streets and letters for a certain number of dots: fewer, and they are larger. The processor alone does not take more than there are */
{
  static const u8 IS[SIZES_ALL] = { [SIZE_NORMAL] = 8, [SIZE_LARGE] = 6, [SIZE_SMALL] = 9, [SIZE_MEDIUM] = 7, [SIZE_HUGE] = 5 };
  u32 n = IS[look_is(LOOK_LARGE)];
  return n > 8 && !wide ? 8 : n;
}
static u32 safe_high;                                  /* what the map that is on has of that */
#define FINE_APART L"map-high-apart"
#define FINE_MIDDLE L"map-high-middle"
volatile int fine_middle = -1;                         /* as fine_apart */
volatile int fine_apart = -1;                          /* see fine_ends; -1: not looked yet */
#define APART_20 L"map-apart-20"
#define APART_15 L"map-apart-15"
static int apart_rate(void) { return carplay_marked(APART_15) ? RATE_USUAL : carplay_marked(APART_20) ? RATE_MORE : RATE_MOST; }
static int begun_apart;                                /* the map that is on is small because of it */
static int is_apart(void) { if (fine_apart < 0) fine_apart = carplay_marked(FINE_APART) != 0; return fine_apart; }
static int is_middle(void) { if (fine_middle < 0) fine_middle = carplay_marked(FINE_MIDDLE) != 0; return fine_middle; }
static int quick_may; static u32 quick_off;            /* the chips may draw; since when there are none of our own because of failures, or 0 */
enum { QUICK_AGAIN_MS = 120000 };
static void quick_now(u32 t)                           /* the choice counts at once: the iPhone sends 30 a second either way, and the others are made here */
{
  if (quick_off && t - quick_off >= QUICK_AGAIN_MS) { quick_off = 0; LOG("[map] pictures of our own are tried again"); }
  dim_quick = quick_may && !quick_off && map_rate >= RATE_FULL;
}
static void size_map(void)
{
  int fine = carplay_high == HIGH_ON, middle = is_middle(), may = !no_wide && second_may(), wide = may && !(fine && is_apart() && !look_is(LOOK_FIRST));
  u32 n = eighths_of(wide);
  begun_apart = may && !wide;
  int top = has_line() && look_is(LOOK_TOP), card = design() == DESIGN_CARD;
  player_design = design();
  player_y = card ? top ? PLAYER_CARD_TOP : PLAYER_CARD_Y : top ? PLAYER_TOP : PLAYER_Y;
  u32 w = MAP_W * n / 8, h = MAP_H * n / 8, from_y = card ? top ? BELOW_CARD : CARD_MAP_Y : top ? BELOW_LINE : MAP_Y, all_w = !fine ? FULL_W : middle ? MID_W : HIGH_W, all_h = !fine ? FULL_H : middle ? MID_H : HIGH_H;
  u32 x = wide ? (!fine ? MAP_MIDDLE_X : middle ? MIDDLE_MIDDLE_X : HIGH_MIDDLE_X) - w / 2 : 0, y = wide ? (!fine ? MAP_MIDDLE_Y : middle ? MIDDLE_MIDDLE_Y : HIGH_MIDDLE_Y) - h / 2 : 0;
  u32 seen_h = safe_high = seen_high();
  const u32 area[4] = { x, y, w, h }, safe[4] = { x + MAP_X * n / 8, y + (from_y * n / 8 & ~1u), MAP_SEEN_W * n / 8, seen_h * n / 8 & ~1u }, none[4] = { 0 };
  wishes *to = &want[MAP_TEST];
  memcpy(to->map_area, area, sizeof area); memcpy(to->map_safe, safe, sizeof safe);
  to->map_width = wide ? all_w : w; to->map_height = wide ? all_h : h;
  to->map_wide_mm = wide ? (MAP_WIDE_MM * all_w + w / 2) / w : MAP_WIDE_MM; to->map_high_mm = wide ? (MAP_HIGH_MM * all_h + h / 2) / h : MAP_HIGH_MM;      /* as many dots in a millimetre as before */
  rate_now = wide || map_rate <= RATE_MOST ? map_rate : RATE_USUAL;
  if (begun_apart) rate_now = apart_rate();            /* by the processor, as fast as it can: it goes down by itself, see map_load */
  if (wide && fine && rate_now > RATE_CHIPS) rate_now = RATE_CHIPS;      /* two videos of 960 x 1088 with 60 a second each are all that a chip for 1920 x 1088 with 60 can do at most */
  strikes = 0;      /* not in between: an iPhone hears it when it connects, and one that was told of another number is not taken for ours */
  to->map_fps = !wide && ask_known ? MAP_FPS_KNOWN : (u32)rate_now;
  map_told = (int)to->map_fps; map_now = map_best = map_chips = map_made = 0; quick_may = wide; quick_off = 0; dim_quick = wide && map_rate >= RATE_FULL;      /* with High resolution the iPhone is asked for 30, which is what it sends anyway; those in between are made here all the same */
  LOG("[map] the iPhone is to send %u x %u, %u a second, and to draw in %u,%u %ux%u of it", to->map_width, to->map_height, to->map_fps, x, y, w, h);
  gauge_part(wide ? area : none);
  if (wide) second_begin(area);
}
/* A wireless adapter takes the iPhone's place at the cable, and passes on what the car says. The iPhone gets the map's screen through a Carlinkit 2Air (chefranov/mhi2-au37x-carplay, 25); others end the connection as
 * soon as they hear of a second screen, and come back, again and again (the same, 78). Then CarPlay would never be there. So after some that ended early, without a picture of the map, it is not offered any more */
enum { DROPS_MOST = 3, DROPPED_MS = 25000 };
static struct { u32 sessions, since; int running, drops; } link;
static struct { u32 dark_since, from; int well, seen; } finer;      /* see fine_ends. from: how many connections there had been when it began */
static void fine_anew(void) { memset(&finer, 0, sizeof finer); }
static void map_begin(void)
{
  fine_anew();
  memset(&map, 0, sizeof map); memset(&pause, 0, sizeof pause); memset(&link, 0, sizeof link); link.running = was.session != 0; link.sessions = was.sessions; link.since = GetTickCount() - DROPPED_MS;
  look_told = 0;
  keep_begin(&keeps); proven = 0;
  map.streams = was.came; map.at = was.put;            /* an earlier test may have had some already */
  if (there && mode == MAP_TEST && was.came != was.ended) { map.no_settings = 1; want_whole(GetTickCount()); }      /* its stream is still there, and its settings came at its beginning only */
  map_pictures = 0;
}
static int from_ring(u32 at, void *to, u32 n)          /* it goes round */
{
  u32 from = at & (INSIDE_RING - 1), one = INSIDE_RING - from < n ? INSIDE_RING - from : n;
  if (car.peek(map.ring + from, to, one) && (one == n || car.peek(map.ring, (u8 *)to + one, n - one))) return 1;
  if (!map.unread++) LOGE("[map] the pictures in DiPO.exe cannot be read, %u bytes at %x, error %u", n, map.ring + from, GetLastError());      /* once: it is tried again at each look */
  return 0;
}
static int still_there(u32 at)                         /* what is at this place has not been written over while it was read */
{
  u32 writing = 0;
  return car.peek(there + (u32)offsetof(inside, writing), &writing, sizeof writing) && writing - at <= INSIDE_RING;
}
static int is_whole(u32 at, u32 n)                     /* a picture that needs no earlier one. It is made of units, each with its length in front, and then its kind */
{
  enum { LENGTH = 4, KIND = 31, WHOLE = 5, MOST_UNITS = 8 };
  u8 b[LENGTH + 1];
  for (u32 i = 0, o = 0; i < MOST_UNITS && o + sizeof b <= n && from_ring(at + o, b, sizeof b); i++) {
    if ((b[LENGTH] & KIND) == WHOLE) return 1;
    u32 length = (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3];
    if (length > n) return 0;
    o += LENGTH + length;
  }
  return 0;
}
static void take_one(u32 at, u32 n, int is_settings, u32 t)      /* and on with it to gauge.c */
{
  u8 *to = n ? gauge_room(n) : 0;
  int is = to && from_ring(at, to, n) && still_there(at);
  if (is) gauge_put(n, is_settings);
  if (is_settings) { if (is) log_bytes("[map] settings", to, n); else map.no_settings = 1; return; }      /* our code in DiPO.exe has kept them */
  if (!is) { gauge_lost(); map.lost++; }
  int key = is_whole(at, n);
  if (!map.pictures++) { map.first_at = map.said_at = t | 1; LOG("[map] THE FIRST PICTURE OF THE IPHONE'S MAP: %u bytes, %s", n, key ? "a whole one" : "not a whole one"); }
  map.keys += (u32)key; map.bytes += n;
  if (n > map.largest) map.largest = n;
}
static int kept_settings(void)                         /* 1: gauge.c has them */
{
  u32 n = 0, after = 0;
  if (!car.peek(there + (u32)offsetof(inside, settings_bytes), &n, sizeof n) || !n || n > INSIDE_SETTINGS) return 0;
  u8 *to = gauge_room(n);
  if (!to || !car.peek(there + (u32)offsetof(inside, settings), to, n) || !car.peek(there + (u32)offsetof(inside, settings_bytes), &after, sizeof after) || after != n) return 0;      /* new ones were just being written */
  gauge_put(n, 1);
  return 1;
}
static void read_map(const inside *n, u32 t)
{
  enum { PICTURE = 0, SETTINGS = 1, HEAD = 8 };
  if (n->came != map.streams) {                        /* a new stream */
    map.streams = n->came; map.at = n->start;
    LOG("[map] a stream from the iPhone has begun, number %u", n->came);
    gauge_stream();
    map.no_settings = 0;                               /* they come first in it */
  }
  if (map.no_settings && kept_settings()) map.no_settings = 0;
  for (int i = 0; i < MAP_EACH && map.streams && map.at != n->put; i++) {
    u32 head[2] = { 0, 0 };
    if (!from_ring(map.at, head, HEAD)) return;
    if (!still_there(map.at) || head[0] > INSIDE_ROOM || head[1] > SETTINGS) {      /* we were too slow: on with the next one */
      map.lost++; map.at = n->put;
      gauge_lost();
      map.no_settings = 1;                             /* they may have been among it */
      return;
    }
    take_one(map.at + HEAD, head[0], head[1] == SETTINGS, t);
    map.at += HEAD + ((head[0] + 3) & ~3u);
  }
  map_pictures = (int)map.pictures;
}
static void log_map(u32 t, const char *what)
{
  LOG("[map] %s: %u pictures, %u of them whole, %u kB, the largest %u; %u since the last line; not read in time %u times", what, map.pictures, map.keys, map.bytes >> 10, map.largest, map.pictures - map.said, map.lost);
  map.said = map.pictures; map.said_at = t | 1;
}
#define CARD "/instructioncard"
#define ONLY_MAP "/map?"
enum { BRIDGE_MS = 700 };
static const char BRIDGE[] = "maps:/car/instrumentcluster" ONLY_MAP "showETA=yes";
static int has_text(const char *in, const char *what) { for (; *in; in++) { int k = 0; while (what[k] && in[k] == what[k]) k++; if (!what[k]) return 1; } return 0; }
static int tell_show(void) { return tell_ours((u32)offsetof(inside, show_wanted), 1, "that the map is to be drawn"); }
static void tell_look(const inside *n, int streams)    /* what the owner wants to see on the map: the address goes to where nobody reads, and then that one counts. An iPhone that connects later hears it first of all */
{
  u32 changes = look_changes() + 1, now = n->url_now % URLS, at = there + (u32)offsetof(inside, map_url);
  char wanted_one[URL_BYTES] = { 0 }, is[URL_BYTES];
  if (look_told == changes || n->show_wanted) return;
  look_text(wanted_one, sizeof wanted_one);
  if (!car.peek(at + now * URL_BYTES, is, sizeof is)) return;
  /* From the next turn alone the iPhone did not go back to the map with the next turn (in a car, 29 December 2026). From the map alone others do that all the time (mib2q-carplay-rgi). So the map alone comes in between */
  static u32 bridge_at;
  u32 t = GetTickCount();
  int bridge = 0;
  is[sizeof is - 1] = 0;
  if (has_text(is, CARD) && !has_text(wanted_one, CARD) && !has_text(wanted_one, ONLY_MAP) && streams && !pause.on) { memset(wanted_one, 0, sizeof wanted_one); memcpy(wanted_one, BRIDGE, sizeof BRIDGE); bridge = 1; }
  else if (bridge_at && since(bridge_at, t) < BRIDGE_MS) return;
  if (memcmp(is, wanted_one, sizeof is)) {
    u32 other = (now + 1) % URLS;
    if (!car.poke(at + other * URL_BYTES, wanted_one, sizeof wanted_one) || !tell_ours((u32)offsetof(inside, url_now), other, "what is to be on the map")) return;
    LOG("[map] the iPhone is to show %s", wanted_one);
    if (streams && !pause.on && !tell_show()) return;
    if (bridge) { bridge_at = t | 1; return; }         /* the wanted one comes next */
    bridge_at = 0;
    if (streams && !pause.on && (!map.whole_at || since(map.whole_at, t) >= WHOLE_AGAIN_MS)) want_whole(t);      /* DiPlay does it with each change of what is shown */
  }
  look_told = changes;
}
static void pause_map(const inside *n, int streams, u32 t)      /* while the car does not show its map, nobody sees ours: the iPhone need not draw it, and the processor not decode it. The stream stays (DiPlay, in a BYD) */
{
  if (!streams) {
    if (pause.on && n->session) { LOG("[map] the iPhone has ended its map in the pause: there will be no other pause"); pause.never = 1; }
    pause.on = pause.asks = 0; pause.hidden_at = pause.back_at = 0;
    return;
  }
  if (!gauge_hidden) pause.hidden_at = 0; else if (!pause.hidden_at) pause.hidden_at = t | 1;
  if (pause.back_at && map.pictures != pause.pictures) { LOG("[map] the first picture after the pause, after %d ms", since(pause.back_at, t)); pause.back_at = 0; pause.asks = 0; }
  if (pause.back_at && since(pause.back_at, t) >= BACK_WITHIN_MS) pause.asks = 1;
  if (n->show_wanted || n->hide_wanted) return;        /* one after the other */
  if (!pause.on && !pause.never && pause.hidden_at && since(pause.hidden_at, t) >= HIDDEN_MS && map.pictures) {
    if (!tell_ours((u32)offsetof(inside, hide_wanted), 1, "that nobody sees the map")) return;
    LOG("[map] the car does not show its map: the iPhone is told to stop drawing its own");
    pause.on = 1; pause.back_at = 0; pause.asks = 0;
  } else if (pause.on && !pause.hidden_at) {
    if (!tell_show()) return;
    LOG("[map] the car shows its map again: the iPhone is told to go on");
    pause.on = 0; pause.back_at = t | 1; pause.pictures = map.pictures;
    gauge_expect();
  }
}
static void go_on_drawing(void) { if (pause.on && tell_show()) pause.on = 0; }      /* the next test finds the stream as it was */
/* The map has ended by itself. With "Keep driver display on" only gauge.c stops, for a while: what the iPhone was told, and our code in DiPO.exe, stay as they are. If the car's own
 * map is not back, the display is left alone for good */
static void map_failed(int why, u32 t)
{
  if (!map_keeps || why == GAUGE_LEFT || gauge_state == GAUGE_LEFT || keep_failed(&keeps, why == GAUGE_NO_PLACE ? KEEP_NO_PLACE : KEEP_PLAIN, t) == KEEP_ENDS) { leave(gauge_state == GAUGE_LEFT ? GAUGE_LEFT : why, t); return; }
  LOG("[keep] the map has ended (%d); it is tried again in %u ms. %d in a row, %d in all", why, keeps.pause, keeps.row, keeps.all);
  risk(0); proven = 0;
  if (keeps.row >= 2 && dim_quick) { dim_quick = 0; quick_off = (t - 1) | 1; LOG("[map] without a third picture and without ones of our own from now on: it may be those"); }
  gauge_end(); go_on_drawing();
  pause.hidden_at = pause.back_at = 0; pause.asks = 0;
}
static void map_waits(const inside *n, int offered, u32 t)      /* nothing is read meanwhile. Afterwards all is as for a test that begins while the iPhone's stream is there: map_begin */
{
  map.streams = n->came; map.at = n->put; map.no_settings = offered && n->came != n->ended;
  if (gauge_state == GAUGE_LEFT) { leave(GAUGE_LEFT, t); return; }
  map_state = offered ? MAP_COMES : RESIZE_WAITS;
  if (!keep_due(&keeps, t)) return;
  if (!gauge_begin()) { leave(GAUGE_NO_DECODER, t); return; }
  LOG("[keep] the map is tried again");
  map.first_at = t | 1;                                /* it has all its time once more */
  if (map.no_settings && (!map.whole_at || since(map.whole_at, t) >= WHOLE_AGAIN_MS)) want_whole(t);
}
static int is_wide(void) { return want[MAP_TEST].map_width > MAP_W; }
static int fits_high(void) { return !is_wide() || want[MAP_TEST].map_width == (is_middle() ? MID_W : HIGH_W); }
static int other_size(void) { return is_wide() ? !fits_high() != (carplay_high != HIGH_ON) : begun_apart && carplay_high != HIGH_ON; }      /* High resolution was turned on, turned off or given up meanwhile: the decoder has one stream for both, so the two have to be of one size. Until 0.7.0 turning it on was forgotten here, and the map was lost */
int map_wide(void) { return phase == ON && mode == MAP_TEST ? is_wide() : wanted == MAP_TEST && !no_wide && !(carplay_high == HIGH_ON && is_apart() && !look_is(LOOK_FIRST)); }
int map_middle(void) { return map_wide() && is_middle(); }
static volatile int piles;
void map_piles_up(void) { piles = 1; }
static int dropped(const inside *n, u32 t)             /* 1: that was one too many, and the test is over */
{
  int runs = n->session != 0;
  if (map.pictures) link.drops = 0;
  if (runs && (!link.running || n->sessions != link.sessions)) {
    if (link.running && since(link.since, t) < DROPPED_MS && !map.pictures) link.drops++;      /* the next one is there already */
    link.since = t; link.sessions = n->sessions;
  } else if (!runs && link.running && n->maps_offered && !map.pictures && since(link.since, t) < DROPPED_MS) {
    link.drops++;
    LOG("[map] the connection has ended %d ms after the map was offered, and no picture of it came: %d in a row", since(link.since, t), link.drops);
  }
  link.running = runs;
  if (link.drops < DROPS_MOST) return 0;
  LOGE("[map] the connection breaks off each time that the map is offered. Some wireless adapters do so: CarPlay goes on without the map");
  link.drops = 0; map_refused = 1;
  leave(MAP_NONE, t);
  return 1;
}
static void show_map(const inside *n, int offered, u32 t)      /* what gauge.c says to it, and what it needs */
{
  if (!offered || n->came == n->ended) gauge_rest();   /* the iPhone is gone, or has ended its map */
  else if ((gauge_needs_whole || pause.asks) && !pause.on && (gauge_ask_now || !map.whole_at || since(map.whole_at, t) >= WHOLE_AGAIN_MS)) want_whole(t);
  if (map.pictures && !gauge_shown && since(map.first_at, t) >= MAP_COMES_MS && gauge_state >= 0) { LOGE("[map] a minute of pictures, and none could be shown"); map_failed(GAUGE_NO_DECODER, t); }
  else if (gauge_state < 0) map_failed(gauge_state, t);
}
/* The map was lost with High resolution in a car, with 0.7.0 and with 0.9.0 (29 December 2026), each time with both videos in the one decoder. Why is not known. So a smaller size is next, 880 x 1008, see carplay.c; and there is another way beside it: the unit's chips have CarPlay's finer
 * picture for themselves, as without a map, and the processor draws the small one, as it did in that car before 0.4.0. FINE_APART says that this unit needs it, until a speed is chosen anew. If that brings no map either, the finer picture is given up */
enum { FINE_MS = 25000, FINE_APART_MS = 40000 };
static int fine_ends(int offered, u32 t)               /* 1: something was given up just now */
{
  const char *why = 0;
  int both = is_wide();
  if (carplay_high != HIGH_ON || !fits_high()) { fine_anew(); piles = 0; return 0; }
  if (!finer.seen) { finer.seen = 1; finer.from = was.sessions; }
  int never = both && !second_may();
  if (never) why = "the unit's decoder does not take both videos";
  else if (piles) { piles = 0; if (both) why = "both are too much for the decoder"; }
  if (why) ;
  else if (was.sessions != finer.from && gauge_state == GAUGE_SHOWS && !pause.on) { finer.well = 1; finer.dark_since = 0; }      /* only what a connection shows that began with High resolution: one from before says nothing (tests/soak_test.c) */
  else if (finer.well || was.sessions == finer.from || !offered || !map.shown_at || pause.on || gauge_hidden || carplay_live != LIVE_YES) finer.dark_since = 0;
  else if (!finer.dark_since) finer.dark_since = t | 1;
  else if (since(finer.dark_since, t) >= (both ? FINE_MS : FINE_APART_MS)) why = "CarPlay is there, and the driver map does not come beside it";
  if (!why) return 0;
  LOGE("[map] High resolution, %s: %s. The map: offered %u times, asked for %u times, came %u, ended %u; %u pictures, gauge %d, chips %d", both ? "both in one decoder" : "the map by the processor", why, was.maps_offered, was.asked, was.came, was.ended, map.pictures, gauge_state, second_state());
  fine_anew();
  if (both && look_is(LOOK_FIRST) && (never || is_middle())) { LOG("[map] the driver map comes first: High resolution goes"); carplay_high_no_map(why); }
  else if (both) { int middle = !never && !is_middle(); fine_middle = middle; carplay_mark(FINE_MIDDLE, middle); fine_apart = !middle; carplay_mark(FINE_APART, !middle); LOG("[map] %s", middle ? "both are to have a size in between now" : "the processor is to draw the map now"); leave(RESIZE_OFF, t); carplay_anew(); }      /* the map is wanted still: it begins anew, in another size, and High resolution stays */
  else carplay_high_no_map(why);
  return 1;
}
static void follow_map(u32 t)
{
  static inside now;
  if (!read_notes(&now)) { if (!told) map_state = RESIZE_WAITS; return; }
  if (!map.ring && !car.peek(there + (u32)offsetof(inside, ring), &map.ring, sizeof map.ring)) return;
  if (memcmp((const u8 *)&now + NOTED, (const u8 *)&was + NOTED, offsetof(inside, settings_bytes) - NOTED))      /* what follows changes with every picture */
    LOG("[map] infos %u, sessions %u, setups %u; the screen offered %u times, picture %u; map asked for %u times, came %u, ended %u, port %u; told %u times, %u answers: %u, for a whole picture %u, for the scale %u, for a pause %u; error %u", now.infos, now.sessions, now.setups,
        now.maps_offered, now.screen_up, now.asked, now.came, now.ended, now.port, now.tells, now.answers, now.answer[TOLD_SHOW], now.answer[TOLD_KEY], now.answer[TOLD_ZOOM], now.answer[TOLD_HIDE], now.error);
  int no_areas = now.resize && now.maps_offered && !now.areas_offered;      /* this session was to have them, and they could not be made: the map goes on without the owner's place for the dock, as a new connection would bring the same (the review of 29 Dec) */
  if (no_areas && !(was.resize && was.maps_offered && !was.areas_offered)) LOGE("[map] the iPhone could not be told where the dock is to be, error %u: the map goes on without it", now.error);
  u32 dock = no_areas ? want[MAP_TEST].dock : now.areas_offered ? now.told_dock : DOCK_BY_IPHONE;
  int knows = now.maps_offered && now.told_width == want[MAP_TEST].map_width && now.told_area == want[MAP_TEST].map_area[2] && now.told_fps == want[MAP_TEST].map_fps && dock == want[MAP_TEST].dock && fingers_fit(&now), offered = now.session && knows;      /* one that was told of another size, of more pictures, or of another place for the dock, has to connect again */
  if (knows && (now.session || now.infos != was.infos)) told = 1;
  see_icon(&now);
  was = now;
  if (fine_ends(offered, t)) return;
  if (dropped(&now, t)) return;
  if (no_picture(t, offered, &now)) return;
  if (keeps.waits) { map_waits(&now, offered, t); return; }
  if (map_keeps && !risky && !proven && offered && now.came != now.ended && (now.came != map.streams || map.at != now.put)) risk(1);      /* pictures wait, and the first one is about to go to the display */
  else if (risky && (!offered || t - risky_since >= RISK_MS)) { proven = offered && gauge_state == GAUGE_SHOWS; risk(0); }      /* the car may be switched off at any time after that */
  if (knows) read_map(&now, t); else map.at = now.put;      /* what still comes in the old size is left alone: the page asks for a new connection just then */
  if (map.pictures && !pause.on && since(map.said_at, t) >= MAP_SAYS_MS) log_map(t, "so far");
  if (!offered) map.shown_at = 0;                      /* unplugged: the next connection has all its time */
  else if (carplay_live == LIVE_YES && !map.shown_at) map.shown_at = t | 1;
  int streams = offered && now.came != now.ended;
  tell_look(&now, streams && map.pictures);
  pause_map(&now, streams, t);
  show_map(&now, offered, t);
  if (phase != ON) return;
  if (keeps.waits) { map_state = MAP_COMES; return; }
  keep_seen(&keeps, gauge_state == GAUGE_SHOWS, t);
  int step = __atomic_exchange_n(&zoom, 0, __ATOMIC_SEQ_CST);
  if (step && map.pictures) tell_ours((u32)offsetof(inside, zoom_wanted), (u32)step, "that the map is to have another scale");
  if (!map.pictures && map.shown_at && since(map.shown_at, t) >= MAP_COMES_MS && (!map_keeps || is_wide())) {
    LOG("[map] CarPlay is on show, and no map has come");
    int again = map_keeps && is_wide();
    if (is_wide()) no_wide = 1; else ask_known = 1;
    leave(MAP_NONE, t);
    if (again) wanted = MAP_TEST;                      /* the next connection hears of the small picture */
    return;
  }
  map_state = !offered ? RESIZE_WAITS : !map.pictures ? MAP_ASKED : gauge_state == GAUGE_SHOWS ? MAP_SHOWS : MAP_COMES;
}

/* Light or dark. The car's own word still comes, at dusk for one, and the iPhone goes by the last one that it hears: so ours is said again and again */
enum { NIGHT_AGAIN_MS = 15000 };
static void say_night(u32 t)
{
  static u32 said_at, to_session;
  u32 wants = (u32)look_is(LOOK_NIGHT);
  int is_new = night_there != wants;
  if (!there || foreign || (is_new && !tell_ours((u32)offsetof(inside, night), wants, "whether it is to be light or dark"))) return;
  night_there = wants;
  if (wants == NIGHT_BY_CAR || !was.session || !was.screen_up) return;
  if (!is_new && to_session == was.sessions && since(said_at, t) < NIGHT_AGAIN_MS) return;
  if (is_new || to_session != was.sessions) LOG("[night] the iPhone hears that it is %s, for CarPlay and the driver display", wants == NIGHT_DARK ? "dark" : "light");
  if (tell_ours((u32)offsetof(inside, night_wanted), 1, "that the iPhone is to hear of it")) { said_at = t; to_session = was.sessions; }
}
void resize_look(const resize_car *c)
{
  u32 t = GetTickCount();
  car = *c;
  if (!checked) {
    outside o = windows();
    checked = 1;
    there = find30(&o, car.library);
    foreign = there && !same30(&o, car.library, there);
    if (there) { LOGE("[resize] an earlier run has left its code in use, at %x%s: it is taken out", there, foreign ? ", of another version" : ""); leave(RESIZE_OFF, t); }
  }
  if (alone_since && (int)(t - alone_since) >= alone_least && (car.library || t - alone_since >= ALONE_MS)) { alone_since = 0; alone_least = 0; }
  if (phase == OFF && wanted && !alone_since) begin(t);
  if (phase == ON && mode == MAP_TEST && wanted == mode && other_size()) { LOG("[map] CarPlay's picture is of another size now: the map begins anew with it"); leave(RESIZE_OFF, t); }      /* it is wanted still, so it begins again at once */
  if (phase == ON && mode == MAP_TEST && wanted == mode && !other_size() && (safe_high != seen_high() || player_design != design())) { LOG("[map] the song's line comes or goes, or looks another way: the map begins anew, and an iPhone hears at its next connection what is free"); leave(RESIZE_OFF, t); }      /* until 0.7.0 only a map that was turned on later knew of it, and the line lay over the arrival time */
  if (phase == ON && wanted != mode) {
    if (mode == MAP_TEST && map.pictures) log_map(t, "at the end");
    leave(mode == MAP_TEST && gauge_shown ? MAP_DONE : mode == BUTTON_TEST && shown ? RESIZE_DONE : RESIZE_OFF, t);
  }
  if (phase == ON) put_in_place(t);
  if (phase == ON) (mode == MAP_TEST ? follow_map : mode == PINCH_MODE ? follow_pinch : follow)(t);
  if (phase == ON) say_night(t);
  if (phase == LEAVING) leaving(t);
  looked_at = t;
}
void resize_glance(u32 pictures, u32 keys)
{
  u32 t = GetTickCount();
  if (phase != ON || !has_sizes() || !flow.session || (!flow.waits_since && (!flow.changed_at || since(flow.changed_at, t) >= CLOSE_MS))) return;
  car.pictures = pictures; car.keys = keys;
  see_library(flow.session, t);
}
int resize_stuck(void) { int is = begin_anew && phase == ON; begin_anew = 0; return is; }
int resize_quick(void) { return wanted || phase != OFF; }
int resize_placed(void) { return phase == OFF ? !wanted : phase == LEAVING ? wanted != MAP_TEST : placed && !(mode == MAP_TEST && other_size()); }
int resize_due(void) { return !checked || resize_quick(); }
void resize_gone(void)
{
  risk(0);
  if (phase == OFF && wanted) mode = wanted;           /* tapped for, and not begun yet */
  if (resize_quick()) { LOG("[resize] DiPO.exe has ended, and our code with it"); say(RESIZE_CAR_ENDED); }
  gauge_end(); second_end();
  if (look_is(LOOK_FINGERS)) look_choose(LOOK_FINGERS, 0);
  /* "Keep driver map on": the unit starts its CarPlay program anew, and the map goes on with that one. Not again and again, as it may be the map that ends it */
  enum { ANEW_MOST = 2, ANEW_MS = 6000 };
  int goes_on = map_keeps && wanted == MAP_TEST && ended < ANEW_MOST;
  if (goes_on) { ended++; alone_least = ANEW_MS; alone_since = GetTickCount() | 1; LOG("[keep] the map goes on when it is there again, %d of %d", ended, ANEW_MOST); }
  resize_both = 0; phase = OFF; wanted = goes_on ? MAP_TEST : NO_TEST; checked = 0; placed = 0; tile_area = NO_AREA; pinch = 0;                /* `there` is looked for anew in the next one */
}
void resize_end(void)
{
  wanted = NO_TEST;
  for (u32 t = GetTickCount(); phase != OFF && GetTickCount() - t < END_MS; Sleep(END_LOOK_MS)) { resize_car same = car; resize_look(&same); }
}

/* ---- from the page, on its thread ---- */
void resize_turn(int which)
{
  LOG("[resize] the button: %s", which == RESIZE_BY_BUTTON ? "on, with the iPhone's own button for the size" : which ? "on" : "off");
  wanted = which == RESIZE_BY_BUTTON ? BUTTON_TEST : which ? SIZE_TEST : without_it();
}
void map_turn(int on) { map_refused = 0; LOG("[map] the button: %s", on ? "on" : "off"); alone_since = 0; wanted = on ? MAP_TEST : without_it(); }
void map_zoom(int in) { zoom = in ? ZOOM_IN : ZOOM_OUT; }
static void rate_is(int rate) { map_rate = rate_known(rate); if (look_is(LOOK_SMOOTH) != (map_rate >= RATE_CHIPS)) look_choose(LOOK_SMOOTH, map_rate >= RATE_CHIPS); }      /* those are for the unit's video chips */
static void keep_rate(int rate)
{
  rate_is(rate);
  carplay_mark(RATE_20, map_rate == RATE_MORE); carplay_mark(RATE_25, map_rate == RATE_MOST); carplay_mark(RATE_30, map_rate == RATE_CHIPS); carplay_mark(RATE_60, map_rate == RATE_FULL);
}
void map_choose_rate(int rate) { ask_known = no_wide = 0; fine_apart = fine_middle = 0; carplay_mark(FINE_APART, 0); carplay_mark(FINE_MIDDLE, 0); carplay_mark(APART_20, 0); carplay_mark(APART_15, 0); keep_rate(rate); quick_off = 0; quick_now(GetTickCount()); LOG("[map] chosen: %d pictures a second, from the next time that the map is turned on", map_rate); }
void map_large(int size) { second_no_size = 0; carplay_mark(LARGE_ON, size == SIZE_LARGE); look_choose(LOOK_LARGE, size); }
void map_live(const rate_look *l)
{
  if (second_no_size) { second_no_size = 0; if (look_is(LOOK_LARGE)) { map_large(SIZE_NORMAL); choices_save(); LOG("[map] letters of the usual size, from the next connection on"); } }
  quick_now(GetTickCount());
  if (l->ms < RATE_LOOK_MS) return;                    /* too short to say anything */
  map_now = (int)((l->shown * 1000 + l->ms / 2) / l->ms);
  map_chips = l->chips;
  map_made = (int)((l->made * 1000 + l->ms / 2) / l->ms);
  if (map_now > map_best) map_best = map_now;
  if (l->chips) { static int is; if (map_now > chips_best) chips_best = map_now; chips_last = map_now; if (map_made > chips_made) chips_made = map_made; chips_solid = dim_passes(); chips_ms = dim_solid_ms(); if (is != chips_solid) { is = chips_solid; LOG("[map] by the chips: the fourth bytes: %d", is); } }
}
void map_load(const rate_look *l)                      /* on gauge.c's thread */
{
  if (begun_apart) {                                   /* with High resolution, by the processor: this has a speed of its own */
    if (rate_now != apart_rate() || rate_now == RATE_USUAL || !rate_too_many(&strikes, rate_now, l)) return;
    LOGE("[map] %d pictures a second beside High resolution were too many (%u came, %u shown, %u not drawn, late %u times): %d from the next time", rate_now, l->came, l->shown, l->passed, l->late, rate_below(rate_now));
    carplay_mark(rate_now == RATE_MOST ? APART_20 : APART_15, 1);
    return;
  }
  if (quick_may && !l->chips && second_gone()) return;      /* the iPhone sends the large picture for the chips, and they do not draw: then the processor is slow until the next connection, whatever the speed is. That says nothing
                                                        * about the owner's choice. Until 0.22.1 it went down from 60 to 30 for good (seen in a car, 2 January 2027) */
  if (rate_now == RATE_USUAL || map_rate != rate_now || !rate_too_many(&strikes, rate_now, l)) return;
  if (rate_now == RATE_FULL && l->chips && !quick_off) {      /* the iPhone sends no more with 60 than with 30. So only what is made here stops, and only for a while: until 0.14.0 the choice itself was changed, for good */
    quick_off = (GetTickCount() - 1) | 1; dim_quick = 0;
    LOGE("[map] the chips do not keep up (%u came, %u shown, late %u times, %u of %u ms waited for CarPlay): no pictures of our own for %d s", l->came, l->shown, l->late, l->yields, l->ms, QUICK_AGAIN_MS / 1000);
    return;
  }
  keep_rate(rate_below(rate_now));
  LOGE("[map] %d pictures a second were too many for this unit (%u came, %u shown%s, %u not drawn, late %u times, %u of %u ms waited for CarPlay): %d from the next time", rate_now, l->came, l->shown, l->chips ? " by the chips" : "", l->passed, l->late, l->yields, l->ms, map_rate);
}
void map_keep(int on)                                  /* the switch */
{
  LOG("[keep] the switch: %s", on ? "on" : "off");
  map_keeps = on != 0;
  carplay_mark(KEEP_ON, map_keeps);
  if (on) map_refused = 0;
  if (on && !wanted) wanted = MAP_TEST;
}
void map_first(int careful)                            /* once, before carplay.c's thread is there */
{
  int once = carplay_marked(KEEP_TRY), died = once && carplay_marked(KEEP_TRY_2);
  if (once && !died) { LOG("[keep] the last run ended soon after the map had begun: once more"); if (!carplay_mark(KEEP_TRY_2, 1)) died = 1; }
  resize_fills = !carplay_marked(NO_FILL);
  rate_is(carplay_marked(RATE_60) ? RATE_FULL : carplay_marked(RATE_30) ? RATE_CHIPS : carplay_marked(RATE_25) ? RATE_MOST : carplay_marked(RATE_20) ? RATE_MORE : RATE_USUAL);
  if (carplay_marked(LARGE_ON) && !look_is(LOOK_LARGE)) look_choose(LOOK_LARGE, SIZE_LARGE);      /* chosen before 0.19.0 */
  if (died && map_rate != RATE_USUAL) { LOGE("[map] and back to %d pictures a second", RATE_USUAL); keep_rate(RATE_USUAL); }
  map_keeps = carplay_marked(KEEP_ON);
  if (once) carplay_mark(KEEP_TRY, 0);
  if (died) carplay_mark(KEEP_TRY_2, 0);
  if (!map_keeps) return;
  if (died || careful) { LOGE("[keep] the last run ended soon after %s, so the map does not begin by itself this time", died ? "the map had begun" : "its start"); return; }
  LOG("[keep] the map begins with the app");
  alone_since = GetTickCount() | 1;
  wanted = MAP_TEST;
}
void pinch_turn(int on)
{
  int from = on ? NO_TEST : PINCH_MODE;                /* with the map or the tile on it counts from the next time that one of them is turned on */
  look_choose(LOOK_FINGERS, on);
  __atomic_compare_exchange_n(&wanted, &from, on ? PINCH_MODE : NO_TEST, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
}
int pinch_on(void) { return look_is(LOOK_FINGERS); }
int pinch_told(void) { return pinch && phase == ON; }
void pinch_second(int down, int x, int y)
{
  u32 word = (down ? SECOND_DOWN : 0) | ((u32)y & SECOND_PART) << SECOND_Y | ((u32)x & SECOND_PART), at = there;
  if (at && pinch_told() && !car.poke(at + (u32)offsetof(inside, second), &word, sizeof word)) LOGE("[touch] the second finger does not get into DiPO.exe, error %u", GetLastError());
}
void tile_turn(int on) { LOG("[tile] the button: %s", on ? "on" : "off"); wanted = on ? TILE_MODE : without_it(); }
int tile_on(void) { return wanted == TILE_MODE; }
void tile_goes(int in_tile)
{
  LOG("[tile] the app is %s now", in_tile ? "in the tile" : "in full view");
  tile_place = in_tile ? AREA_SMALL : AREA_FULL;
  __atomic_store_n(&tile_anew, 1, __ATOMIC_SEQ_CST);
}
int tile_fits(int in_tile)                             /* in full view also a picture of which nobody knows: as without all this */
{
  int is = tile_area;
  return in_tile ? tile_on() && is == AREA_SMALL : !tile_on() || is == AREA_FULL || is == NO_AREA;
}
void resize_to(int small) { wish = small ? AREA_SMALL : AREA_FULL; }
int resize_covers(int x, int y)
{
  int is = resize_state, sizes = is >= RESIZE_WAITS && is < RESIZE_DONE, button = sizes && wanted == BUTTON_TEST;      /* the map test has nothing there that takes a finger */
  if (button) return is == RESIZE_SMALL && y >= SMALL_H;      /* the page has all of what is free then, and nothing over the picture: it could not be seen there (in the car, 28 December 2026) */
  return sizes && wanted != TILE_MODE && x >= KEYS_X && x < STOP_END && y >= KEYS_Y && y < KEYS_END;
}
int resize_patient(void) { return phase == ON && tapped_at && (int)(GetTickCount() - tapped_at) < NEW_STREAM_MS; }
volatile int resize_fills = 1;
void resize_fill(int on) { LOG("[resize] the space below a small CarPlay: %s", on ? "ours" : "left black"); resize_fills = on != 0; carplay_mark(NO_FILL, !on); }
int resize_top(int w, int h) { return resize_both && w == FULL_W && h < FULL_H; }
void resize_seen(int yes) { LOG("[resize] the owner %s %s", yes ? "HAS SEEN" : "has NOT seen", mode == BUTTON_TEST ? "the iPhone's button for the size" : "CarPlay become small and large again"); }
void map_seen(int yes) { LOG("[map] the owner %s the iPhone's map between the gauges", yes ? "HAS SEEN" : "has NOT seen"); }
int map_says(void) { return gauge_state == GAUGE_LEFT ? GAUGE_LEFT : map_state; }
