/* choices.c - how the owner wants the map between the gauges to be is still so at the next start of the app: the view, the arrival time, the compass and the place of CarPlay's icon bar, whether it is light or dark, and how the page looks. A file of an earlier version is shorter: the rest is as at the first start.
 * The rest has marks of its own: "Start map with the car" and the speed in resize.c, "Large text" there as well. The file and its form are those of Stormbreaker 0.1.12 (view/keep.c there), without what turns the display on. */
#include "unit.h"

#define CHOICES L"choices"
enum { FORM = '1', ONES = 44, BYTES = 1 + ONES, PATH_ROOM = 300 };      /* FORM, and one sign for each of KEPT, from '0' on. Another version of it gets another first byte */
static const int KEPT[ONES] = { LOOK_VIEW, LOOK_ARRIVAL, LOOK_COMPASS, LOOK_DOCK, LOOK_NIGHT, LOOK_MENU, LOOK_ACCENT, LOOK_PLAYER, LOOK_PLACE, LOOK_TONE, LOOK_WIDE, LOOK_EVEN, LOOK_CALLS, LOOK_POPS, LOOK_BAR, LOOK_NEXT, LOOK_RATE, LOOK_BREAK, LOOK_LINE, LOOK_BRIEF, LOOK_MIRROR, LOOK_FIRST, LOOK_TRIP, LOOK_TRIPS, LOOK_ROAD, LOOK_FORCE, LOOK_TIRES, LOOK_WARN, LOOK_FAST, LOOK_MIX, LOOK_TOP, LOOK_DIMS, LOOK_SONGS, LOOK_HELLO, LOOK_LARGE, LOOK_DESIGN, LOOK_EQ, LOOK_EQ + 1, LOOK_EQ + 2, LOOK_EQ + 3, LOOK_EQ + 4, LOOK_LOUD, LOOK_MIXED, LOOK_COVER };

static wchar_t *path(wchar_t *to, const wchar_t *more) { wsprintfW(to, L"%s%s%s", g_data, CHOICES, more); return to; }
static int read_file(const wchar_t *from, char is[BYTES + 1], DWORD *got)      /* 1: there is one, and it reads like ours */
{
  *got = 0;
  HANDLE h = CreateFileW(from, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
  if (h == INVALID_HANDLE_VALUE) return -1;
  int read = ReadFile(h, is, BYTES + 1, got, 0) != 0;
  CloseHandle(h);
  return read && *got >= 2 && *got <= BYTES && is[0] == FORM;
}
/* On the page's thread. Whole into a new file, which then takes the place of the old one: if the car goes off in the middle of it, one of the two is good. And read again: 1 only if all of it is there */
int choices_save(void)
{
  char is[BYTES] = { FORM }, again[BYTES + 1];
  wchar_t to[PATH_ROOM], fresh[PATH_ROOM];
  DWORD put = 0;
  for (int i = 0; i < ONES; i++) is[1 + i] = (char)('0' + look_is(KEPT[i]));
  HANDLE h = CreateFileW(path(fresh, L".new"), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
  if (h == INVALID_HANDLE_VALUE) { LOGE("[choices] they cannot be written, error %u", GetLastError()); return 0; }
  int ok = WriteFile(h, is, BYTES, &put, 0) && put == BYTES && FlushFileBuffers(h);
  CloseHandle(h);
  if (!ok) { LOGE("[choices] they may be lost, error %u", GetLastError()); DeleteFileW(fresh); return 0; }
  DeleteFileW(path(to, L""));
  if (!MoveFileW(fresh, to)) { LOGE("[choices] the new file cannot take the place of the old one, error %u", GetLastError()); return 0; }      /* it is found under its own name, too */
  return read_file(to, again, &put) == 1 && put == BYTES && !memcmp(is, again, BYTES);
}
void choices_load(void)                                /* before anything else runs */
{
  char is[BYTES + 1];
  wchar_t from[PATH_ROOM];
  DWORD got = 0, other = 0;
  int read = read_file(path(from, L""), is, &got);
  if (read != 1) { int is_new = read_file(path(from, L".new"), is, &other); if (is_new == 1) { read = 1; got = other; } }
  if (read == -1) return;                              /* the first start */
  if (!read) { LOGE("[choices] they cannot be read, %u bytes: all is as at the first start", got); return; }
  for (int i = 0; i < ONES && 1 + i < (int)got; i++) if (is[1 + i] != '0' + look_is(KEPT[i])) look_choose(KEPT[i], is[1 + i] - '0');      /* it refuses what is not one of the choices */
  /* What the car says was seen only while no music played, if "Also while music plays" was off, and nobody was told: a driver turned it on and saw nothing (2 January 2027). Since then it goes on with them. Once for those who had chosen before */
  if (!look_is(LOOK_MIXED)) { look_choose(LOOK_MIXED, 1); if (look_is(LOOK_TRIP) || look_is(LOOK_TRIPS) || look_is(LOOK_ROAD) || look_is(LOOK_FORCE) || look_is(LOOK_TIRES)) look_choose(LOOK_MIX, 1); }
}

