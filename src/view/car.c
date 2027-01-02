/* car.c - what the car says about itself, for the line on the driver display: range and fuel use, tires, doors; and how it moves: the trip, the road, what is felt of it. It is only read.
 *
 * The unit has this ready for each app. Its QtVictoriaIF.dll, which Qt's part of the unit loads into every app anyway, keeps the last values in memory that all programs share, and gives a copy of them. The calls, the places, the units,
 * what is no value, and how the movement is worked out are from Stormbreaker 0.3.1 (view/car.c there, by mazzarin, GPL), which found them in the files of an IHU 3.0 and saw them in a car. What is made of them here is ours.
 *
 * Nothing of it is touched before the owner turns something on that needs it. A mark is on the disk while the unit is asked for the first time: if the app dies there, it asks nothing the next time.
 *
 * The movement comes from the unit's GPS receiver, which gives the place, too. All that is asked of it is whether there is one: it is not kept and never written down, and if the app dies meanwhile, the note of that has no registers and no
 * stack (log.c, log_private). */
#include "unit.h"

#define TRIED L"car-try"
#define TRIED_GPS L"car-gps"
enum { DOORS_ALL = 5, TIRES = 4 };                     /* DOORS_ALL: with the tailgate. Driver, front passenger, behind the driver, behind the passenger, tailgate; front left, front right, rear left, rear right */
typedef struct { u8 door[DOORS_ALL], window[4], roof, climate[2], air, spare; } parts;
typedef struct { int light; u8 night, tire[4]; int fuel_unit, speed_unit, way_unit, fuel, speed, fuel_now, way; } values;      /* a copy of the unit's own structure */
typedef char sizes[sizeof(values) == 0x28 && __builtin_offsetof(values, fuel_unit) == 0xC && sizeof(parts) == 0xE ? 1 : -1];
enum { LITERS_100, KM_LITER, MPG_UK, MPG_US, FUEL_UNITS };
static const int FUEL_MOST[FUEL_UNITS] = { 1000, 1000, 2825, 2352 };      /* in tenths; what is above is no value */
enum { WAY_MOST = 3000, CAR_LOOK_MS = 1000 };
static void *self, *(*get)(void *self, values *), *(*get_more)(void *self, parts *);
static int state;                                      /* 0: not asked yet, 1: it answers, -1: it does not */
volatile char car_lines[SAYS_ALL][64];
static void say(int which, const char *text)           /* another thread reads it: it is empty while it changes */
{
  volatile char *to = car_lines[which];
  int n = 0;
  while (n < 63 && text[n] && to[n] == text[n]) n++;
  if (n == 63 || to[n] == text[n]) return;
  to[0] = 0; __sync_synchronize();
  for (n = 1; text[0] && n < 63 && text[n]; n++) to[n] = text[n];
  to[text[0] ? n : 0] = 0; __sync_synchronize();
  to[0] = text[0];
}

static int car_text(char *to, u32 room, const values *v)      /* 0: there is nothing that can be right */
{
  static const char *const UNIT[FUEL_UNITS] = { "L/100 km", "km/L", "mpg", "mpg" };
  int most = v->fuel_unit >= 0 && v->fuel_unit < FUEL_UNITS ? FUEL_MOST[v->fuel_unit] : 0, fuel = v->fuel > 0 && v->fuel <= most ? v->fuel : 0, way = (v->way_unit == 0 || v->way_unit == 1) && v->way > 0 && v->way <= WAY_MOST ? v->way : 0;
  const char *far = v->way_unit == 1 ? "mi" : "km";
  to[0] = 0;
  if (way && fuel) fmt(to, room, "Range %d %s    %d.%d %s", way, far, fuel / 10, fuel % 10, UNIT[v->fuel_unit]);
  else if (way) fmt(to, room, "Range %d %s", way, far);
  else if (fuel) fmt(to, room, "%d.%d %s", fuel / 10, fuel % 10, UNIT[v->fuel_unit]);
  return to[0] != 0;
}
static int begins(void)
{
  if (carplay_marked(TRIED)) { LOGE("[vehicle] an earlier run ended while it asked the unit for the car's values: not this time"); carplay_mark(TRIED, 0); return -1; }
  if (!carplay_mark(TRIED, 1)) return -1;
  box_step("the unit is asked what the car says about itself");
  HANDLE dll = dll_load("QtVictoriaIF.dll");
  void *(*instance)(void) = dll_function(dll, "?GetInstance@QVICIFCarSignal@@SAPAV1@XZ");
  void (*init)(void *) = dll_function(dll, "?Initialize@QVICIFCarSignal@@QAAXXZ");      /* does nothing if it was done before */
  get = dll_function(dll, "?GetInfo@QVICIFCarSignal@@QBA?AUQVICIF_CarSignal_Info@@XZ");
  get_more = dll_function(dll, "?GetInfoExtension@QVICIFCarSignal@@QBA?AUQVICIF_CarSignal_Info_Extension@@XZ");      /* the doors; it may be missing */
  int can = instance && init && get && (self = instance()) != 0;
  if (can) { values v; memset(&v, 0, sizeof v); init(self); get(self, &v); LOG("[vehicle] it answers: units %d %d, average %d, now %d, to empty %d", v.fuel_unit, v.way_unit, v.fuel, v.fuel_now, v.way); }
  else LOGE("[vehicle] this unit has no such values for us");
  carplay_mark(TRIED, 0);
  return can ? 1 : -1;
}
/* ---- the tires, the doors, and what is to be told ---- */
enum { TIRE_LEAST = 40, TIRE_MOST = 180, TIRE_LOW = 72, TIRE_LESS = 80, TIRE_SURE = 60 };      /* in steps of 2.5 kPa: 100 to 450 kPa are values. Low: below 180 kPa (26 psi), or less than 80 % of the fullest one; and so for a minute */
enum { NIBBLE_MOST = 14, DOOR_SURE = 5 };              /* a door has four bits in the car's message, and all of them set says nothing; seconds */
static int psi(int v) { return (v * 3626 + 5000) / 10000; }
static int tires_text(char *to, int room, const u8 t[TIRES], int miles)      /* 0: not all four say something */
{
  to[0] = 0;
  for (int i = 0; i < TIRES; i++) if (t[i] < TIRE_LEAST || t[i] > TIRE_MOST) return 0;
  if (miles) fmt(to, room, "FL %d   FR %d   RL %d   RR %d psi", psi(t[0]), psi(t[1]), psi(t[2]), psi(t[3]));
  else { int b[TIRES]; for (int i = 0; i < TIRES; i++) b[i] = (t[i] + 2) / 4; fmt(to, room, "FL %d.%d  FR %d.%d  RL %d.%d  RR %d.%d", b[0] / 10, b[0] % 10, b[1] / 10, b[1] % 10, b[2] / 10, b[2] % 10, b[3] / 10, b[3] % 10); }
  return 1;
}
static int tire_low(const u8 t[TIRES])                 /* which one, or -1 */
{
  int most = 0, low = -1;
  for (int i = 0; i < TIRES; i++) { if (t[i] < TIRE_LEAST || t[i] > TIRE_MOST) return -1; if (t[i] > most) most = t[i]; }
  for (int i = 0; i < TIRES; i++) if ((t[i] < TIRE_LOW || t[i] * 100 < most * TIRE_LESS) && (low < 0 || t[i] < t[low])) low = i;
  return low;
}
/* Which door is open; -1: none, or it is not known. Nobody has written down which number a closed one has: it is the one that all five are like, or four of them until that has been so once. All of them 0 is what the unit has before the
 * car has said anything */
static int shut_is = -1, shut_sure;
static int door_open(const u8 door[DOORS_ALL])
{
  for (int i = 0; !shut_sure && i < 2; i++) {          /* the value of four is among the first two */
    int like = 0;
    for (int k = 0; k < DOORS_ALL; k++) like += door[k] == door[i];
    if (door[i] <= NIBBLE_MOST && (like == DOORS_ALL ? door[i] : like == DOORS_ALL - 1 && shut_is < 0)) { shut_is = door[i]; shut_sure = like == DOORS_ALL; }
  }
  if (shut_is < 0) return -1;
  for (int k = DOORS_ALL - 1; k >= 0; k--) if (door[k] != shut_is && door[k] && door[k] <= NIBBLE_MOST) return k;
  return -1;
}

/* ---- how it moves. The unit gives each app what its GPS receiver says: QVICIFLocation, with one function of ours that it calls. The speed in cm a second, the direction in tenths of a degree, the height in meters ---- */
enum { SPEED_FASTEST = 10000, HEIGHT_LEAST = -500, HEIGHT_MOST = 9000, ROUND = 3600, SLOW = 200, FIX_SOONEST = 200, FIX_LATEST = 3000, SILENT_MS = 5000, TRY_MS = 10000, SAME_MS = 1300 };      /* SAME: after that the same values are new ones: the car goes on as before */
enum { HOUR_S = 3600, CLOCK_OFF = 700, FIX_LEAST = 4, SKY_MOST = 128, ONE_G = 981, RADIAN = 573, GPS_LINES = 5 };      /* the receiver's own clock says how far two values are apart. cm/s2; tenths of a degree */
enum { WAY_STEP = 300, WAY_ENTRIES = 64, SLOPE_WAY = 15000, SLOPE_STEEPEST = 400 };      /* the slope is that of the last 150 m, in cm, as the height comes in whole meters */
enum { STANDS_MS = 1800000 };                          /* half an hour without moving: the next trip */
typedef struct { u8 number; signed char up; short around; u8 level, more; } satellite;
static struct { volatile u32 count, at, spoke; volatile int anew, speed, turn, height, heard, listed, place, clock; } fix;      /* the unit calls from a thread of its own */
static struct { int speed, turn, known, clock, last, ways, beyond; u32 seen, at, good; struct { int way, height; } way[WAY_ENTRIES]; } drive;
static struct { int speaks, speed, direction, height, slope, slope_known, side, ahead, most; } moves;      /* direction: from 1 on, 0 not known; side, ahead: hundredths of g, to the right, and forward when it brakes */
static struct { u32 begun, moved_at; u32 cm; } trip;
static int much(int v) { return v < 0 ? -v : v; }
static void *stays_here(void *me, int how) { (void)how; return me; }      /* it is ours: nobody else frees it */
static void on_fix(void *me, int east, int north, int turn_height, int speed_date, int time, int more, const satellite *s, int n)
{
  static int had[4];
  (void)me; (void)more;
  int heard = 0;
  u32 now = GetTickCount();
  if (n > SKY_MOST) n = 0;                             /* no list */
  for (int i = 0; s && i < n; i++) heard += s[i].level > 0;
  int place = east || north, is[] = { time, speed_date, turn_height, place * 2 + (n <= 0 || heard >= FIX_LEAST) };
  int again = !fix.anew && !memcmp(had, is, sizeof had);
  fix.spoke = now;
  if (again && now - fix.at < SAME_MS) return;
  memcpy(had, is, sizeof had);
  fix.turn = (short)turn_height; fix.height = turn_height >> 16; fix.speed = (short)speed_date; fix.heard = heard; fix.listed = n; fix.place = place; fix.at = now; fix.anew = 0;
  fix.clock = (int)(((u32)time >> 16 & 0xFF) * 60 + ((u32)time >> 24));
  __atomic_add_fetch(&fix.count, 1, __ATOMIC_SEQ_CST);
}
static void *const FIX[] = { (void *)stays_here, (void *)on_fix };      /* an object of ours with one function */
static struct { void *const *methods; int found, on; u32 since; void *it; char (*set_)(void *, void *), (*off_)(void *), (*ask_)(void *, char); } gps = { FIX, 0, 0, 0, 0, 0, 0, 0 };
static void gps_proven(void) { if (gps.since) { gps.since = 0; carplay_mark(TRIED_GPS, 0); } }
static void gps_ends(void)
{
  if (!gps.on) return;
  gps.on = 0;
  gps.ask_(gps.it, 0); gps.off_(gps.it);
  gps_proven(); keep_private(PRIVATE_PLACE, 0);
  memset(&drive, 0, sizeof drive); memset(&moves, 0, sizeof moves);
  LOG("[vehicle] the GPS receiver is not asked any more");
}
static void gps_begins(u32 now)
{
  if (gps.on || gps.found < 0) return;
  if (!gps.found) {
    if (carplay_marked(TRIED_GPS)) { LOGE("[vehicle] an earlier run ended soon after it asked for the values of the GPS receiver: not this time"); carplay_mark(TRIED_GPS, 0); gps.found = -1; return; }
    HANDLE dll = dll_load("QtVictoriaIF.dll");
    void *(*instance)(void) = dll_function(dll, "?GetInstance@QVICIFLocation@@SAPAV1@XZ");
    void (*init)(void *) = dll_function(dll, "?Initialize@QVICIFLocation@@QAAXXZ");
    gps.set_ = dll_function(dll, "?SetOnEventCallback@QVICIFLocation@@QAA_NPAVAbstractCallback@@@Z"); gps.off_ = dll_function(dll, "?SetOffEventCallback@QVICIFLocation@@QAA_NXZ"); gps.ask_ = dll_function(dll, "?RequestGNSSData@QVICIFLocation@@QBA_N_N@Z");
    gps.found = instance && init && gps.set_ && gps.off_ && gps.ask_ && (gps.it = instance()) != 0 ? 1 : -1;
    if (gps.found > 0) init(gps.it); else { LOGE("[vehicle] this unit has no values of the GPS receiver for us"); return; }
  }
  if (!carplay_mark(TRIED_GPS, 1)) return;
  keep_private(PRIVATE_PLACE, 1);
  gps.since = now | 1; drive.seen = fix.count; fix.spoke = now; fix.anew = 1;
  if (!gps.set_(gps.it, &gps.methods)) { LOGE("[vehicle] the unit does not take our function for the GPS receiver"); gps_proven(); keep_private(PRIVATE_PLACE, 0); gps.found = -1; return; }
  gps.on = 1;
  if (!gps.ask_(gps.it, 1)) LOGE("[vehicle] the unit did not take the wish for the values of the GPS receiver");
}
static void take_slope(int height, int moved, int goes_on)
{
  if (!goes_on) drive.ways = drive.beyond = moves.slope_known = 0;
  drive.beyond += moved;
  if (drive.ways && drive.beyond < WAY_STEP) return;
  drive.last = (drive.last + 1) % WAY_ENTRIES;
  drive.way[drive.last].way = drive.beyond; drive.way[drive.last].height = height;
  drive.beyond = 0;
  if (drive.ways < WAY_ENTRIES) drive.ways++;
  int far = 0, i = 0;
  for (; i < drive.ways - 1 && far < SLOPE_WAY; i++) far += drive.way[(drive.last - i + WAY_ENTRIES) % WAY_ENTRIES].way;
  int slope = far < SLOPE_WAY ? 0 : (height - drive.way[(drive.last - i + WAY_ENTRIES) % WAY_ENTRIES].height) * 100 * 1000 / far;
  moves.slope_known = far >= SLOPE_WAY && much(slope) <= SLOPE_STEEPEST;      /* no road is steeper: the receiver has corrected the height */
  moves.slope = slope;
}
static void take_trip(int speed, int moved, u32 at)
{
  if (trip.begun && at - trip.moved_at >= STANDS_MS) memset(&trip, 0, sizeof trip);
  if (speed < SLOW) return;
  if (!trip.begun) trip.begun = at | 1;
  trip.moved_at = at; trip.cm += (u32)moved;
}
static void no_fix(void) { moves.speaks = 0; moves.direction = moves.side = moves.ahead = 0; drive.known = 0; }      /* until the next word the car may have turned */
static void take_fix(u32 now)
{
  static int lines;
  u32 count = fix.count;
  if (count == drive.seen) {
    if (gps.since && (int)(now - gps.since) > TRY_MS) gps_proven();
    if ((int)(now - fix.spoke) > SILENT_MS) no_fix();
    return;
  }
  int speed = fix.speed, turn = fix.turn, height = fix.height, clock = fix.clock, heard = fix.heard;
  u32 at = fix.at;
  drive.seen = count;
  if (lines < GPS_LINES) { lines++; LOG("[vehicle] GPS: speed %d, direction %d, height %d; %d satellites heard, a place: %s", speed, turn, height, heard, fix.place ? "yes" : "no"); }
  gps_proven();
  if (!fix.place || (fix.listed > 0 && heard < FIX_LEAST) || speed < 0 || speed > SPEED_FASTEST || turn < 0 || turn > ROUND || height < HEIGHT_LEAST || height > HEIGHT_MOST) { no_fix(); return; }
  int by_clock = (clock - drive.clock + HOUR_S) % HOUR_S * 1000, took = (int)(at - drive.at);
  if (by_clock && much(by_clock - took) <= CLOCK_OFF) took = by_clock;
  int follows = drive.known && took >= FIX_SOONEST && took <= FIX_LATEST, both = follows && speed >= SLOW && drive.speed >= SLOW, round = both ? turn - drive.turn : 0;      /* a car that stands has no direction */
  if (round > ROUND / 2) round -= ROUND; else if (round < -ROUND / 2) round += ROUND;
  int moved = follows ? (speed + drive.speed) / 2 * took / 1000 : 0, turning = follows ? round * 1000 / took : 0;
  moves.speaks = 1; moves.speed = speed; moves.height = height;
  if (speed >= SLOW) moves.direction = turn + 1;
  moves.ahead = follows ? (drive.speed - speed) * 1000 / took * 100 / ONE_G : 0;
  moves.side = turning * (speed / 10) / RADIAN * 1000 / ONE_G;
  if (much(moves.side) <= 150 && much(moves.ahead) <= 150) { int m = much(moves.side) > much(moves.ahead) ? much(moves.side) : much(moves.ahead); if (m > moves.most) moves.most = m; } else moves.side = moves.ahead = 0;      /* no such car does more: the receiver has corrected itself */
  take_slope(height, moved, follows);
  take_trip(speed, moved, at);
  drive.speed = speed; drive.turn = turn; drive.clock = clock; drive.at = at; drive.good = now; drive.known = 1;
}
static int fast_of(int cm_s, int miles) { return miles ? (cm_s * 2237 + 50000) / 100000 : (cm_s * 36 + 500) / 1000; }
static void trip_text(char *to, int room, u32 now, int miles)
{
  to[0] = 0;
  if (!trip.begun) { if (moves.speaks) fmt(to, room, "Trip starts when you drive"); return; }
  u32 s = (now - trip.begun) / 1000, m = trip.cm / 100, tenths = miles ? trip.cm / 16093 : trip.cm / 10000;
  int mean = s && m < 1900000 ? (int)(miles ? m * 2237 / 1000 / s : m * 36 / 10 / s) : 0;
  fmt(to, room, "Trip %u:%02u    %u.%u %s    %d %s", s / 3600, s / 60 % 60, tenths / 10, tenths % 10, miles ? "mi" : "km", mean, miles ? "mph" : "km/h");
}
static void road_text(char *to, int room, int miles)
{
  static const char *const WHERE[] = { "N", "NE", "E", "SE", "S", "SW", "W", "NW" };
  char hill[24] = "";
  int s = moves.slope < 0 ? (5 - moves.slope) / 10 : (moves.slope + 5) / 10;
  to[0] = 0;
  if (!moves.speaks) return;
  if (moves.slope_known) { if (s) fmt(hill, sizeof hill, "    %s %d%%", moves.slope > 0 ? "Uphill" : "Downhill", s); else fmt(hill, sizeof hill, "    Flat"); }
  fmt(to, room, "%s%s%d %s%s", moves.direction ? WHERE[(moves.direction - 1 + 225) / 450 % 8] : "", moves.direction ? "    " : "", miles ? moves.height * 3281 / 1000 : moves.height, miles ? "ft" : "m", hill);
}
static void force_text(char *to, int room)
{
  enum { LEAST = 4 };
  char side[16] = "", ahead[20] = "";
  to[0] = 0;
  if (!moves.speaks) return;
  int a = much(moves.side), b = much(moves.ahead);
  if (a >= LEAST) fmt(side, sizeof side, "%s 0.%02d  ", moves.side > 0 ? "Right" : "Left", a > 99 ? 99 : a);
  if (b >= LEAST) fmt(ahead, sizeof ahead, "%s 0.%02d  ", moves.ahead > 0 ? "Brake" : "Gas", b > 99 ? 99 : b);
  fmt(to, room, "%s%s%smax %d.%02d g", side, ahead, side[0] || ahead[0] ? "" : "Steady    ", moves.most / 100, moves.most % 100);
}
/* What stands out, one thing at a time: too fast first, then a door, a tire, the fuel. '!' at the beginning: in another colour, see player.c */
enum { TELLS_S = 12, FAST_S = 10, FAST_AGAIN_S = 60, TIRE_AGAIN_S = 1800, LOW_MI = 50, LOW_KM = 80 };
int car_limit(int choice, int miles) { return choice <= 0 ? 0 : miles ? 60 + 5 * choice : 90 + 10 * choice; }      /* 65 to 105 mph; 100 to 180 km/h */
static void warn_text(char *to, int room, const values *v, int door, u32 s, int miles)      /* once a second; s: seconds */
{
  static const char *const DOOR[DOORS_ALL] = { "Driver's door is open", "Front passenger door is open", "Rear door is open", "Rear door is open", "Tailgate is open" }, *const TIRE[TIRES] = { "front left", "front right", "rear left", "rear right" };
  static u32 fast_from, door_from, tire_from, tire_told, fuel_from; static int was_door = -1, was_tire = -1, fuel_step;
  int limit = car_limit(look_is(LOOK_FAST), miles), fast = moves.speaks ? fast_of(moves.speed, miles) : 0;
  to[0] = 0;
  if (!limit || fast < limit - 2) fast_from = 0; else if (fast > limit && (!fast_from || s - fast_from >= FAST_AGAIN_S)) fast_from = s;
  if (door != was_door) { was_door = door; door_from = s; }
  int low = tire_low(v->tire);
  if (low != was_tire) { was_tire = low; tire_from = s; tire_told = 0; }
  if (low >= 0 && s - tire_from >= TIRE_SURE && (!tire_told || s - tire_told >= TIRE_AGAIN_S)) tire_told = s;
  int way = v->way > 0 && v->way <= WAY_MOST ? v->way : 0, least = miles ? LOW_MI : LOW_KM, step = !way || way > least ? 0 : way > least / 2 ? 1 : 2;
  if (step > fuel_step) fuel_from = s;
  if (way && (step > fuel_step || way > least + least / 5)) fuel_step = step;
  if (fast_from && s - fast_from < FAST_S) fmt(to, room, "!%d %s. Your limit is %d", fast, miles ? "mph" : "km/h", limit);
  if (to[0] || !look_is(LOOK_WARN)) return;
  if (door >= 0 && s - door_from >= DOOR_SURE && s - door_from < DOOR_SURE + TELLS_S) fmt(to, room, "!%s", DOOR[door]);
  else if (tire_told && s - tire_told < TELLS_S) { int p = v->tire[low], b = (p + 2) / 4; if (miles) fmt(to, room, "!Tire low: %s %d psi", TIRE[low], psi(p)); else fmt(to, room, "!Tire low: %s %d.%d bar", TIRE[low], b / 10, b % 10); }
  else if (fuel_step && fuel_from && s - fuel_from < TELLS_S) fmt(to, room, "!Low fuel: %d %s left", way, miles ? "mi" : "km");
}
int car_report(char *to, int room)                     /* for the page's report: what is wanted, and what this car says. Not where it is */
{
  static const char *const NAME[] = { [SAY_RANGE] = "range", [SAY_TRIP] = "trip", [SAY_ROAD] = "road", [SAY_FORCE] = "g-force", [SAY_TIRES] = "tires" };
  static const u8 WANTS[] = { [SAY_RANGE] = LOOK_TRIP, [SAY_TRIP] = LOOK_TRIPS, [SAY_ROAD] = LOOK_ROAD, [SAY_FORCE] = LOOK_FORCE, [SAY_TIRES] = LOOK_TIRES };
  int n = fmt(to, room, "CAR: %s; GPS %s, %u words, %s; with music %d;", state > 0 ? "it answers" : state < 0 ? "IT DOES NOT ANSWER" : "not asked", gps.found < 0 ? "NOT THERE" : gps.on ? "on" : "off", fix.count, moves.speaks ? "a good signal" : "no signal yet", look_is(LOOK_MIX));
  for (u32 i = 0; i < sizeof WANTS; i++) n += fmt(to + n, room - n, " %s %s%s", NAME[i], !look_is(WANTS[i]) ? "off" : car_lines[i][0] ? "ok" : "ON, NO VALUE", i + 1 < sizeof WANTS ? "," : "");
  if (state > 0) { values v; memset(&v, 0, sizeof v); get(self, &v); n += fmt(to + n, room - n, " | units %d %d, average %d, to empty %d, tires %u %u %u %u", v.fuel_unit, v.way_unit, v.fuel, v.way, v.tire[0], v.tire[1], v.tire[2], v.tire[3]); }
  return n + fmt(to + n, room - n, "\n");
}
void car_end(void) { gps_ends(); }                     /* the app is closing: the unit is not to call us any more */
void car_tick(u32 now)                                 /* the page's thread, often */
{
  static u32 looked, noted;
  static values had;
  char t[64];
  int moves_wanted = look_is(LOOK_TRIPS) || look_is(LOOK_ROAD) || look_is(LOOK_FORCE) || look_is(LOOK_FAST), any = moves_wanted || look_is(LOOK_TRIP) || look_is(LOOK_TIRES) || look_is(LOOK_WARN) || look_is(LOOK_HELLO);
  if (!moves_wanted) gps_ends();
  if (!any || state < 0) { for (int i = 0; i < SAYS_ALL; i++) if (car_lines[i][0]) car_lines[i][0] = 0; if (state < 0) gps_ends(); return; }
  if (gps.on) take_fix(now);
  if (looked && now - looked < CAR_LOOK_MS) return;
  looked = now | 1;
  if (!state && (state = begins()) < 0) return;
  if (moves_wanted) gps_begins(now);
  values v; parts p;
  memset(&v, 0, sizeof v); memset(&p, 0, sizeof p);
  get(self, &v); if (get_more) get_more(self, &p);
  int miles = v.way_unit == 1;
  if (noted < 30 && (!noted || memcmp(&had, &v, sizeof v))) { noted++; had = v; LOG("[vehicle] units %d %d %d, average %d, now %d, to empty %d; tires %u %u %u %u; doors %u %u %u %u, tailgate %u; night %u", v.fuel_unit, v.speed_unit, v.way_unit, v.fuel, v.fuel_now, v.way, v.tire[0], v.tire[1], v.tire[2], v.tire[3], p.door[0], p.door[1], p.door[2], p.door[3], p.door[4], v.night); }
  car_text(t, sizeof t, &v); say(SAY_RANGE, t);
  tires_text(t, sizeof t, v.tire, miles); say(SAY_TIRES, t);
  trip_text(t, sizeof t, now, miles); say(SAY_TRIP, t);
  road_text(t, sizeof t, miles); say(SAY_ROAD, t);
  force_text(t, sizeof t); say(SAY_FORCE, t);
  warn_text(t, sizeof t, &v, get_more ? door_open(p.door) : -1, now / 1000, miles); say(SAY_WARN, t);
}
