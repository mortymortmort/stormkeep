/* look.c - how the owner wants the iPhone's map between the gauges to be: what is on it, and how large. The page says it, resize.c tells the iPhone.
 *
 * What an iPhone shows on a driver display is named by an address, and what is behind the "?" of it says more. The words were found by others: the three views by DiPlay (docs/BYD_NAVIGATION.md, seen in a
 * BYD), the rest by mib2q-carplay-rgi (docs/cluster-and-rgi/THIRD_PARTY_NAV_APPS.md, read in iOS 26.6 and 27). There, Apple Maps went on showing the arrival time beside the map with the next turn after "no". */
#include "unit.h"

static volatile int is[LOOK_CHOICES] = { [LOOK_ARRIVAL] = 1,
  [LOOK_CALLS] = 1, [LOOK_POPS] = 1, [LOOK_BAR] = 1, [LOOK_NEXT] = 1, [LOOK_BREAK] = 1,
  [LOOK_FIRST] = 1, [LOOK_COVER] = 1,
};      /* SMOOTH goes with the speed that is chosen, see resize.c */
static volatile u32 changes;

void look_choose(int what, int value)
{
  static const int MOST[LOOK_CHOICES] = { [LOOK_VIEW] = VIEWS - 1, [LOOK_ARRIVAL] = 1, [LOOK_COMPASS] = 1, [LOOK_LARGE] = SIZES_ALL - 1, [LOOK_DOCK] = 2, [LOOK_FINGERS] = 1, [LOOK_SMOOTH] = 1, [LOOK_NIGHT] = 2, [LOOK_MENU] = 1, [LOOK_ACCENT] = 7, [LOOK_PLAYER] = 1, [LOOK_PLACE] = CARD_PLACES - 1, [LOOK_TONE] = 11, [LOOK_WIDE] = 2, [LOOK_EVEN] = 1, [LOOK_CALLS] = 1, [LOOK_POPS] = 1, [LOOK_BAR] = 1, [LOOK_NEXT] = 1, [LOOK_RATE] = 1, [LOOK_BREAK] = 1, [LOOK_LINE] = 2, [LOOK_BRIEF] = 1, [LOOK_MIRROR] = 3, [LOOK_FIRST] = 1, [LOOK_TRIP] = 1, [LOOK_TRIPS] = 1, [LOOK_ROAD] = 1, [LOOK_FORCE] = 1, [LOOK_TIRES] = 1, [LOOK_WARN] = 1, [LOOK_FAST] = 8, [LOOK_MIX] = 1, [LOOK_TOP] = 1, [LOOK_DIMS] = 1, [LOOK_SONGS] = 1, [LOOK_HELLO] = 1, [LOOK_DESIGN] = 2, [LOOK_EQ ... LOOK_EQ_LAST] = 12, [LOOK_LOUD] = 2, [LOOK_MIXED] = 1, [LOOK_COVER] = 1 };
  if (what < 0 || what >= LOOK_CHOICES || value < 0 || value > MOST[what]) { LOGE("[look] there is no choice %d with %d", what, value); return; }
  is[what] = value;
  if (what < LOOK_NIGHT || what == LOOK_PLACE) changes++;                    /* the others are not in the address */
  LOG("[look] view %d, arrival time %d, compass %d, large %d, card %d; CarPlay's dock %d, two fingers %d; smooth %d; night %d", is[LOOK_VIEW], is[LOOK_ARRIVAL], is[LOOK_COMPASS], is[LOOK_LARGE], is[LOOK_PLACE], is[LOOK_DOCK], is[LOOK_FINGERS], is[LOOK_SMOOTH], is[LOOK_NIGHT]);
}
int look_is(int what) { return is[what]; }
u32 look_changes(void) { return changes; }
/* AUTO: no place is named, and iOS finds one. It was topAligned until 0.9.0, and in a car there was never an arrival time beside the turn (29 December 2026, twice). SensusCarPlay names none on the same display (src/session.h). What iOS then
 * wants is known from mib2q-carplay-rgi, for other apps than Apple Maps: 0.3 of what is free has to be higher than 115 dots of 0.153 mm, else nothing at all is shown. That is 98 of ours, so 327 have to be free, see PLAYER_Y and seen_high().
 * LEFT and RIGHT have a column at one side, with both in it */
void look_text(char *to, int room)
{
  static const char *const PLACE[CARD_PLACES] = { [CARD_AUTO] = "", [CARD_TOP] = "&maneuverLayout=topAligned", [CARD_LEFT] = "&maneuverLayout=leftAligned", [CARD_RIGHT] = "&maneuverLayout=rightAligned" };
  static const char *const WHERE[VIEWS] = { [VIEW_BOTH] = "", [VIEW_MAP] = "/map", [VIEW_TURN] = "/instructioncard" };
  fmt(to, room, "maps:/car/instrumentcluster%s?showETA=%s%s%s", WHERE[is[LOOK_VIEW]], is[LOOK_ARRIVAL] ? "yes" : "no", PLACE[is[LOOK_PLACE]], is[LOOK_COMPASS] ? "&showCompass=yes" : "");
}
