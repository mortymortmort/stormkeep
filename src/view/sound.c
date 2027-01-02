/* sound.c - "Sound": the tone, the width and the evenness of CarPlay's music. The work itself is done in the car's own CarPlay program, see resize/insound.c; here it is put there, told what to do, and taken out again.
 * All of this runs on the thread of carplay.c, but for sound_choose. Nothing is put there before something is chosen for the first time, and with all of it off the music goes through bit by bit as it came. */
#include "unit.h"
#include "../resize/insound.h"
#include "sound_sets.h"
typedef struct { int (*peek)(u32, void *, u32), (*poke)(u32, const void *, u32); u32 (*room)(u32); void (*give_back)(u32); int (*flush)(u32, u32); } outside;      /* as in install30.h, whose names for the kinds of numbers are ours, too */
outside resize_outside(const resize_car *c);

#define TRY L"sound-try"
#define WELL L"sound-well-" APP_VERSION
enum { LOOK_EVERY_MS = 500, WELL_FRAMES = 20 * 44100, CLIENT_IS = 0x5A0D4, TABLE_IS = 0x38, OUT_IS = 0x18, SUM_IS = (int)0x811C9DC5, SUM_WITH = 0x01000193, EVEN_FROM = 12 * 256, EVEN_UP = 460 };      /* so that music that is loud stays as loud, and what is quiet comes up by 10 dB. Until 0.21.0 it was 7 dB softer with it */
#define LDR_IP 0xE59FC000u
#define LDR_PC 0xE59FF000u
#define AT(there, what) ((there) + (u32)offsetof(insound, what))
/* the places in the car's library that insound.c goes by, as they are in the one that was read; places that the unit changes when it loads it are not among them */
static const struct { u32 at, words; } PLACES[] = { { 0x13D8, 72 }, { 0x1F94, 11 }, { 0x20EB4, 3 }, { 0x3A1A8, 7 }, { 0x3A30C, 87 }, { 0x3A818, 77 }, { 0x3AA64, 205 }, { 0x3ADD4, 59 } };
enum { PLACES_SUM = (int)0xec0060aa };
volatile int sound_state;                              /* SOUND_ */
static u32 there, looked_at, told_rate, was_streams, was_begun; static int told = -1, checked, proven = -1, trying;
static u32 sum_of(u32 sum, const u32 *w, u32 n) { for (u32 i = 0; i < n; i++) sum = (sum ^ w[i]) * SUM_WITH; return sum; }
static u32 code_at(void) { return (u32)insound_begin & ~1u; }
static u32 code_bytes(void) { return ((u32)insound_end & ~1u) - code_at(); }
static u32 build_is(void) { return sum_of((u32)SUM_IS ^ sizeof(insound), (const u32 *)code_at(), code_bytes() / 4); }
enum { TONE_MINE = TONES - 1, EQ_AT = 9, LOUD_AT = 29 };
static int chosen(void)
{
  int is = look_is(LOOK_TONE) | look_is(LOOK_WIDE) << 4 | look_is(LOOK_EVEN) << 8 | look_is(LOOK_LOUD) << LOUD_AT;
  if (look_is(LOOK_TONE) == TONE_MINE) for (int b = 0; b < EQ_BANDS; b++) is |= look_is(LOOK_EQ + b) << (EQ_AT + 4 * b);      /* the owner's own bands count only then */
  return is;
}
static int is_known(const resize_car *c)               /* 1, 0, -1: it cannot be read */
{
  u32 sum = (u32)SUM_IS, w[64];
  for (u32 i = 0; i < sizeof PLACES / sizeof *PLACES; i++)
    for (u32 at = PLACES[i].at, left = PLACES[i].words, n; left; at += n * 4, left -= n) { n = left < 64 ? left : 64; if (!c->peek(c->library + at, w, n * 4)) return -1; sum = sum_of(sum, w, n); }
  return sum == (u32)PLACES_SUM;
}
static u32 entry(const resize_car *c)                  /* where the car's table has the function for what goes out; 0: there is none now */
{
  u32 client = 0, table = 0;
  return c->peek(c->library + CLIENT_IS, &client, 4) && client && c->peek(client + TABLE_IS, &table, 4) && table ? table + OUT_IS : 0;
}
static int is_ours(const resize_car *c, u32 to, insound *head)      /* what the entry leads to is ours, of this version or another: gives where it is */
{
  u32 t[4];
  if (!to || (to & 3) || !c->peek(to, t, sizeof t) || t[0] != LDR_IP || t[1] != LDR_PC || !c->peek(t[2], head, offsetof(insound, set)) || head->magic != SOUND_MAGIC || head->lib != c->library) return 0;
  return (int)t[2];
}
static s32 root(u32 v) { u32 r = 0; for (u32 b = 1u << 15; b; b >>= 1) if ((r | b) * (r | b) <= v) r |= b; return (s32)r; }
static s32 mine_before(int what)                       /* the owner's own is as loud as the original, too: see tests/make_sound.py */
{
  s32 all = ONE;
  for (int b = 0; b < EQ_BANDS; b++) { int step = what >> (EQ_AT + 4 * b) & 15; if (step < EQ_STEPS) all += EQ_POWER[b][step]; }
  if (all == ONE) return ONE;
  if (all < ONE / 4) all = ONE / 4;
  return (s32)((s64)EQ_LEAN * 256 / root((u32)all * 2));      /* 256 is the root of 2 * ONE */
}
static void tell(const resize_car *c, int what, u32 rate)      /* into the set that is not in use, and then that one counts */
{
  static sound_set s;
  u32 now[2] = { 0 }, wanted = 0;
  int r = rate == (u32)SOUND_RATE[1], tone = what & 15, wide = what >> 4 & 15, even = what >> 8 & 1;
  if (!c->peek(AT(there, now), now, 4) || !c->peek(AT(there, wanted), &wanted, 4) || now[0] != wanted) return;      /* the last change is not through yet */
  memset(&s, 0, sizeof s);
  s.on = what != 0; s.bands = TONE_BANDS[tone]; s.rate = SOUND_RATE[r]; s.before = BEFORE[tone]; memcpy(s.filter, FILTERS[r][tone], sizeof s.filter);
  if (tone == TONE_MINE) {
    for (int b = 0; b < EQ_BANDS; b++) { int step = what >> (EQ_AT + 4 * b) & 15; if (step >= EQ_STEPS) step = 0; memcpy(s.filter[b], EQ[r][b][step], sizeof s.filter[b]); }
    s.bands = EQ_BANDS; s.before = mine_before(what);
  }
  s.before = (s32)((s64)s.before * LOUDER[what >> LOUD_AT] >> 15);
  s.wide = WIDTH[wide].wide; s.room = WIDTH[wide].room; s.room_by = (s32)(WIDTH[wide].ms10 * (SOUND_RATE[r] / 100) / 100); s.low = LOW[r]; s.high = HIGH[r];
  s.even = even; s.even_from = EVEN_FROM; s.even_up = EVEN_UP;
  wanted++;
  if (!c->poke(AT(there, set) + (wanted & 1) * sizeof s, &s, sizeof s) || !c->poke(AT(there, wanted), &wanted, 4)) return;
  told = what; told_rate = rate;
  LOG("[sound] tone %d, wide %d, even %d, loud %d, %d of 32768 before, for %d a second", tone, wide, even, what >> LOUD_AT, s.before, SOUND_RATE[r]);
}
/* the four places in this program: also for tests/sound_arm.py, which finds them by the words */
__attribute__((used)) static const struct { char name[16]; void (*at[4])(void); } parts = { "insound's parts", { insound_begin, insound_end, insound_out, insound_fill } };
static int put_in(const resize_car *c, u32 at_entry, u32 old)
{
  outside o = resize_outside(c);
  u32 data = (sizeof(insound) + SOUND_ALIGN - 1) & ~(u32)(SOUND_ALIGN - 1), code = code_bytes(), all = (data + code + 4095) & ~4095u;
  if (code_at() & (SOUND_ALIGN - 1)) { LOGE("[sound] this program was put together wrongly"); return SOUND_FAILED; }
  u8 *work = ihu_alloc(all * 2), *back = work + all;
  if (!work || !o.room) { if (work) LocalFree(work); return SOUND_FAILED; }
  memset(work, 0, all * 2);
  insound *p = (insound *)(void *)work;
  u32 at = o.room(all), leads;
  memcpy(work + data, (const void *)code_at(), code);
  p->magic = SOUND_MAGIC; p->build = build_is(); p->lib = c->library; p->old_out = old; p->even_gain = p->gain = p->need = ONE;
  void (*const *hook)(void) = parts.name[0] ? parts.at + 2 : 0;
  for (int i = 0; i < SOUND_HOOKS; i++) { p->thunk[i][0] = LDR_IP; p->thunk[i][1] = LDR_PC; p->thunk[i][2] = at; p->thunk[i][3] = at + data + ((u32)hook[i] - code_at()); }
  leads = AT(at, thunk[SOUND_OUT]);
  int ok = at && c->poke(at, work, all) && c->peek(at, back, all) && !memcmp(work, back, all) && o.flush(at, all);
  LocalFree(work);
  if (ok && !proven && !carplay_mark(TRY, 1)) ok = 0;
  trying = ok && !proven;
  if (!ok || !c->poke(at_entry, &leads, 4)) { if (at) o.give_back(at); LOGE("[sound] it cannot be put there, error %u", GetLastError()); if (trying) carplay_mark(TRY, 0); trying = 0; return SOUND_FAILED; }
  there = at; told = -1; was_streams = was_begun = 0;
  LOG("[sound] it is in place at %x; the car's own function is at %x. It counts from the next time on that music begins", at, old);
  return SOUND_WAITS;
}
void sound_choose(int what, int value) { sound_state = sound_state == SOUND_FAILED ? SOUND_OFF : sound_state; look_choose(what, value); }      /* on the page's thread. A tap tries anew what has failed */
void sound_look(const resize_car *c)
{
  static insound now;
  u32 t = GetTickCount(), at, to = 0, old;
  if (looked_at && t - looked_at < LOOK_EVERY_MS) return;
  looked_at = t | 1;
  if (proven < 0) {
    proven = carplay_marked(WELL) != 0;
    if (carplay_marked(TRY)) { LOGE("[sound] the last run ended soon after music had begun with it: all of it is off until something is chosen"); carplay_mark(TRY, 0); look_choose(LOOK_TONE, 0); look_choose(LOOK_WIDE, 0); look_choose(LOOK_EVEN, 0); look_choose(LOOK_LOUD, 0); choices_save(); sound_state = SOUND_FAILED; }
  }
  if (sound_state == SOUND_FAILED || sound_state == SOUND_OTHER || !c->library || (!there && !chosen())) return;
  if (!checked) { int is = is_known(c); if (is < 0) return; if (!is) { LOGE("[sound] the car's library is another one"); sound_state = SOUND_OTHER; return; } checked = 1; }
  if (!(at = entry(c)) || !c->peek(at, &to, 4) || !to) return;
  int ours = is_ours(c, to, &now);
  if (ours && now.build == build_is()) { if (there != (u32)ours) { there = (u32)ours; told = -1; LOG("[sound] an earlier start has left it there: it goes on with that"); } }
  else { old = ours ? now.old_out : to; there = 0; if (!chosen()) { if (ours) c->poke(at, &old, 4); return; } sound_state = put_in(c, at, old); if (!there) return; }
  if (!c->peek(AT(there, streams), (u8 *)&now + offsetof(insound, streams), offsetof(insound, old_fill) - offsetof(insound, streams))) return;
  int right = now.rate == (u32)SOUND_RATE[0] || now.rate == (u32)SOUND_RATE[1];
  if (now.begun != was_begun) { was_begun = now.begun; LOG("[sound] a sound begins: %u channels, %u a second, %u bits, kind %u%s", now.channels, now.rate, now.bits, now.kind, now.streams != was_streams ? ", with us" : ""); was_streams = now.streams; }
  if (told != chosen() || (right && told_rate != now.rate)) tell(c, chosen(), right ? now.rate : (u32)SOUND_RATE[0]);
  sound_state = !chosen() ? SOUND_OFF : now.streams ? (right ? SOUND_ON : SOUND_OTHER_KIND) : now.begun ? SOUND_OTHER_KIND : SOUND_WAITS;
  if (trying && now.frames > WELL_FRAMES) { trying = 0; proven = 1; carplay_mark(WELL, 1); carplay_mark(TRY, 0); LOG("[sound] it has gone well for a while; %u times too loud, the loudest %u", now.held, now.most); }
}
void sound_gone(void)                                  /* DiPO.exe has ended */
{
  if (trying && was_streams) { LOGE("[sound] the car's CarPlay ended soon after music had begun with it: all of it is off"); look_choose(LOOK_TONE, 0); look_choose(LOOK_WIDE, 0); look_choose(LOOK_EVEN, 0); look_choose(LOOK_LOUD, 0); choices_save(); sound_state = SOUND_FAILED; }
  if (trying) carplay_mark(TRY, 0);
  trying = 0; there = 0; told = -1; checked = 0;
}
void sound_end(const resize_car *c)                    /* the app ends: the car's own function again. Music that runs keeps what it has, with nothing done to it, until it ends */
{
  u32 at, to = 0;
  static insound head;
  if (there && told) { for (int i = 0; i < 10 && told; i++) { tell(c, 0, told_rate); if (told) Sleep(20); } }
  if (there && (at = entry(c)) && c->peek(at, &to, 4) && is_ours(c, to, &head) && c->poke(at, &head.old_out, 4)) LOG("[sound] the car's own function is in its place again");
  if (trying) carplay_mark(TRY, 0);
  trying = 0; there = 0;
}
