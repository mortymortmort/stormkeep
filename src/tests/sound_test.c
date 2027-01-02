/* sound_test.c - "Sound" on a PC: resize/insound.c with real signals, and view/sound.c with a car's program made up in this one's memory. tests/keep.py runs it, not on Windows. For addresses below 4 GB only: linked with -no-pie */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <sys/mman.h>
#include <ihu/ihu.h>
#include "../resize/insound.c"
#include "../view/util.c"
__attribute__((aligned(16))) void insound_begin(void) { __asm__(".balign 16\n nop"); }
void insound_out(void) { __asm__("nop"); } void insound_fill(void) { __asm__("nop"); } void insound_end(void) { __asm__("nop"); }
static u32 clock_is = 1000;
#undef GetTickCount
#undef Sleep
#undef LocalFree
#define GetTickCount() clock_is
#define LocalFree(p) free(p)
static void step_sound(void);
#define Sleep(ms) step_sound()
#define PLACES_FOR_TEST
#ifndef APP_VERSION
#define APP_VERSION "test"
#endif
#include "../view/sound.c"
static int checks, fails;
static void check(const char *what, int ok) { checks++; fails += !ok; printf("%s %s\n", ok ? "ok   " : "FAIL ", what); }
static char logged[65536];
void log_line(int level, const char *f, ...) { va_list a; va_start(a, f); int n = (int)strlen(logged); if (n < 60000) { vsnprintf(logged + n, 2000, f, a); strcat(logged, "\n"); } va_end(a); }
void *ihu_alloc(size_t n) { return calloc(1, n); }
static int look[LOOK_CHOICES], saves, tries, wells;
int look_is(int w) { return look[w]; } void look_choose(int w, int v) { look[w] = v; } int choices_save(void) { return ++saves; }
int carplay_marked(const wchar_t *n) { return !wcscmp(n, TRY) ? tries : wells; }
int carplay_mark(const wchar_t *n, int on) { if (!wcscmp(n, TRY)) tries = on; else wells = on; return 1; }
static u32 low_room(u32 n) { void *p = mmap(0, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_32BIT, -1, 0); return p == MAP_FAILED ? 0 : (u32)(uintptr_t)p; }
#define P(at) ((void *)(uintptr_t)(at))
static int reads(u32 at, void *to, u32 n) { if (at < 4096) return 0; memcpy(to, P(at), n); return 1; }
static int writes(u32 at, const void *from, u32 n) { if (at < 4096) return 0; memcpy(P(at), from, n); return 1; }
static void no_back(u32 at) { } static int flushed; static int flushes(u32 at, u32 n) { flushed++; return 1; }
outside resize_outside(const resize_car *c) { return (outside){ reads, writes, low_room, no_back, flushes }; }
/* ---- the car's program: its library with a client, its table, and a stream ---- */
static u32 lib, client, table, stream; static int outs[3]; static double phase_l, phase_r, tone_hz = 1000; static double level = 0.5; static int music = 0;      /* 0: a tone, 1: noise that differs, 2: the same on both sides */
static u32 car_out(u32 c, u32 x, u32 ch, u32 how, u32 what) { if (how < 3) outs[how]++; return 0; }
static s16 came[1 << 21]; static u32 ncame;
static u32 car_fill(u32 a, u32 b, u32 c, u32 to, u32 n, u32 ctx)
{
  s16 *o = P(to);
  for (u32 i = 0; i < n / 4; i++) {
    double l = sin(phase_l), r = music == 2 ? l : music == 1 ? sin(phase_l * 1.37 + 1) : l; phase_l += 2 * M_PI * tone_hz / 44100;
    o[2 * i] = (s16)lrint(l * level * 32767); o[2 * i + 1] = (s16)lrint(r * level * 32767);
    if (ncame < 1 << 20) { came[2 * ncame] = o[2 * i]; came[2 * ncame + 1] = o[2 * i + 1]; ncame++; }
  }
  return ctx == 0x77 ? 0 : 9;
}
static resize_car car = { .peek = reads, .poke = writes };
static void step_sound(void);
static void sound(u32 how, u32 ch, u32 rate, u32 bits, u32 kind)      /* as the library calls its table */
{
  static u32 what[5] __attribute__((aligned(16))); what[0] = 2; what[1] = rate; what[2] = bits; what[3] = 0; what[4] = kind;
  u32 at = *(u32 *)P(table + 0x18), r[14] = { client, 0x33, ch, how }; r[13] = (u32)(uintptr_t)what;
  if (how == READY) { *(u32 *)P(client + 0x40) = stream; *(u32 *)P(stream + 0x14) = lib + OWN_FILL; *(u32 *)P(stream + 0x18) = 0x77; }
  if (at == (u32)(uintptr_t)car_out) car_out(r[0], r[1], r[2], r[3], r[13]); else insound_goes_out(P(((u32 *)P(at))[2]), r);
}
static s16 *heard; static u32 nheard;
static void fetch(u32 frames)                          /* as the adapter fetches it, in pieces of any size */
{
  static u32 room; if (!room) room = low_room(1 << 16); int k = 0; static const u32 pieces[] = { 441, 1024, 7, 480, 1, 333, 2048 };
  while (frames) {
    u32 n = pieces[k++ % 7]; if (n > frames) n = frames;
    u32 at = *(u32 *)P(stream + 0x14), r[15] = { 1, 2, 3, room }; r[13] = n * 4; r[14] = 0x77;
    if (at == lib + OWN_FILL) car_fill(1, 2, 3, room, n * 4, 0x77); else { insound *p = P(((u32 *)P(at))[2]); u32 is = p->old_fill; p->old_fill = (u32)(uintptr_t)car_fill; if (insound_fills(p, r)) fails++; p->old_fill = is; }
    if (nheard + n < 1 << 20) { memcpy(heard + 2 * nheard, P(room), n * 4); nheard += n; }
    frames -= n;
  }
}
static void anew(void) { nheard = ncame = 0; }
static void looks(int n) { while (n--) { clock_is += 600; sound_look(&car); } }
static void step_sound(void) { fetch(2000); }
static double part(const s16 *w, u32 from, u32 n, int c, double hz) { double a = 0, b = 0; for (u32 i = 0; i < n; i++) { a += w[2 * (from + i) + c] * cos(2 * M_PI * hz * i / 44100); b += w[2 * (from + i) + c] * sin(2 * M_PI * hz * i / 44100); } return 2 * sqrt(a * a + b * b) / n / 32767; }
static double raised(int tone, double hz) { sound_choose(LOOK_TONE, tone); looks(1); tone_hz = hz; fetch(12000); looks(1); fetch(30000); anew(); fetch(44100); return 20 * log10(part(heard, 0, 44100, 0, hz) / level); }
static int near_to(double a, double b, double by) { if (fabs(a - b) <= by) return 1; printf("      %f is not %f\n", a, b); return 0; }
static int nearly(u32 n, int by) { for (u32 i = 0; i < 2 * n; i++) if (abs(heard[128 + i] - came[i]) > by) return 0; return 1; }      /* but for the dither */
static void put_file(const char *to, const void *from, u32 n) { FILE *f = fopen(to, "wb"); fwrite(from, 1, n, f); fclose(f); }
int main(int argc, char **argv)
{
  heard = malloc(4 << 20); lib = low_room(0x60000); client = low_room(4096); table = low_room(4096); stream = low_room(4096); *(u32 *)P(lib + CLIENT_IS) = client; *(u32 *)P(client + TABLE_IS) = table; *(u32 *)P(table + OUT_IS) = (u32)(uintptr_t)car_out; car.library = lib;
  looks(5); check("nothing is chosen: nothing is put there", *(u32 *)P(table + OUT_IS) == (u32)(uintptr_t)car_out && !sound_state);
  sound_choose(LOOK_TONE, 1); look[LOOK_TONE] = 1; looks(1); check("another library: it is left alone", sound_state == SOUND_OTHER && *(u32 *)P(table + OUT_IS) == (u32)(uintptr_t)car_out); sound_state = SOUND_OFF; checked = 1; look[LOOK_TONE] = 0;
  sound_choose(LOOK_WIDE, 1); looks(1); check("something is chosen: it is there, and waits for music", there && *(u32 *)P(table + OUT_IS) == AT(there, thunk[SOUND_OUT]) && sound_state == SOUND_WAITS && tries == 1 && flushed == 1); sound_choose(LOOK_WIDE, 0);
  insound *p = P(there); looks(1);
  sound(READY, 0, 44100, 16, KIND_MEDIA); sound(START, 0, 44100, 16, KIND_MEDIA); anew(); fetch(100); check("silence before the first", !heard[0] && !heard[127]); check("music begins: ours is in its stream, and the car's own function was asked both times", outs[0] == 1 && outs[1] == 1 && *(u32 *)P(stream + 0x14) == AT(there, thunk[SOUND_FILL]) && p->streams == 1);
  fetch(9000); looks(1); fetch(9000); anew(); music = 1; fetch(44100); looks(1); check("all of it off: each sample is as it came, 64 later", !memcmp(heard + 128, came, (44100 - 64) * 4) && !p->held); 
  music = 0; level = 0.1;
  check("Bass: 60 Hz is raised over 3000 Hz", near_to(raised(1, 60) - raised(1, 3000), 5.6, 0.9)); check("and the rest is hardly lowered: it is as loud as the original", raised(1, 3000) > -2.5); check("Warm: 12000 Hz is lowered", near_to(raised(2, 14000) - raised(2, 1000), -3, 0.8)); check("Voice: 2300 Hz over 100 Hz", raised(3, 2300) - raised(3, 100) > 5); check("Bright: 14000 Hz over 500 Hz", near_to(raised(4, 14000) - raised(4, 500), 5, 0.8)); check("Flat again: as it came", near_to(raised(0, 1000), 0, 0.02));
  { /* the profiles: what each is for */
    double a[TONES][4]; static const double HZ[] = { 45, 250, 1000, 14000 };
    for (int t = 5; t < TONE_MINE; t++) { for (int k = 0; k < 4; k++) a[t][k] = raised(t, HZ[k]); printf("      profile %2d: %5.1f %5.1f %5.1f %5.1f dB at 45, 250, 1000, 14000 Hz\n", t, a[t][0], a[t][1], a[t][2], a[t][3]); }
    check("Studio: a little more at both ends, less boom", a[5][0] - a[5][2] > 1 && a[5][1] - a[5][2] < -0.8 && a[5][3] - a[5][2] > 1); check("Signature: deep, clear, no boom", a[8][0] - a[8][2] > 4 && a[8][1] - a[8][2] < -0.5 && a[8][3] - a[8][2] > 2.5); check("Concert: soft highs", a[7][3] < a[7][2] && a[7][0] > a[7][2]);
    check("Deep bass: the most at the lowest", a[9][0] - a[9][2] > 5); check("Stage: the middle is in front", raised(6, 2000) - a[6][1] > 2); check("Night: less bass", a[10][0] - a[10][2] < -2);
  }
  { /* the owner's own five */
    static const double HZ[] = { 30, 250, 1000, 3500, 16000 }; int up = 1, down = 1, alone = 1;
    for (int b = 0; b < EQ_BANDS; b++) { double other = HZ[(b + 2) % 5]; sound_choose(LOOK_EQ + b, 6); double most = raised(TONE_MINE, HZ[b]), rest = raised(TONE_MINE, other); up &= near_to(most - rest, 6, 0.9); alone &= rest > -3.2; sound_choose(LOOK_EQ + b, 12); { double low = raised(TONE_MINE, HZ[b]), o = raised(TONE_MINE, other); down &= near_to(low - o, -6, 0.9); alone &= o > -0.6 && o < 4; } sound_choose(LOOK_EQ + b, 0); }
    check("My EQ: 6 up over the rest", up); check("6 down", down); check("and the others stay, but for the loudness", alone);
    check("all at 0: nothing is changed", near_to(raised(TONE_MINE, 60), 0, 0.02) && near_to(raised(TONE_MINE, 9000), 0, 0.02)); sound_choose(LOOK_EQ, 6); int now = told; raised(5, 1000); check("with another profile they do not count", chosen() == 5 && told != now); sound_choose(LOOK_EQ, 0);
    for (int b = 0; b < EQ_BANDS; b++) sound_choose(LOOK_EQ + b, 6); double was = level; level = 1; raised(TONE_MINE, 80); int top = 0; for (u32 i = 0; i < 88200; i++) if (abs(heard[i]) > top) top = abs(heard[i]); check("all at 6 up, as loud as can be: the limiter holds it", top <= 32767 && top > 20000 && p->held); level = was; for (int b = 0; b < EQ_BANDS; b++) sound_choose(LOOK_EQ + b, 0);
  }
  { /* as loud as the original, by ITU-R BS.1770, with noise that has the spectrum of pop music: all of it at once, and quiet enough for the limiter to rest */
    enum { N = 1 << 17 }; static double x[N]; static s16 a[2 * N], b[2 * N]; u32 dice = 99; static const double MUSIC[] = { -6, 0, 0, -2, -3, -5, -7, -10, -14, -20 }; double all = 0; memset(x, 0, sizeof x);
    for (int o = 0; o < 10; o++) for (int k = 0; k < 8; k++) { double f = 31.25 * pow(2, o + (k - 3.5) / 8), h = pow(10, MUSIC[o] / 20), ph = (dice = dice * 1664525 + 1013904223) / 4294967296. * 2 * M_PI; for (int i = 0; i < N; i++) x[i] += h * sin(2 * M_PI * f * i / 44100 + ph); } for (int i = 0; i < N; i++) all += x[i] * x[i]; all = sqrt(all / N);
    for (int i = 0; i < N; i++) a[2 * i] = a[2 * i + 1] = (s16)lrint(x[i] / all * 0.05 * 32767);
    int well = 1; for (int t = 1; t < TONES; t++) for (int l = 0; l < 3; l++) {
      static insound one; memset(&one, 0, sizeof one); if (t == TONE_MINE) { look[LOOK_EQ] = 5; look[LOOK_EQ + 1] = 9; look[LOOK_EQ + 4] = 4; } look[LOOK_TONE] = t; look[LOOK_LOUD] = l; looks(1); fetch(9000); looks(1); fetch(9000); looks(1);
      one.set[0] = p->set[p->wanted & 1]; one.rate = 44100; one.mix = one.gain = one.need = one.even_gain = ONE; memcpy(b, a, sizeof a); insound_run(&one, b, N);
      double e[2] = { 0 }; for (int w = 0; w < 2; w++) { const s16 *q = w ? b : a; double c1[5] = { 1.5308412300503478, -2.6509799951547297, 1.1690790799215869, -1.6636551132560204, 0.7125954280732254 }, c2[5] = { 1, -2, 1, -1.9891696736297957, 0.9891990357870394 }, s1[4] = { 0 }, s2[4] = { 0 };
        for (int i = 0; i < N; i++) { double v = q[2 * i], y = c1[0] * v + c1[1] * s1[0] + c1[2] * s1[1] - c1[3] * s1[2] - c1[4] * s1[3]; s1[1] = s1[0]; s1[0] = v; s1[3] = s1[2]; s1[2] = y; double z = c2[0] * y + c2[1] * s2[0] + c2[2] * s2[1] - c2[3] * s2[2] - c2[4] * s2[3]; s2[1] = s2[0]; s2[0] = y; s2[3] = s2[2]; s2[2] = z; if (i > 9000) e[w] += z * z; } }
      double is = 10 * log10(e[1] / e[0]), wants = 0.5 + (l == 1 ? 3 : l == 2 ? 5 : 0); if (!l) printf("      tone %2d: %+.2f dB beside the original\n", t, is); if (fabs(is - wants) > 0.7) { well = 0; printf("      tone %d, loud %d: %.2f and not %.2f\n", t, l, is, wants); }
    }
    check("each tone is as loud as the original, and Loud and Louder 3 and 5 dB over that", well); for (int i = 0; i < 5; i++) look[LOOK_EQ + i] = 0; look[LOOK_TONE] = look[LOOK_LOUD] = 0; looks(1); fetch(9000); looks(1); fetch(9000);
  }
  for (int k = 0; k < 3; k++) {      /* how clean, loud and quiet. 16 bits with dither can have 93 dB below the loudest there is, and no more */
    static const double AT[] = { 0.5, 0.1, 0.001 }; level = AT[k]; raised(1, 1000); double a = 0, b = 0, all = 0; for (u32 i = 0; i < 44100; i++) { a += heard[2 * i] * cos(2 * M_PI * 1000 * i / 44100); b += heard[2 * i] * sin(2 * M_PI * 1000 * i / 44100); } a *= 2. / 44100; b *= 2. / 44100;
    for (u32 i = 0; i < 44100; i++) { double e = heard[2 * i] - a * cos(2 * M_PI * 1000 * i / 44100) - b * sin(2 * M_PI * 1000 * i / 44100); all += e * e; } double db = 10 * log10(all / 44100 / (32767. * 32767 / 2)), third = part(heard, 0, 44100, 0, 3000), before = 10 * log10(1. / 12 / (32767. * 32767 / 2)); printf("      a tone at %.3f: noise and distortion at %.1f dB, the third overtone %.1f dB; 16 bits themselves have %.1f\n", level, db, 20 * log10(third + 1e-9), before);
    check("noise and distortion are at the limit of 16 bits", db < -92); check("and none of it is an overtone", 20 * log10(third + 1e-9) < -112);
  }
  { tone_hz = 30; level = 0.1; raised(1, 30); double a = 0, b = 0, all = 0, m = 0; for (u32 i = 0; i < 44100; i++) { a += heard[2 * i] * cos(2 * M_PI * 30 * i / 44100); b += heard[2 * i] * sin(2 * M_PI * 30 * i / 44100); m += heard[2 * i]; } a *= 2. / 44100; b *= 2. / 44100; m /= 44100; for (u32 i = 0; i < 44100; i++) { double e = heard[2 * i] - m - a * cos(2 * M_PI * 30 * i / 44100) - b * sin(2 * M_PI * 30 * i / 44100); all += e * e; } double db = 10 * log10(all / 44100 / (32767. * 32767 / 2)); printf("      30 Hz with Bass: %.1f dB\n", db); check("the lowest bass is as clean", db < -92 && fabs(m) < 0.1); }
  { /* the limiter */ level = 1; raised(1, 60); int top = 0, jump = 0; for (u32 i = 1; i < 44100; i++) { int a = abs(heard[2 * i]), j = abs(heard[2 * i] - heard[2 * i - 2]); if (a > top) top = a; if (j > jump) jump = j; } printf("      loudest %d, largest step %d, held %u\n", top, jump, p->held); check("as loud as can be, and more bass: nothing is cut off, and there is no click", top <= 32710 && top > 30000 && jump < 400 && p->held > 100); level = 0.1; }
  sound_choose(LOOK_TONE, 0); sound_choose(LOOK_WIDE, 2); music = 2; tone_hz = 700; fetch(12000); looks(1); fetch(20000); anew(); fetch(20000); check("Extra wide: what is the same on both sides is not touched", nearly(20000 - 64, 1));
  { music = 1; anew(); fetch(40000); double d0 = 0, d1 = 0, m0 = 0, m1 = 0; for (u32 i = 200; i < 39000; i++) { double a = came[2 * i] - came[2 * i + 1], b = heard[2 * i + 128] - heard[2 * i + 129], c = came[2 * i] + came[2 * i + 1], d = heard[2 * i + 128] + heard[2 * i + 129]; d0 += a * a; d1 += b * b; m0 += c * c; m1 += (c - d) * (c - d); }
    printf("      the difference: %.2f times, the sum changes by %.5f\n", sqrt(d1 / d0), sqrt(m1 / m0)); check("what differs is larger", sqrt(d1 / d0) > 1.4 && sqrt(d1 / d0) < 3); check("and both together are as before: in mono nothing is lost", sqrt(m1 / m0) < 0.001); }
  sound_choose(LOOK_WIDE, 0); sound_choose(LOOK_EVEN, 1); music = 0; tone_hz = 1000; double g[3]; for (int i = 0; i < 3; i++) { level = i == 0 ? 0.01 : i == 1 ? 0.1 : 0.9; fetch(20000); looks(1); fetch(120000); anew(); fetch(44100); g[i] = 20 * log10(part(heard, 0, 44100, 0, 1000) / level); }
  printf("      even: %.1f, %.1f, %.1f dB\n", g[0], g[1], g[2]); check("Even: quiet is raised, loud is lowered", near_to(g[0], 10.5, 1) && g[1] < g[0] && g[1] > g[2] && g[2] < 1 && g[2] > -2); check("so far it went well: that is noted", wells && !tries && !trying);
  if (argc > 1) {                                      /* for sound_arm.py: a state, what goes in, what comes out */
    char to[300]; static insound was; enum { N = 30000 }; static s16 in[2 * N]; look[LOOK_TONE] = 1; look[LOOK_WIDE] = 2; look[LOOK_EVEN] = 1; fetch(9000); looks(1);
    memcpy(&was, p, sizeof was); u32 dice = 7; for (int i = 0; i < 2 * N; i++) { dice = dice * 1664525 + 1013904223; in[i] = (s16)((int)(dice >> 16) - 32768) >> (i < N ? 0 : 4); } sprintf(to, "%s/state", argv[1]); put_file(to, &was, sizeof was); sprintf(to, "%s/in", argv[1]); put_file(to, in, sizeof in);
    insound_run(&was, in, N); sprintf(to, "%s/out", argv[1]); put_file(to, in, sizeof in); sprintf(to, "%s/after", argv[1]); put_file(to, &was, sizeof was); return 0;
  }
  { /* taps while it plays */ level = 0.5; int jump = 0; fetch(300); anew(); for (int i = 0; i < 24; i++) { sound_choose(LOOK_TONE, i & 1 ? TONE_MINE : i / 2); sound_choose(LOOK_EQ + i % 5, i % 13); sound_choose(LOOK_WIDE, i % 3); sound_choose(LOOK_LOUD, i % 3); sound_choose(LOOK_EVEN, i % 2); looks(1); fetch(9000); } for (u32 i = 1; i < nheard; i++) { int j = abs(heard[2 * i] - heard[2 * i - 2]); if (j > jump) jump = j; } printf("      largest step %d\n", jump); check("many taps while it plays: no click", jump < 6000); }
  look[LOOK_TONE] = look[LOOK_WIDE] = look[LOOK_LOUD] = 0; look[LOOK_EVEN] = 1; looks(1); fetch(9000); sound(2, 0, 0, 0, 0); sound(READY, 0, 48000, 16, KIND_MEDIA); sound(START, 0, 48000, 16, KIND_MEDIA); looks(2); fetch(9000); looks(1); check("48000 a second: the filters for that", told_rate == 48000 && p->set[p->now & 1].rate == 48000 && p->mix == ONE);
  u32 n = p->streams; sound(READY, 0, 16000, 16, 4); sound(START, 0, 16000, 16, 4); check("a call: not touched", p->streams == n && *(u32 *)P(stream + 0x14) == lib + OWN_FILL); looks(1); check("and the page can say so", sound_state == SOUND_OTHER_KIND); sound(READY, 0, 24000, 16, 5); sound(START, 0, 24000, 16, 5); check("Siri: not touched", p->streams == n);
  sound(READY, 0, 48000, 24, KIND_MEDIA); sound(START, 0, 48000, 24, KIND_MEDIA); check("24 bits: not touched", p->streams == n); u32 w = p->begun; sound(READY, 1, 24000, 16, 1); sound(START, 1, 24000, 16, 1); check("the voice of the directions: not touched", p->streams == n && p->begun == w);
  sound(READY, 0, 44100, 16, KIND_MEDIA); *(u32 *)P(stream + 0x14) = lib + 0x9999; sound(START, 0, 44100, 16, KIND_MEDIA); check("a stream that leads somewhere else: left alone", p->streams == n && *(u32 *)P(stream + 0x14) == lib + 0x9999);
  sound(READY, 0, 44100, 16, KIND_MEDIA); sound(START, 0, 44100, 16, KIND_MEDIA); looks(2); sound_end(&car); check("the app ends: the car's own function is back, and what plays goes on as it came", *(u32 *)P(table + OUT_IS) == (u32)(uintptr_t)car_out && !there); fetch(9000); anew(); fetch(9000); check("bit by bit", !memcmp(heard + 128, came, (9000 - 64) * 4));
  look[LOOK_TONE] = 1; proven = -1; looks(1); u32 first = there; *(u32 *)P(there + offsetof(insound, build)) ^= 1; there = 0; looks(1); check("one of another version is there: it is taken out, and not built upon", there && there != first && ((insound *)P(there))->old_out == (u32)(uintptr_t)car_out); u32 same = there; there = 0; looks(1); check("one of this version, from before: it goes on", there == same);
  proven = -1; wells = 0; tries = 1; there = 0; saves = 0; looks(1); check("the last run ended badly: all of it is off", sound_state == SOUND_FAILED && !look[LOOK_TONE] && !tries && saves == 1); sound_choose(LOOK_TONE, 2); looks(1); check("and a tap tries it anew", sound_state >= 0 && there);
  printf("%d checks, %d failed\n", checks, fails); return fails != 0;
}
