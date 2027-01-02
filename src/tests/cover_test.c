/* cover_test.c - view/cover.c on a PC: "cover_test picture.jpg" writes what it makes of it; "cover_test" alone breaks pictures in every way and looks whether it stays in its room. tests/cover_test.py runs both */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../view/cover.h"
static unsigned char d[1 << 20]; static unsigned n;
int main(int argc, char **argv)
{
  static short room[COVER_ROOM]; unsigned to[COVER * COVER];
  FILE *f = fopen(argv[1], "rb"); if (!f) return 2;
  n = (unsigned)fread(d, 1, sizeof d, f); fclose(f);
  if (argc == 3) { if (!cover_decode(d, n, room, to)) return 1; f = fopen(argv[2], "wb"); fwrite(to, 1, sizeof to, f); fclose(f); return 0; }
  int good = 0, kept = 1; srand(4);
  for (int i = 0; i < 4000; i++) {                     /* each in a room of just its size, so that a step beyond is found */
    unsigned m = i % 3 ? n : (unsigned)rand() % n; unsigned char *e = malloc(m ? m : 1); memcpy(e, d, m);
    for (int k = i % 7; k && m; k--) e[i % 2 ? (unsigned)rand() % (m < 700 ? m : 700) : (unsigned)rand() % m] = (unsigned char)rand();
    for (int k = 0; k < COVER * COVER; k++) to[k] = 7;
    int is = cover_decode(e, m, room, to); good += is; if (!is) for (int k = 0; k < COVER * COVER; k++) kept &= to[k] == 7;
    free(e);
  }
  printf("%d of 4000 broken ones still gave a picture\n", good);
  return kept ? 0 : 3;
}
