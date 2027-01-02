/* cover.c - a small picture out of a JPEG, for the song's cover in player.c. Only as much of the format as that needs, written from its description (ITU-T T.81): each square of 8 x 8 dots begins with a number for its mean, and a picture of
 * those means, an eighth as large, is more than the 32 dots that the line has room for. So the rest of each square is only passed over. Usual and progressive ones, grey or in colour. What comes in is from outside: nothing of it is
 * believed, every read ends at its end, and every write is within its room. Nothing of the unit: tests/cover_test.c runs it on a PC */
#include "cover.h"

typedef unsigned char u8; typedef unsigned short u16; typedef unsigned u32;
enum { PARTS = 3, TABLES = 4, MOST_SQUARES = COVER_SQUARES };
typedef struct { u16 first[17], last[17]; short from[17]; u8 value[256]; int there; } codes;      /* of each length: the first code, one behind the last one, and where its values begin */
typedef struct { int id, across, down, scale, dc, ac, wide, high, mean, had; short *at; } part;      /* wide, high: in squares; mean: the last one */
typedef struct { const u8 *at, *end; u32 bits; int has, over; } bits_of;      /* over: so many bits were wanted behind the end, or behind a mark */

static u8 next_byte(bits_of *b)
{
  if (b->at >= b->end) { b->over++; return 0; }
  u8 v = *b->at;
  if (v != 0xFF) { b->at++; return v; }
  if (b->at + 1 < b->end && !b->at[1]) { b->at += 2; return 0xFF; }
  b->over++;                                           /* a mark: it stays there */
  return 0;
}
static u32 take(bits_of *b, int n)
{
  if (!n) return 0;
  while (b->has < n) { b->bits = b->bits << 8 | next_byte(b); b->has += 8; }
  b->has -= n;
  return b->bits >> b->has & ((1u << n) - 1);
}
static int code(bits_of *b, const codes *c)            /* -1: there is no such one */
{
  u32 v = 0;
  for (int n = 1; n <= 16; n++) { v = v << 1 | take(b, 1); if (v < c->last[n] && v >= c->first[n]) return c->value[(c->from[n] + (int)(v - c->first[n])) & 255]; }
  return -1;
}
static int signed_of(u32 v, int n) { return n && v < 1u << (n - 1) ? (int)v - (1 << n) + 1 : (int)v; }
static int tables(const u8 *p, u32 n, codes dc[TABLES], codes ac[TABLES])
{
  while (n >= 17) {
    int which = p[0] & 15, all = 0;
    if (which >= TABLES || p[0] >> 4 > 1) return 0;
    codes *c = p[0] >> 4 ? &ac[which] : &dc[which];
    u32 v = 0;
    for (int i = 1; i <= 16; i++) { c->from[i] = (short)all; c->first[i] = (u16)v; v += p[i]; all += p[i]; if (all > 256 || v > 1u << i || v > 65535) return 0; c->last[i] = (u16)v; v <<= 1; }
    if (17u + (u32)all > n) return 0;
    for (int i = 0; i < all; i++) c->value[i] = p[17 + i];
    c->there = 1;
    p += 17 + all; n -= 17u + (u32)all;
  }
  return n == 0;
}
static int square(bits_of *b, part *p, const codes *dc, const codes *ac, int low, int *mean)      /* ac: 0, if this pass has the means alone */
{
  int n = code(b, dc);
  if (n < 0 || n > 15) return 0;
  p->mean += signed_of(take(b, n), n);
  *mean = p->mean * (1 << low);
  if (!ac) return 1;
  for (int k = 1; k < 64; k++) {
    int v = code(b, ac);
    if (v < 0) return 0;
    if (!(v & 15)) { if (v != 0xF0) break; k += 15; continue; }
    k += v >> 4; take(b, v & 15);
  }
  return 1;
}
static void put_mean(part *p, int x, int y, int mean) { if (x < p->wide && y < p->high) { int v = mean / 8 + 128; p->at[y * MOST_SQUARES + x] = (short)(v < 0 ? 0 : v > 255 ? 255 : v); } }
static int near(const part *p, int x, int y) { return p->at[(y < 0 ? 0 : y >= p->high ? p->high - 1 : y) * MOST_SQUARES + (x < 0 ? 0 : x >= p->wide ? p->wide - 1 : x)]; }
static int value_at(const part *p, int x, int y)       /* in 256ths of a square, softly between the middles of four */
{
  x -= 128; y -= 128;
  int a = x >> 8, b = y >> 8, u = x & 255, v = y & 255;
  return ((near(p, a, b) * (256 - u) + near(p, a + 1, b) * u) * (256 - v) + (near(p, a, b + 1) * (256 - u) + near(p, a + 1, b + 1) * u) * v) >> 16;
}
static u32 fit(int v) { return v < 0 ? 0 : v > 255 ? 255 : (u32)v; }
static void small(const part *p, int parts, int across, int down, int wide, int high, u32 *to)      /* what is in its middle, if it is no square */
{
  enum { PER = 4 };
  int side = wide < high ? wide : high, from_x = (wide - side) / 2, from_y = (high - side) / 2;
  for (int y = 0; y < COVER; y++) for (int x = 0; x < COVER; x++) {
    int sum[PARTS] = { 0, 0, 0 };
    for (int k = 0; k < PER * PER; k++) {
      int dx = from_x * 32 + (2 * (x * PER + k % PER) + 1) * side * 16 / (COVER * PER), dy = from_y * 32 + (2 * (y * PER + k / PER) + 1) * side * 16 / (COVER * PER);      /* in 32nds of a dot, so 256ths of a square of 8 */
      for (int i = 0; i < parts; i++) sum[i] += value_at(&p[i], dx * p[i].across / across, dy * p[i].down / down);
    }
    int l = sum[0] / (PER * PER), cb = parts == 3 ? sum[1] / (PER * PER) - 128 : 0, cr = parts == 3 ? sum[2] / (PER * PER) - 128 : 0;
    to[y * COVER + x] = 0xFF000000 | fit(l + 359 * cr / 256) << 16 | fit(l - (88 * cb + 183 * cr) / 256) << 8 | fit(l + 454 * cb / 256);
  }
}
int cover_decode(const u8 *d, u32 n, short *room, u32 *to)
{
  static codes dc[TABLES], ac[TABLES];                 /* one at a time */
  part p[PARTS];
  int first_of[TABLES] = { 0, 0, 0, 0 }, parts = 0, wide = 0, high = 0, across = 1, down = 1, in_steps = 0, every = 0;
  u32 at = 2;
  if (n < 4 || d[0] != 0xFF || d[1] != 0xD8) return 0;
  for (int i = 0; i < TABLES; i++) dc[i].there = ac[i].there = 0;
  while (at + 4 <= n) {
    if (d[at] != 0xFF) { at++; continue; }
    int mark = d[at + 1];
    if (mark == 0xFF || !mark || (mark >= 0xD0 && mark <= 0xD8) || mark == 1) { at += mark == 0xFF ? 1 : 2; continue; }
    if (mark == 0xD9) return 0;
    u32 size = (u32)d[at + 2] << 8 | d[at + 3];
    if (size < 2 || at + 2 + size > n) return 0;
    const u8 *s = d + at + 4;
    at += 2 + size; size -= 2;
    if (mark == 0xC4) { if (!tables(s, size, dc, ac)) return 0; }
    else if (mark == 0xDB) {
      while (size) { u32 one = s[0] >> 4 ? 129 : 65; if (size < one || (s[0] & 15) >= TABLES) return 0; first_of[s[0] & 15] = s[0] >> 4 ? s[1] << 8 | s[2] : s[1]; s += one; size -= one; }
    } else if (mark == 0xDD) { if (size < 2) return 0; every = s[0] << 8 | s[1]; }
    else if (mark == 0xC0 || mark == 0xC1 || mark == 0xC2) {
      if (parts || size < 6 || s[0] != 8) return 0;
      high = s[1] << 8 | s[2]; wide = s[3] << 8 | s[4]; parts = s[5]; in_steps = mark == 0xC2;
      if ((parts != 1 && parts != 3) || size < 6u + 3u * (u32)parts || wide < COVER || high < COVER) return 0;
      for (int i = 0; i < parts; i++) {
        const u8 *o = s + 6 + 3 * i;
        p[i] = (part){ .id = o[0], .across = o[1] >> 4, .down = o[1] & 15, .scale = o[2], .at = room + i * MOST_SQUARES * MOST_SQUARES };
        if (p[i].across < 1 || p[i].across > 4 || p[i].down < 1 || p[i].down > 4 || o[2] >= TABLES) return 0;
        if (p[i].across > across) across = p[i].across;
        if (p[i].down > down) down = p[i].down;
      }
      if (parts == 1) p[0].across = p[0].down = across = down = 1;
      for (int i = 0; i < parts; i++) {
        p[i].wide = (wide * p[i].across + 8 * across - 1) / (8 * across); p[i].high = (high * p[i].down + 8 * down - 1) / (8 * down);
        if (p[i].wide > MOST_SQUARES || p[i].high > MOST_SQUARES) return 0;
      }
    } else if (mark >= 0xC3 && mark <= 0xCF) return 0;      /* kinds that nobody uses */
    else if (mark == 0xDA) {
      if (!parts || size < 1) return 0;
      int many = s[0], which[PARTS];
      if (many < 1 || many > parts || size < 4u + 2u * (u32)many) return 0;
      for (int i = 0; i < many; i++) {
        which[i] = -1;
        for (int k = 0; k < parts; k++) if (p[k].id == s[1 + 2 * i]) which[i] = k;
        for (int k = 0; k < i; k++) if (which[k] == which[i]) return 0;
        if (which[i] < 0) return 0;
        part *o = &p[which[i]];
        o->dc = s[2 + 2 * i] >> 4; o->ac = s[2 + 2 * i] & 15; o->mean = 0;
        if (o->dc >= TABLES || o->ac >= TABLES) return 0;
      }
      const u8 *t = s + 1 + 2 * many;
      int low = t[2] & 15, means = !in_steps || (!t[0] && !(t[2] >> 4));      /* of several passes, the first one over the means is enough */
      if (low > 13) return 0;
      if (means) {
        for (int i = 0; i < many; i++) if (!dc[p[which[i]].dc].there || (!in_steps && !ac[p[which[i]].ac].there)) return 0;
        bits_of b = { d + at, d + n, 0, 0, 0 };
        int alone = many == 1;
        part *o = &p[which[0]];
        int rows = alone ? o->high : (high + 8 * down - 1) / (8 * down), to_right = alone ? o->wide : (wide + 8 * across - 1) / (8 * across), left = every;
        for (int y = 0; y < rows; y++) for (int x = 0; x < to_right; x++) {
          if (every && !left) {
            b.has = 0; b.bits = 0;
            while (b.at + 1 < b.end && !(b.at[0] == 0xFF && b.at[1] >= 0xD0 && b.at[1] <= 0xD7)) { if (b.at[0] == 0xFF && b.at[1] && b.at[1] != 0xFF) return 0; b.at++; }
            if (b.at + 1 >= b.end) return 0;
            b.at += 2; left = every;
            for (int i = 0; i < many; i++) p[which[i]].mean = 0;
          }
          left--;
          for (int i = 0; i < many; i++) {
            part *q = &p[which[i]];
            int a = alone ? 1 : q->across, e = alone ? 1 : q->down;
            for (int k = 0; k < a * e; k++) {
              int mean;
              if (!square(&b, q, &dc[q->dc], in_steps ? 0 : &ac[q->ac], low, &mean) || b.over > 8 || mean > 1 << 14 || mean < -(1 << 14)) return 0;
              put_mean(q, x * a + k % a, y * e + k / a, mean * first_of[q->scale]);
            }
          }
        }
        for (int i = 0; i < many; i++) p[which[i]].had = 1;
        at = (u32)(b.at - d);
        int all = 1;
        for (int i = 0; i < parts; i++) all &= p[i].had;
        if (all) { small(p, parts, across, down, wide, high, to); return 1; }
      }
    }
  }
  return 0;
}
