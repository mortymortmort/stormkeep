/* second.c - the iPhone's map between the gauges by the unit's own chips: the decoder that has CarPlay's picture (graph30.c puts both videos into it in turns) and the scaler (scaler.c), which draws the part
 * that counts straight to the driver display's memory. The processor then has next to nothing to do with it.
 *
 * Whether that works in this car is not taken for granted, and nobody has to look for it. At first gauge.c goes on as ever: the processor decodes and draws. Beside that the chips get the same pictures, and
 * one in EACH is drawn by them, too, where nobody sees it, and compared with ours. After RIGHT_MOST of them were right, the processor stops. So there is no gap, and nothing wrong is ever on the display.
 *
 * The way back: if the chips draw something else, or refuse, that is noted on the disk (REFUSED, for this version of the app), the processor goes on, and from its next connection on the iPhone is told of the
 * small map again. If the decoder has let go of the video (CarPlay was closed, the camera came), the processor goes on with the next whole picture, and the chips are tried again as soon as they are there. If the
 * app or the unit dies while this is new, TRIED stays on the disk: after two such starts it counts as refused, too (after one it may have been the ignition). */
#include "second.h"
#include "graph30.h"
#include "scaler.h"
#include "between.h"
#include "player.h"

static int fine;                                       /* High resolution: both pictures are larger. What this unit does with one size says nothing about the other */
#define REFUSED (fine ? L"two-fine-no-" APP_VERSION : L"two-no-" APP_VERSION)
#define PROVEN (fine ? L"two-fine-ok-" APP_VERSION : L"two-ok-" APP_VERSION)
#define TRIED L"two-try"
#define TRIED_AGAIN L"two-try-2"
enum { EACH = 8, RIGHT_MOST = 5, RIGHT_AGAIN = 2 };    /* one picture in so many is compared; so many have to be right: at first, and once it has been so in this version */
enum { WRONG_MOST = 2, FAILS_MOST = 5, MISSING_MOST = 25, UNDRAWN_MOST = 45 };      /* pictures one after the other: that are wrong, for each order of the bytes; that the scaler refuses; that do not come out in time; that went in without one being drawn */
enum { LIVELY_LEAST = 20, COLOURED_LEAST = 3, WRONG_OF_100 = 5, LIVELY_OF_100 = 20, HUNDRED = 100 };      /* squares, see dim_live_try(): with less in it a picture says nothing; more than so many of all, or of those kinds, and it is wrong */
enum { COMES_MS = 150, LOOK_MS = 2, DULL_SAID = 25 };  /* so long a picture may take through the decoder; how often the log says that a picture had too little in it */
enum { TRIAL_MS = 20000, SCALER_PRIORITY = 249 };      /* after so long without trouble a start is not a trial any more. The scaler's guard is held for a moment, for which the renderer waits: so nobody comes in between */
enum { TIMES = 64 };
static const u32 ORDERS[] = { 0xC, 0xF };              /* of the bytes: the renderer's own for the screen (Mjolnir saw it in this car), and the other one that would make sense */

static volatile int wanted, refused, trial, looked;    /* trial: a mark is on the disk */
static volatile u32 trial_since;
enum { SIZES_MS = 60000 };
static volatile int opened_for = -1, blamed;           /* the size that the decoder was opened for last; 1: it had refused two videos before this size was asked for */
static u32 sizes_since;
static u32 cut[4];
enum { WRONGS_MOST = 3 };
static struct { int state, proofs, wrongs, lean, takes, slows; bet_move at; u32 made, slow_at; } own;      /* state: 0 not looked yet, 1 may, -1 not in this version, -2 not in this run; at: how far the last picture was moved */
static HANDLE tell;
static struct {
  int state, feeding, solid, proven;
  unsigned run, number, seen, check_at;                /* number: of the last picture that went in; seen: of the last one that was drawn */
  u32 order, right, wrong, fails, missing, dull, since, undrawn;
  struct { u32 number, came; } came[TIMES];
} is;
static struct { u32 drawn, ms, most, not_now, replaced, given, made, look, looks; } sum;

static int is_there(const wchar_t *name) { wchar_t path[300]; wsprintfW(path, L"%s%s", g_data, name); return GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES; }
/* Why the chips do not draw, for the page's report. On the disk, too, as that may have been found in an earlier start. Until 0.22.1 it was in the log only, and a driver's photo of the report did not show it (2 January 2027) */
#define WHY L"two-why.txt"
static char why_is[120], looked_like[120];
static void keep_why(const char *why)
{
  wchar_t path[300]; DWORD put;
  fmt(why_is, sizeof why_is, "%s: %s, %u x %u%s", APP_VERSION, why, cut[2], cut[3], fine ? ", High" : "");
  wsprintfW(path, L"%s%s", g_data, WHY);
  HANDLE h = CreateFileW(path, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
  if (h == INVALID_HANDLE_VALUE) return;
  WriteFile(h, why_is, (DWORD)strlen(why_is), &put, 0); CloseHandle(h);
}
static void read_why(void)
{
  wchar_t path[300]; DWORD got = 0;
  wsprintfW(path, L"%s%s", g_data, WHY);
  HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
  if (h == INVALID_HANDLE_VALUE) return;
  if (!ReadFile(h, why_is, sizeof why_is - 1, &got, 0)) got = 0;
  why_is[got] = 0; CloseHandle(h);
}
int second_report(char *to, int room)
{
  return fmt(to, room, "CHIPS: %s%s | the map %u x %u | compared: %u right, %u wrong; %u did not come | last time off: %s%s%s\n", is.state == SECOND_RUNS ? "DRAW THE MAP" : is.state == SECOND_TRIES ? "being tried" : refused ? "OFF, refused" : wanted ? "off, wanted" : "off",
    is.proven ? ", it has gone well before" : "", cut[2], cut[3], is.right, is.wrong, is.missing, why_is[0] ? why_is : "never", looked_like[0] ? " | " : "", looked_like);
}
int second_gone(void) { return refused; }
static void forget_trial(void)
{
  if (!trial) return;
  trial = 0;
  carplay_mark(TRIED, 0); carplay_mark(TRIED_AGAIN, 0);
}
static void refuse_for(int good, const char *why)
{
  LOGE("[second] the unit's chips do not draw the driver display: %s. The processor does it%s", why, good ? ", also after the next start of this version" : " until the app is opened anew");
  keep_why(why);
  refused = 1; graph30_two = 0; is.state = SECOND_OFF; is.feeding = 0;
  if (good) carplay_mark(REFUSED, 1);
  forget_trial();
}
volatile int second_no_size;
static void refuse(const char *why)                    /* with another size of the letters it may be that size: so that goes first, and says nothing about the usual one */
{
  int sized = cut[2] && cut[2] != GAUGE_W;
  if (sized) { second_no_size = 1; LOGE("[second] with letters of another size; from the next connection on they are of the usual size"); }
  refuse_for(!sized, why);
}
static void look(void)                                 /* once: what earlier starts have left */
{
  int is_fine = carplay_high == HIGH_ON;
  if (looked && (is_fine == fine || wanted)) return;
  if (looked && is_fine != fine) refused = 0;
  blamed = looked && graph30_second_never() != 0;
  if (!looked) read_why();
  looked = 1; fine = is_fine;
  if (is_there(REFUSED)) { refused = 1; LOG("[second] this version has found that the unit's chips do not draw the driver display"); }
  else if (is_there(TRIED_AGAIN)) { trial = 1; refuse("two starts have ended while it was new"); }
  is.proven = !refused && is_there(PROVEN);
}
int second_may(void) { look(); return !refused && look_is(LOOK_SMOOTH); }
static int begin_trial(void)                           /* 0: it cannot be noted, so it is not tried */
{
  if (is.proven || trial) return 1;
  trial_since = GetTickCount();
  if (!carplay_mark(is_there(TRIED) ? TRIED_AGAIN : TRIED, 1)) return 0;
  return trial = 1;
}
void second_begin(const u32 part[4])
{
  look();
  memcpy(cut, part, sizeof cut);
  wanted = !refused; graph30_two = wanted;
  between_anew(); own.at = (bet_move){ 0, 0, 0 };
}
void second_end(void) { wanted = 0; graph30_two = 0; }
void second_opens(void) { opened_for = -1; sizes_since = 0; if (graph30_two && !begin_trial()) graph30_two = 0; }
void second_opened(int well) { if (well) opened_for = fine; }      /* not before: while the decoder is being opened it still says what it said of the last size */
void second_closed(void) { forget_trial(); }

int second_proven(void) { return is.proven; }
int second_state(void) { return is.state; }
void second_here(void *event) { tell = event; }
void second_missed(void) { is.feeding = 0; }
void second_lost(void)
{
  if (is.state == SECOND_RUNS) LOG("[second] the processor draws the driver display again");
  is.state = SECOND_OFF; is.feeding = 0; is.right = 0;
}
static unsigned run_now(void) { return wanted && !refused ? graph30_second_run() : 0; }
int second_alive(void) { return is.feeding && run_now() == is.run; }
int second_closed_for_all(void) { return !graph30_second_run(); }
int second_wants_whole(void) { return !is.feeding && run_now() != 0; }
unsigned second_give(const u8 *sets, u32 nsets, const u8 *p, u32 n, int is_whole, u32 came)
{
  /* While High resolution is turned on or off, CarPlay's picture has the new size already and the map the old one, or the other way round. Until 0.17.0 that counted as a decoder that does not take two videos, for this version for
   * good, and High resolution or the map was given up. Now it has time until the iPhone has connected again. And what the decoder said of the last size says nothing about this one. As in Stormbreaker 0.3.1 */
  int never = wanted && !refused && opened_for == fine ? graph30_second_never() : 0;
  if (never != TWO_SIZES) sizes_since = 0; else if (!sizes_since) { sizes_since = (GetTickCount() - 1) | 1; LOG("[second] CarPlay's picture and the map have not the same size: until the iPhone has connected again"); }
  if (never == TWO_SIZES && GetTickCount() - sizes_since > SIZES_MS) refuse_for(0, "CarPlay's picture goes on having another size than the map");
  else if (never && never != TWO_SIZES) refuse_for(!is.proven && !blamed, "the decoder does not take two videos");      /* it has gone well before, or it was about the other size: then only until the next start */
  unsigned run = run_now();
  if (run != is.run) { is.run = run; is.feeding = 0; is.missing = 0; }
  if (!run || (!is.feeding && !is_whole)) return 0;
  if (!is.feeding) {
    is.undrawn = 0; between_anew(); own.at = (bet_move){ 0, 0, 0 };
    if (!begin_trial()) { refuse("the disk does not take the mark for it"); return 0; }
    graph30_second_tell(tell);
    is.check_at = is.number + 1;
    if (is.state == SECOND_OFF) { is.state = SECOND_TRIES; LOG("[second] the unit's decoder gets the driver display's video, from picture %u on", is.number + 1); }
  }
  if (!++is.number) is.number = 1;
  is.came[is.number % TIMES].number = is.number; is.came[is.number % TIMES].came = came;
  is.feeding = graph30_second_give(run, sets, is_whole ? nsets : 0, p, n, is.number);
  sum.given += (u32)is.feeding; is.undrawn += (u32)is.feeding;
  return is.feeding ? is.number : 0;
}

/* ---- pictures of our own between those of the iPhone, see between.c. Only with the highest speed, and only while the scaler draws ---- */
enum { AHEAD_MS = 17, SPARE_MS = 4, PROOF_WRONG = 8 };
enum { PROOFS = 6, PROOF_DOTS = 900, PROOF_NEAR = 12, PROOF_LEAST = 24, PROOF_BESIDE = 4, LOOKS_JUDGED = 40, LOOK_LEAN_MS = 12, LOOK_MOST_MS = 18 };      /* so many of them are compared with what was on the display before, at so many places */
enum { SOLID_MOST_MS = 9, SLOW_AGAIN_MS = 30000, SLOWS_MOST = 4 };      /* setting the fourth bytes may take so long; the unit was too slow: tried again after so long, and so often. It is slow while CarPlay begins */
extern volatile int map_rate;
enum { TEST_MS = 8000, TEST_UP = 12, TEST_ENDS_MS = 500 };      /* so long, so many dots up and down; and then the map goes back to its place */
static volatile u32 test_wanted; static volatile int test_says;
static struct { u32 since, shown, own_ones, ms, most, last, long_ones; } test;
static int testing(void) { return test.since && GetTickCount() - test.since < TEST_MS; }
static bet_move test_at(u32 due)                       /* one dot for each refresh */
{
  u32 n = (due - test.since) * 3 / 50 % (2 * TEST_UP);
  return (bet_move){ 0, 0, (int)(n < TEST_UP ? n : 2 * TEST_UP - n) * 16 };
}
static volatile u32 test_asked, test_over;
/* The chips draw the map only while CarPlay is on the middle screen, and the key for the test is on a page of ours, over it (seen in a car, 31 December 2026: "Show the map first", each time). So the test waits for them: the page
 * goes back to CarPlay, and what came out is written on the driver display itself */
enum { TEST_WAITS_MS = 90000, TEST_CALM_MS = 4000, TEST_TELLS_MS = 30000 };      /* so long for the chips; so long they have drawn before; so long the result is there */
int second_tested(void)                                /* it always ends, also if the map goes meanwhile */
{
  if (test_says == TEST_WAITS && GetTickCount() - test_asked > TEST_WAITS_MS) { LOG("[test] the chips did not draw the map within %d s: no test", TEST_WAITS_MS / 1000); test_over = GetTickCount(); test_says = TEST_NO_CHIPS; }
  if (test_says == TEST_RUNS && GetTickCount() - test_asked > TEST_MS + 4 * TEST_ENDS_MS) { test_wanted = 0; test_over = GetTickCount(); test_says = TEST_FAILED; }
  return test_says;
}
void second_test(void)
{
  int says = second_tested();
  if (says == TEST_RUNS || says == TEST_WAITS) return;
  if (map_rate < RATE_FULL) { test_over = GetTickCount(); test_says = TEST_NOT_QUICK; return; }
  test_asked = GetTickCount(); test_says = TEST_WAITS;
  LOG("[test] the display's test is wanted, and waits until the chips draw the map");
  if (tell) SetEvent(tell);
}
const char *second_test_note(u32 now)
{
  static char t[64];
  int says = second_tested();
  if (says == TEST_WAITS && refused) { test_over = now; test_says = says = TEST_NO_CHIPS; }      /* there is nothing to wait for */
  if (says == TEST_WAITS) return "Test 60: getting ready";
  if (says == TEST_RUNS) return "Test 60: running";
  if (!says || now - test_over > TEST_TELLS_MS) return 0;
  if (says > 0) fmt(t, sizeof t, "Test: your display shows %d a second", says);
  else fmt(t, sizeof t, "%s", says == TEST_NOT_QUICK ? "Test: choose Smoothest first" : says == TEST_NO_CHIPS && second_no_size ? "Test: replug your iPhone first" : says == TEST_NO_CHIPS ? "Test: no. See Show report" : "Test: it did not work");
  return t;
}
static void test_ends(int says)
{
  test_over = GetTickCount();
  test_says = says;
  if (test.since) LOG("[test] the display's test: %u pictures in %u ms, %u of them came more than 25 ms after the one before, at most %u; the scaler took %u ms each; the fourth bytes: %s, %d ms", test.shown, (u32)TEST_MS, test.long_ones, test.most, test.shown ? test.ms / test.shown : 0, is.solid ? "set by the processor" : "right", dim_solid_ms());
  else LOG("[test] the display's test did not begin: %d (-2 the chips do not draw the map, -3 the map speed is not Smoothest)", says);
  memset(&test, 0, sizeof test);
}
void second_test_tick(void)                            /* gauge.c's thread, often */
{
  if (test_says == TEST_WAITS && is.state == SECOND_RUNS && is.seen && GetTickCount() - is.since > TEST_CALM_MS) { test_asked = GetTickCount(); test_wanted = 1; __sync_synchronize(); test_says = TEST_RUNS; }
  if (test_wanted) {
    test_wanted = 0;
    if (is.state != SECOND_RUNS || !is.seen) { test_ends(TEST_NO_CHIPS); return; }
    if (!dim_quick) { test_ends(TEST_NOT_QUICK); return; }
    memset(&test, 0, sizeof test); test.since = (GetTickCount() - 1) | 1;            /* never later than now */
    LOG("[test] the display's test begins");
  }
  if (!test.since || testing()) return;
  if (is.state == SECOND_RUNS && !between_none(own.at) && GetTickCount() - test.since < TEST_MS + TEST_ENDS_MS) return;      /* back to its place first */
  int rate = (int)((test.shown * 1000 + TEST_MS / 2) / TEST_MS);
  test_ends(rate ? rate : TEST_FAILED); between_anew();
}
static int may_make(void)
{
  if (own.state == -2 && own.slows < SLOWS_MOST && GetTickCount() - own.slow_at > SLOW_AGAIN_MS) { own.state = 1; sum.look = sum.looks = 0; }
  if (!own.state) own.state = 1;                       /* until 0.13.0 one "no" counted for this version for good. But the decoder may have used the picture's place again meanwhile, which says nothing about the scaler */
  return own.state > 0 && dim_quick && cut[2] == GAUGE_W && cut[3] == GAUGE_H &&      /* with letters of another size the parts would not lie on whole dots. Until 0.18.0 the same picture was shown again there, and counted as one of ours */
         (!is.solid || dim_solid_ms() <= SOLID_MOST_MS);
}
static u32 came_of(unsigned number) { return is.came[number % TIMES].number == number ? is.came[number % TIMES].came : GetTickCount(); }
static bet_move moved_now(unsigned number)      /* where the map is when the picture is shown, not when it is drawn: so it moves by the same from each to the next */
{
  bet_move none = { 0, 0, 0 };
  u32 t = GetTickCount(), due = dim_live_due();
  if ((int)(due - t) < 0 || due - t > 2 * AHEAD_MS) due = t;
  if (testing()) return test_at(due);
  if (test.since) return none;
  return may_make() && between_moves() ? between_shift(due - came_of(number)) : none;
}
static int is_same(bet_move a, bet_move b) { return a.tilt == b.tilt && a.x == b.x && a.y16 == b.y16; }
static int in_still(const bet_part *p, int map, int n, int x, int y) { for (int i = map; i < n; i++) if (x >= p[i].to_x && x < p[i].to_x + p[i].w && y >= p[i].to_y && y < p[i].to_y + p[i].h) return 1; return 0; }
static int in_player(int x, int y) { return x >= PLAYER_X + player_in() && x < PLAYER_X + player_in() + player_wide() && y >= player_y - PROOF_BESIDE && y < player_y + player_high() && player_strip() != 0; }      /* the song's line lies over the map in what was shown before, and is not drawn yet in the new one */
static int differs(u32 a, u32 b) { for (int k = 0; k < 24; k += 8) { int d = (int)(a >> k & 255) - (int)(b >> k & 255); if (d > PROOF_NEAR || d < -PROOF_NEAR) return 1; } return 0; }
/* The same picture of the iPhone is on the display already, moved as `was` says. So each dot of the new one is there as well, at a place that is known: that the scaler does with a part of a picture, and with a place of its own for
 * it, what we think, is not taken for granted. Only dots count beside which
 * there is another colour, as anywhere else a wrong place looks the same. 1: it does; 0: too few such dots to tell; -1: it does not */
static int is_right(const bet_part *p, int map, int n, bet_move is_at, bet_move was)
{
  const volatile u32 *now = dim_live_dots(1), *before = dim_live_dots(0);
  int wrong[2] = { 0, 0 }, all[2] = { 0, 0 };           /* of the map; of what stands still: each has to be right by itself */
  if (!now || !before) return 0;
  for (int i = 0; i < PROOF_DOTS; i++) {
    int still = n > map && (i % 3 == 0 || is_at.tilt || was.tilt), part = still ? map + i / 3 % (n - map) : 0;      /* a tilted map is stretched: there only what stands still can be compared */
    if (!still && (is_at.tilt || was.tilt)) return 0;
    int to_x = p[part].to_x + (i * 97 + 13) % p[part].w, to_y = p[part].to_y + (i * 61 + 7) % p[part].h, from_x = to_x, from_y = to_y;
    if (!still) {
      if (in_still(p, map, n, to_x, to_y)) continue;
      from_x += was.x - is_at.x; from_y += (was.y16 - is_at.y16) / 16;
      if (from_x < 0 || from_y < 0 || from_x >= GAUGE_W || from_y >= GAUGE_H || in_still(p, map, n, from_x, from_y)) continue;
    }
    if (from_x < PROOF_BESIDE || from_y < PROOF_BESIDE) continue;
    if (in_player(to_x, to_y) || in_player(from_x, from_y)) continue;
    u32 b = before[from_y * GAUGE_W + from_x];
    if (!differs(b, before[from_y * GAUGE_W + from_x - PROOF_BESIDE]) && !differs(b, before[(from_y - PROOF_BESIDE) * GAUGE_W + from_x])) continue;
    all[still]++; wrong[still] += differs(now[to_y * GAUGE_W + to_x], b);
  }
  if (wrong[0] * PROOF_WRONG <= all[0] && wrong[1] * PROOF_WRONG <= all[1]) return all[0] >= PROOF_LEAST && all[1] >= PROOF_LEAST;
  if ((all[0] < PROOF_LEAST || wrong[0] * PROOF_WRONG <= all[0]) && (all[1] < PROOF_LEAST || wrong[1] * PROOF_WRONG <= all[1])) return 0;      /* a few dots prove nothing either way */
  LOGE("[second] a picture of our own is not as it should be: %d of %d dots of the map, %d of %d of what stands still", wrong[0], all[0], wrong[1], all[1]);
  return -1;
}
/* Instead of the iPhone's map, a part of CarPlay's own picture: whatever is on it, so also Waze or Google Maps, and as many pictures a second as CarPlay has. It is as large as the map is, so the scaler gets the same order as ever */
static unsigned mirror_seen; static int mirror_was, mirror_fails, mirror_bad;      /* bad: this choice of it did not go; another one is tried */
enum { MIRROR_FAILS = 30 };
static int mirrors(void)
{
  int is_chosen = is.state == SECOND_RUNS && !test.since ? look_is(LOOK_MIRROR) : 0;
  if (mirror_bad && is_chosen != mirror_bad) mirror_bad = mirror_fails = 0;
  return mirror_bad ? 0 : is_chosen;
}
static void mirror_part(int which, u32 *x, u32 *y)
{
  int fine = carplay_high == HIGH_ON, middle = fine && fine_middle > 0;
  u32 w = !fine ? FULL_W : middle ? MID_W : HIGH_W, h = !fine ? FULL_H : middle ? MID_H : HIGH_H;
  *x = (w - GAUGE_W) / 2 & ~1u; *y = (which == 1 ? 0 : which == 2 ? (h - GAUGE_H) / 2 : h - GAUGE_H) & ~1u;
}
typedef struct { unsigned number; int result, was, mirror; bet_move at; scaler_job j; } drawing;      /* number: 0 is the newest one; result: of the scaler, -1 that there is none now; was: and which one was drawn */
static int draws(u32 to, void *about)                  /* a dim_writer */
{
  drawing *d = about;
  unsigned at = 0, again = 0;
  d->mirror = d->number ? 0 : mirrors();
  d->was = d->mirror ? graph30_first_done(0, &at) : graph30_second_done(d->number, &at);
  if (!d->was) return 0;
  bet_part part[BET_PARTS] = { { 0, 0, GAUGE_W, GAUGE_H, 0, 0, GAUGE_W } };
  int parts = 1, map = 1;
  d->at = (bet_move){ 0, 0, 0 };
  u32 mx = 0, my = 0;
  if (d->mirror) mirror_part(d->mirror, &mx, &my);
  else if (!d->number && cut[2] == GAUGE_W && cut[3] == GAUGE_H) {
    if (testing() || own.proofs >= PROOFS || (unsigned)d->was == is.seen) d->at = moved_now((unsigned)d->was);      /* until it is proven, a new picture of the iPhone is drawn whole and where it belongs: with that one ours are compared */
    if (!between_none(d->at)) parts = between_parts(d->at, part, &map);
  }
  u32 all_ms = 0;
  thread_urgency(SCALER_PRIORITY);
  for (int i = 0; i < parts; i++) {
    const bet_part *p = &part[i];
    int whole = parts == 1;
    d->j = (scaler_job){ .from = at, .x = cut[0] + (whole ? 0 : (u32)p->from_x), .y = cut[1] + (whole ? 0 : (u32)p->from_y), .w = whole ? cut[2] : (u32)p->w, .h = whole ? cut[3] : (u32)p->h,
      .to = to + (whole ? 0 : ((u32)p->to_y * GAUGE_W + (u32)p->to_x) * sizeof(u32)), .to_w = whole ? GAUGE_W : (u32)p->to_w, .to_h = whole ? GAUGE_H : (u32)p->h, .to_line = GAUGE_W, .order = ORDERS[is.order] };
    if (d->mirror) { d->j.x = mx; d->j.y = my; d->j.w = GAUGE_W; d->j.h = GAUGE_H; }
    d->result = graph30_with_renderer(scaler_draw, &d->j);
    all_ms += d->j.ms;
    if (d->result != SCALER_DONE) break;
  }
  thread_urgency(gauge_urgency());
  d->j.ms = all_ms;
  if (d->result == SCALER_REFUSED && parts > 1) {      /* it takes the whole picture, and not parts of it: then ours are not possible, and all else goes on */
    LOGE("[second] the scaler does not take a part of a picture, error %d: no pictures of our own in this run", d->j.error);
    own.state = -1;
    d->result = -1;
    return 0;
  }
  if (!test.since && d->result == SCALER_DONE && parts > 1 && own.proofs < PROOFS && (unsigned)d->was == is.seen && between_none(own.at)) {
    int is_so = is_right(part, map, parts, d->at, own.at);
    if (is_so < 0) { own.proofs = 0; if (++own.wrongs >= WRONGS_MOST) { own.state = -1; LOGE("[second] %d times wrong: no pictures of our own in this run", WRONGS_MOST); d->result = -1; return 0; } }
    if (is_so && ++own.proofs == PROOFS) LOG("[second] pictures of our own are right: %d of them were compared, dot by dot", PROOFS);
  }
  if (d->result != SCALER_DONE) { sum.not_now++; return 0; }
  sum.ms += d->j.ms;
  own.takes = (int)(own.takes * 3 + (int)d->j.ms + 3) / 4;
  if (d->j.ms > sum.most) sum.most = d->j.ms;
  if (d->mirror ? graph30_first_done((unsigned)d->was, &again) == d->was && again == at : second_alive() && graph30_second_done((unsigned)d->was, &again) == d->was && again == at) return 1;
  sum.replaced++;                                      /* the decoder may have used its place for a newer one meanwhile, or was closed */
  return 0;
}
static int refuses(const drawing *d)                   /* the scaler, or what we know of it */
{
  if (d->result == SCALER_DONE) is.fails = 0;
  if (d->result != SCALER_REFUSED && d->result != SCALER_OTHER) return 0;
  if (d->mirror) {                                     /* says nothing about the map: CarPlay's picture may be of another size just now */
    if (++mirror_fails >= MIRROR_FAILS) { mirror_bad = d->mirror; mirror_fails = 0; LOGE("[second] CarPlay's picture cannot be shown on the driver display, error %d: the map again", d->j.error); }
    return 0;
  }
  if (!is.fails++) LOGE("[second] the unit's scaler: %s, error %d", d->result == SCALER_OTHER ? "the renderer is not the known one" : "refused", d->j.error);
  if (is.fails < FAILS_MOST) return 0;
  refuse("the scaler does not take our orders");
  return 1;
}
static int too_many(int wrong, int all, int of_100) { return wrong * HUNDRED > all * of_100; }
static void chips_draw(void)
{
  is.since = GetTickCount(); is.seen = is.undrawn = 0; is.state = SECOND_RUNS;
  if (!begin_trial()) { refuse("the disk does not take the mark for it"); return; }      /* the last one may be over: a picture without much in it says nothing for a long time */
  LOG("[second] THE UNIT'S CHIPS DRAW THE DRIVER DISPLAY from now on: %u pictures were compared, and all were right%s", is.right, is.solid ? "; the fourth bytes are set by the processor" : "");
}
static void judge(const dim_check *c)
{
  int wrong = c->untouched || too_many(c->wrong, c->squares, WRONG_OF_100) || too_many(c->lively_wrong, c->lively, LIVELY_OF_100) || too_many(c->coloured_wrong, c->coloured, LIVELY_OF_100);
  int dull = c->lively < LIVELY_LEAST || c->coloured < COLOURED_LEAST;
  if (wrong || !dull || !(is.dull++ % DULL_SAID))
    LOG("[second] a picture by the chips beside ours: %s; of %d squares %d differ; %d are lively, %d of them differ; %d are coloured, %d of them differ; brighter by %d, %d, %d in blue, green, red; %d dots can be seen through, %d were not drawn; %u ms, bytes %x", wrong ? "WRONG" : dull ? "too little in it" : "right",
        c->squares, c->wrong, c->lively, c->lively_wrong, c->coloured, c->coloured_wrong, c->off[0], c->off[1], c->off[2], c->clear, c->untouched, sum.most, ORDERS[is.order]);
  fmt(looked_like, sizeof looked_like, "last look: %s, %d/%d/%d of %d/%d/%d, %d %d %d, clear %d, missing %d, bytes %x", wrong ? "WRONG" : dull ? "dull" : "right", c->wrong, c->lively_wrong, c->coloured_wrong, c->squares, c->lively, c->coloured, c->off[0], c->off[1], c->off[2], c->clear, c->untouched, ORDERS[is.order]);
  if (wrong) {
    is.right = 0;
    if (++is.wrong < WRONG_MOST) return;
    is.wrong = 0;
    if (++is.order < sizeof ORDERS / sizeof *ORDERS) return;
    is.order = 0;
    refuse("their pictures are not like ours");
    graph30_second_bad();                              /* CarPlay's own pictures went the same way */
    return;
  }
  if (dull) return;
  if (c->clear) is.solid = 1;
  is.right++; is.wrong = 0;
  if (is.right >= (is.proven ? RIGHT_AGAIN : RIGHT_MOST)) chips_draw();
}
void second_check(const soft_picture *p, unsigned number)
{
  unsigned at;
  if (is.state != SECOND_TRIES || !number || !is.feeding || (int)(number - is.check_at) < 0) return;
  is.check_at = number + EACH;
  for (u32 t = GetTickCount(); !graph30_second_done(number, &at); Sleep(LOOK_MS)) {
    if (GetTickCount() - t < COMES_MS && second_alive()) continue;
    if (second_alive() && ++is.missing >= MISSING_MOST) refuse("its pictures do not come out of the decoder in time");
    return;
  }
  is.missing = 0;
  drawing d = { .number = number, .result = -1 };
  dim_check c;
  int was = dim_live_try(draws, &d, p->y, p->u, p->v, p->row, p->uv_row, p->all_values, &c);
  if (!refuses(&d) && was) judge(&c);
}
/* With the newest picture on the display already: is it time to show it moved on? */
int second_moved(void)
{
  if (mirrors()) return 0;                             /* CarPlay's own ones are enough */
  if (is.state != SECOND_RUNS || !is.seen || !second_alive()) return 0;
  if (test.since && !testing()) return !between_none(own.at);
  if (!testing() && (!may_make() || !between_moves())) return 0;
  if (!testing() && own.proofs < PROOFS && !between_none(own.at)) return 0;
  if ((int)(dim_live_due() - GetTickCount()) > own.takes + (is.solid ? dim_solid_ms() : 0) + SPARE_MS) return 0;      /* not before it is needed: a newer one of the iPhone may come until then */
  return !is_same(moved_now(is.seen), own.at);
}
int second_soon(void) { return test.since || test_wanted ? 1 : mirrors() ? 0 : is.state == SECOND_RUNS && may_make() && between_moves(); }
int second_new(void)
{
  int mirror = mirrors();
  graph30_mirrors = mirror != 0;
  if (mirror != mirror_was) {                          /* the other one from now on, also if nothing new comes just then */
    LOG("[second] the driver display shows %s", mirror ? "a part of CarPlay" : "the iPhone's map");
    mirror_was = mirror; mirror_seen = 0; is.seen = is.undrawn = 0; between_anew(); own.at = (bet_move){ 0, 0, 0 };
  }
  if (mirror) { unsigned p; unsigned is_new = (unsigned)graph30_first_done(0, &p); return is_new && is_new != mirror_seen; }
  unsigned at, newest = is.state == SECOND_RUNS ? (unsigned)graph30_second_done(0, &at) : 0;
  return newest && newest != is.seen;
}
int second_draw(u32 *came)
{
  drawing d = { .result = -1 };
  int how = dim_live_scaled(draws, &d, is.solid);
  if (refuses(&d) || how != DRAW_DONE) return how;
  if (d.mirror) { mirror_fails = 0; mirror_seen = (unsigned)d.was; is.undrawn = 0; sum.drawn++; own.at = (bet_move){ 0, 0, 0 }; *came = GetTickCount(); return how; }
  int again = is.seen == (unsigned)d.was;
  own.at = d.at;
  is.seen = (unsigned)d.was; sum.drawn++;
  if (testing()) {
    u32 at = GetTickCount(), gap = test.last ? at - test.last : 0;
    test.shown++; test.ms += d.j.ms; test.last = at; test.long_ones += gap > 25; if (gap > test.most) test.most = gap;
  }
  if (again) { own.made++; sum.made++; } else {
    is.undrawn = 0;
    u32 t = GetTickCount();
    const volatile u32 *dots = may_make() && !test.since ? dim_live_dots(0) : 0;
    if (dots) { between_cover((bet_box){ PLAYER_X + player_in(), player_y, player_wide(), player_strip() ? player_high() : 0 }); between_saw((const volatile unsigned *)dots, d.at, came_of(is.seen)); sum.look += GetTickCount() - t; sum.looks++; }
    if (sum.looks >= LOOKS_JUDGED && sum.look > sum.looks * LOOK_LEAN_MS && !own.lean) { LOG("[second] looking at a picture takes %u ms: from now on at half of it", sum.look / sum.looks); own.lean = 1; between_lean(1); sum.look = sum.looks = 0; }
    if (sum.looks >= LOOKS_JUDGED && sum.look > sum.looks * LOOK_MOST_MS) { LOGE("[second] looking at a picture takes %u ms: too long here, so there are no pictures of our own in this run", sum.look / sum.looks); own.state = -2; own.slow_at = GetTickCount(); own.slows++; }
  }
  *came = again ? GetTickCount() : came_of(is.seen);
  return how;
}
int second_stalls(void) { return !mirror_was && is.state == SECOND_RUNS && is.undrawn >= UNDRAWN_MOST; }
void second_tick(u32 t)
{
  int runs = is.state == SECOND_RUNS, well = runs && t - is.since > TRIAL_MS;
  if (well && !is.proven && carplay_mark(PROVEN, 1)) is.proven = 1;
  if (trial && t - trial_since > TRIAL_MS && (!runs || well)) forget_trial();
}
void second_log(void)
{
  if (sum.given || sum.drawn) LOG("[second] %u pictures went into the unit's decoder, %u were drawn by its scaler, %u ms each, at most %u; %u times it could not be had, %u pictures were replaced meanwhile", sum.given, sum.drawn, sum.drawn ? sum.ms / sum.drawn : 0, sum.most, sum.not_now, sum.replaced);
  bet_sums b = between_sums();
  if (dim_quick) LOG("[made] pictures of our own: state %d (1 on, 2 the map stands still, 3 it learns, 4 too much stands still, 5 the map turns, 6 this unit is too slow, 7 they were wrong, 8 the fourth bytes take too long)%s", second_own(), own.lean ? ", with half of the strips" : "");
  if (sum.looks) LOG("[made] %u of those were our own, the last one moved by %d,%d with tilt %d; of %u of the iPhone's %u had a movement that was sure, %u had none that explains them; much of it stood still %u times; looking at one took %u ms", sum.made, own.at.x, own.at.y16 / 16, own.at.tilt, b.seen, b.moved, b.lost, b.wide, sum.look / sum.looks);
  memset(&sum, 0, sizeof sum);
}
unsigned second_made(void) { return own.made; }
int second_own(void)
{
  static const int SAYS[] = { [BET_MOVES] = OWN_GO, [BET_STILL] = OWN_STILL, [BET_LEARNS] = OWN_LEARNS, [BET_WIDE] = OWN_WIDE, [BET_TURNS] = OWN_TURNS };
  if (is.state != SECOND_RUNS || !dim_quick) return OWN_NOT;
  return own.state == -1 ? OWN_REFUSED : own.state == -2 ? OWN_SLOW : is.solid && dim_solid_ms() > SOLID_MOST_MS ? OWN_SOLID : SAYS[between_says()];
}
