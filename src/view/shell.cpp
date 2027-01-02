/* shell.cpp - the app's dealings with the unit's HMI: where on the screen it may draw, and when. Also what goes
 * between the page (qml/) and the rest: the buttons, and how things stand.
 *
 * From SPAppstore, view/shell.cpp, by way of SensusAuto and SensusMirror. The sequence follows sls13n's sensus-sdk.
 *
 * Built with ihu/toolchain.py and no Qt headers, so the object that receives Qt signals has its
 * meta-object written out by hand below (what moc would generate for a class with six slots). */
#include "boot.h"
extern "C" int second_own(void);
extern "C" { void second_test(void); int second_tested(void); }
#include "view.h"

/* ---- meta-object of ViewShell ------------------------------------------------ */

static const struct {
  QByteArrayData data[8];
  char chars[56];
} shell_strings = {
  { /* offset = where the text starts, counted from its own entry */
    { -1, 9, 0, 8 * 16 - 0 * 16 + 0 },       /* 0 "ViewShell" */
    { -1, 6, 0, 8 * 16 - 1 * 16 + 10 },      /* 1 "onWill" */
    { -1, 0, 0, 8 * 16 - 2 * 16 + 17 },      /* 2 "" */
    { -1, 5, 0, 8 * 16 - 3 * 16 + 18 },      /* 3 "onDid" */
    { -1, 7, 0, 8 * 16 - 4 * 16 + 24 },      /* 4 "onFrame" */
    { -1, 6, 0, 8 * 16 - 5 * 16 + 32 },      /* 5 "onFull" */
    { -1, 9, 0, 8 * 16 - 6 * 16 + 39 },      /* 6 "onCommand" */
    { -1, 6, 0, 8 * 16 - 7 * 16 + 49 },      /* 7 "onDraw" */
  },
  "ViewShell\0onWill\0\0onDid\0onFrame\0onFull\0onCommand\0onDraw"
};

static const unsigned shell_data[] = {
  7,        /* revision */
  0,        /* class name */
  0, 0,     /* class info */
  6, 14,    /* methods: count, offset */
  0, 0,     /* properties */
  0, 0,     /* enums */
  0, 0,     /* constructors */
  0,        /* flags */
  0,        /* signal count */
  /* slots: name, argc, parameters, tag, flags (public slot) */
  1, 0, 44, 2, 0x0a,
  3, 0, 45, 2, 0x0a,
  4, 0, 46, 2, 0x0a,
  5, 0, 47, 2, 0x0a,
  6, 0, 48, 2, 0x0a,
  7, 0, 49, 2, 0x0a,
  /* parameters: return type only (QMetaType::Void) */
  43, 43, 43, 43, 43, 43,
  0
};

class ViewShell;
static void shell_static_metacall(QObject *o, QMetaObject::Call c, int id, void **a);
static QMetaObject shell_meta = { { 0 /* QObject's, set at start */, &shell_strings, shell_data, shell_static_metacall, 0, 0 } };

/* ---- the collapsed tile ----------------------------------------------------------- */

/* What the home screen shows while the app's tile is collapsed, or another app is in it, is what the app itself
 * registers: a name and a picture (QIVIBuiltInSystemUI::registerAppDescriptions). The manifest's icons are for the
 * menu. The unit draws the last description over the open app too, so there it has to be empty. (As in sls13n's
 * sensus-capture, MIT licence, whose tile shows both on a car.)
 * The three strings are passed as addresses, and the function called destroys them. Each text has room for 63 bytes. */
typedef void (*register_fn)(void *ui, void *name, void *spoken, void *picture, int slider, unsigned, unsigned, unsigned, int);
static register_fn register_app;
static wchar_t tile_picture[320];

static void put_text(void *at, const wchar_t *s) { new (at) QString(QString::fromWCharArray((const ushort_t *)s, (int)ihu_wcslen(s))); }

static void describe(QIVIBuiltInSystemUI *ui, bool collapsed)
{
  void *text[3];
  if (!register_app) return;
  put_text(&text[0], collapsed ? L"Nordlys" : L"");
  put_text(&text[1], L"");
  put_text(&text[2], collapsed ? tile_picture : L"");
  register_app(ui, &text[0], &text[1], &text[2], 0, 0, 0, 0, 0);
  LOG("[view] tile: %s", collapsed ? "name and picture given" : "cleared, the app is open");
}

static bool same(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *a == *b; }


/* ---- the handshake --------------------------------------------------------------- */

class ViewShell : public QObject {
public:
  QQuickView *const view;

  ViewShell(QQuickView *v, QIVIBuiltInSystemUI *ui)
    : QObject(0), view(v), sysui(ui), timer(0), ticks(0), changing(false), allowed(false), loaded(false), frames(0), blank(0), beat(0),
      described(0), beats(0), seen(0), shown(0), tile_told(-1), moved_at(0), plane_none(false), plane_x(0), plane_y(0), plane_w(0), plane_h(0), plane_mode_seen(0), plane_up(0), hidden_at(0), last() {}

  const QMetaObject *metaObject() const override { return &shell_meta; }
  void *qt_metacast(const char *name) override { return name && same(name, "ViewShell") ? this : QObject::qt_metacast(name); }
  int qt_metacall(QMetaObject::Call c, int id, void **a) override
  {
    id = QObject::qt_metacall(c, id, a);
    if (id < 0) return id;
    if (c == QMetaObject::InvokeMetaMethod) {
      if (id < 6) shell_static_metacall(this, c, id, a);
      id -= 6;
    }
    return id;
  }

  QObject *root() { return reinterpret_cast<QObject *>(view->rootObject()); }
  void show_report()
  {
    static char t[5200]; static wchar_t w[5200];
    int n = fmt(t, sizeof t, "Nordlys %s | WITH CARPLAY ON THE SCREEN: best %d, last %d, extra %d, bytes %d (2 is good), %d ms | High %d, middle %d, apart %d | CarPlay size %d, best %d | map: asked %d, told %d, now %d, best %d, ours %d (%d), extra on %d, test %d, solid %d ms (%d), chips %d, state %d | keep %d, again %d\n", APP_VERSION, chips_best, chips_last, chips_made, chips_solid, chips_ms, carplay_high, fine_middle, fine_apart,
      carplay_size, carplay_best, map_rate, map_told, map_now, map_best, map_made, second_own(), dim_quick, second_tested(), dim_solid_ms(), dim_passes(), map_chips, resize_state, map_keeps, carplay_again);
    if (box_last[0]) n += fmt(t + n, (int)sizeof t - n, "LAST RUN ENDED BADLY: %s\n", box_last);
    n += second_report(t + n, (int)sizeof t - n);
    n += song_report(t + n, (int)sizeof t - n);
    n += car_report(t + n, (int)sizeof t - n);
    n += log_report(t + n, (int)sizeof t - n);
    int i = 0;
    for (; i < n; i++) w[i] = (unsigned char)t[i];
    w[i] = 0;
    if (root()) root()->setProperty("report", QVariant(QString::fromWCharArray((const ushort_t *)w, i)));
  }
  void set(const char *name, int v) { if (root()) root()->setProperty(name, QVariant(v)); }
  /* The HMI is about to change this app's place, or the user has begun to swipe to another pane: say "go
   * ahead" and stay on the screen, as Volvo's own apps do. onDid says how it ended. */
  void onWill()
  {
    LOG("[view] notifyWillSetWidgetState");
    changing = true;
    tile_told = -1;                                    /* also if it stays where it is: the picture has to begin with a whole one */
    plane();                                           /* with the tile the picture leaves the screen before the app moves, and comes back when it is drawn for the new place */
    described = 0;                                     /* given anew after every change, as the unit may have shown another app */
    watch();
    sysui->reportWillSetWidgetStateCompleted(QIVIBuiltInSystemUI::PausingResultNoCapture);
  }

  /* the change is done: take the new place and report at once */
  void onDid()
  {
    LOG("[view] notifyDidSetWidgetState");
    changing = false;
    applyLayout();
    sysui->reportDidSetWidgetStateCompleted(QIVIBuiltInSystemUI::DrawingResultFirstDrawCompleted);
    watch();
  }

  void onFrame() { window_drawn++; if (!frames++) LOG("[view] first frame drawn"); }

  void onFull()
  {
    LOG("[view] full screen asked for");
    if (sysui) sysui->requestFullScreenView();
  }

  /* command(int what, int value) of main.qml */
#ifdef STABLE
  enum { IS_STABLE = 1 };
#else
  enum { IS_STABLE = 0 };
#endif
  enum { LOOK_AT = 15 };                               /* and the ones after it: LOOK_VIEW, LOOK_ARRIVAL, LOOK_COMPASS, LOOK_LARGE */
  void onCommand(void **a)
  {
    if (!a || !a[1] || !a[2]) return;
    int what = *(int *)a[1], v = *(int *)a[2];
    if (what == 2) box_step("the button for CarPlay: %d", v);
    else LOG("[view] button %d, %d", what, v);
    if (what == 1) carplay_resize();
    else if (what == 2) carplay_show(v);
    else if (what == 3) carplay_press();
    else if (what == 6) resize_turn(v);
    else if (what == 7) resize_to(v);
    else if (what == 8) resize_seen(v);
    else if (what == 9) dim_turn(v);
    else if (what == 10) dim_seen(v);
    else if (what == 11) map_turn(v);
    else if (what == 12) map_seen(v);
    else if (what == 13) chip_turn(v);
    else if (what == 14) map_zoom(v);
    else if (what == LOOK_AT + LOOK_LARGE) { map_large(v); choices_save(); }
    else if (what == 23) map_choose_rate(v);
    else if (what == 24) resize_fill(v);
    else if (what >= LOOK_AT && what <= LOOK_AT + LOOK_LARGE) { look_choose(what - LOOK_AT, v); choices_save(); }
    else if (what == 19) gauge_label(v);
    else if (what == 20) { look_choose(LOOK_DOCK, v); choices_save(); }
    else if (what == 21) map_keep(v);
    else if (what == 31) { boot_turn(v); if (v && !map_keeps) map_keep(1); }      /* the map is what it is for */
    else if (what == 32) carplay_choose_high(v);
    else if (what == 34) logs_look(1);
    else if (what == 35) door_turn(v);
    else if (what == 40) carplay_anew();
    else if (what == 41) show_report();
    else if (what == 44) second_test();
    else if ((what >= 45 && what <= 50) || (what >= 52 && what <= 54)) { static const int LINE[] = { LOOK_BAR, LOOK_NEXT, LOOK_RATE, LOOK_BREAK, LOOK_LINE, LOOK_BRIEF, 0, LOOK_MIRROR, LOOK_FIRST, LOOK_TRIP }; look_choose(LINE[what - 45], v); choices_save(); }
    else if (what == 51) songs_forget();
    else if (what >= 56 && what <= 67) { look_choose(LOOK_TRIPS + what - 56, v); choices_save(); }
    else if (what == 55) set("saved", choices_save() ? 1 : -1);
    else if (what >= 37 && what <= 39) { sound_choose(LOOK_TONE + what - 37, v); choices_save(); }
    else if (what >= 68 && what <= 73) { sound_choose(LOOK_EQ + what - 68, v); choices_save(); }
    else if (what == 74) { look_choose(LOOK_COVER, v); choices_save(); }
    else if (what == 36) { look_choose(LOOK_PLACE, v); choices_save(); }
    else if (what == 33) { look_choose(LOOK_PLAYER, v); choices_save(); }
    else if (what == 42 || what == 43) { look_choose(what == 42 ? LOOK_CALLS : LOOK_POPS, v); choices_save(); }
    else if (what == 22) carplay_choose_direct(v);     /* 5 and 6 in Mjolnir */
    else if (what == 25) pinch_turn(v);
    else if (what == 27) { look_choose(LOOK_NIGHT, v); choices_save(); }
    else if (what == 28) { look_choose(LOOK_MENU, v); choices_save(); }
    else if (what == 29) { look_choose(LOOK_ACCENT, v); choices_save(); }
    else if (what == 30) stick_save();
    else if (what == 26) { tile_turn(v); tile_told = -1; show(); }
#ifdef EMULATED      /* Mjolnir's finer picture is in the code and not on this page; its tests still run */
    else if (what == 5) carplay_choose_high(v);
    else if (what == 99) resize_state = v;
#endif
    else if (what == 4) keeps = v != 0;                /* onBeat sees it: this may come out of show() */
  }

  /* what choices.c has read: the page's keys begin with it */
  void kept_choices()
  {
    static const struct { const char *name; int what; } ONES[] = { { "view", LOOK_VIEW }, { "arrival", LOOK_ARRIVAL }, { "compass", LOOK_COMPASS }, { "largeMap", LOOK_LARGE }, { "dock", LOOK_DOCK }, { "night", LOOK_NIGHT }, { "menu", LOOK_MENU }, { "accent", LOOK_ACCENT }, { "player", LOOK_PLAYER }, { "cardAt", LOOK_PLACE }, { "tone", LOOK_TONE }, { "wide", LOOK_WIDE }, { "even", LOOK_EVEN }, { "calls", LOOK_CALLS }, { "pops", LOOK_POPS }, { "bar", LOOK_BAR }, { "upNext", LOOK_NEXT }, { "gauge", LOOK_RATE }, { "breaks", LOOK_BREAK }, { "lineStyle", LOOK_LINE }, { "brief", LOOK_BRIEF }, { "mirror", LOOK_MIRROR }, { "mapFirst", LOOK_FIRST }, { "trip", LOOK_TRIP }, { "trips", LOOK_TRIPS }, { "road", LOOK_ROAD }, { "force", LOOK_FORCE }, { "tires", LOOK_TIRES }, { "warns", LOOK_WARN }, { "fastAt", LOOK_FAST }, { "mix", LOOK_MIX }, { "lineTop", LOOK_TOP }, { "lineDims", LOOK_DIMS }, { "songColor", LOOK_SONGS }, { "hello", LOOK_HELLO }, { "design", LOOK_DESIGN }, { "eq0", LOOK_EQ }, { "eq1", LOOK_EQ + 1 }, { "eq2", LOOK_EQ + 2 }, { "eq3", LOOK_EQ + 3 }, { "eq4", LOOK_EQ + 4 }, { "loud", LOOK_LOUD }, { "covers", LOOK_COVER } };
    for (unsigned i = 0; i < sizeof ONES / sizeof *ONES; i++) set(ONES[i].name, look_is(ONES[i].what));
  }

  /* the QML is there: show the window if the unit already gave the app its place */
  void start()
  {
    loaded = true;
    kept_choices();
    beat = startTimer(10, Qt::CoarseTimer);
    if (!sysui) {                                      /* no way to ask the unit: just show it */
      last.x = 10; last.y = 56; last.width = 748; last.height = 856; last.layoutState = 4;
      place(last);
      render(true);
      return;
    }
    applyLayout();
    watch();
  }

  /* The window covers the whole screen and stays there; the app moves inside it (qml/main.qml). */
  void applyLayout()
  {
    if (!sysui) return;
    SystemUI_LayoutInfo l = sysui->getWidgetAttribute();
    int now = l.layoutState == 2 ? 1 : 2;
    if (described != now) { described = now; describe(sysui, now == 1); }
    if (changing && l.layoutState != 3 && l.layoutState != 4) return;      /* on its way out: as it is until onDid */
    if (l.x != last.x || l.y != last.y || l.width != last.width || l.height != last.height || l.secondaryY != last.secondaryY || l.layoutState != last.layoutState) {
      last = l;
      LOG("[view] layout x=%d y=%d w=%d h=%d free from %d,%d state=%u", l.x, l.y, l.width, l.height, l.secondaryX, l.secondaryY, l.layoutState);
      place(l);
    }
    render(l.layoutState == 3 || l.layoutState == 4);    /* on the home screen, full screen */
  }

  void place(const SystemUI_LayoutInfo &l)
  {
    int top = l.layoutState == 3 && l.secondaryY > l.y && l.secondaryY < l.y + l.height - 100 ? l.secondaryY : l.y;     /* a banner of the unit covers what is above */
    set("safeX", l.x); set("safeY", l.y); set("safeWidth", l.width); set("safeHeight", l.height); set("freeY", top); set("layoutState", (int)l.layoutState);
    show();
  }

  /* ---- CarPlay in the open tile, on the video plane only: view/resize.c has the iPhone draw for it ---- */
  bool in_tile() { return last.layoutState == 3 && tile_on() && !plane_none; }      /* not video_plane(): while the camera has the screen there is no plane, and CarPlay stays wished for in the tile */
  int tile_x() { return last.x; }
  int tile_y() { return last.y + last.height - TILE_H; }      /* at its lower edge: a banner of the unit covers what is above (car logs: y 320 to 499 of 896) */
  enum { FITS_MS = 5000 };                             /* so long full view waits for a picture that is drawn for it. After that the one that there is is better than none */
  bool fits() { return !tile_on() || (!changing && (tile_fits(last.layoutState == 3) || (last.layoutState == 4 && GetTickCount() - moved_at > FITS_MS))); }
  /* after each move; and when the function is turned on, or the plane is there for the first time */
  void tell_tile()
  {
    int is = in_tile() ? 1 : 0;
    carplay_tile = is ? (u32)tile_y() << 16 | (u32)tile_x() : 0;
    carplay_full(last.layoutState == 4 || is);
    if (!tile_on() || changing || is == tile_told) return;
    tile_told = is; moved_at = GetTickCount();
    tile_goes(is);
  }

  /* DirectShow needs its place before the first decoded frame arrives. */
  void plane()
  {
    bool hardware = video_plane();
    if (graph30_capture()) plane_none = true;
    int x = 0, y = 0, w = 0, h = 0;
    if (hardware && last.layoutState == 4 && fits() && carplay_live > 0 && carplay_w > 0 && carplay_h > 0) {
      x = carplay_x; y = carplay_y; w = carplay_w; h = carplay_h;
      if (resize_fills && !tile_on() && resize_state == RESIZE_SMALL && h == FULL_H) h = SMALL_HIGH;      /* the page has what is below, see "below" in main.qml */
    } else if (in_tile() && !changing && (fits() || carplay_live != LIVE_YES) && carplay_live > 0 && carplay_w == FULL_W && carplay_h == FULL_H) {
      /* the upper left part of the picture, dot by dot: the iPhone draws nothing in the rest. The first picture of a stream is for full view, and has to be drawn all the same, or nobody ever knows that
       * there is one: after the camera, for one. The page covers it, and then the iPhone is told of the tile */
      x = tile_x(); y = tile_y(); w = TILE_W; h = TILE_H;
    }
    carplay_unseen = hardware && !w && tile_on() && carplay_live == LIVE_YES && carplay_w > 0;
    if (plane_mode_seen != hardware) {
      plane_mode_seen = hardware;
      set("planeMode", hardware ? 1 : 0);
    }
    if (w && !plane_w) hidden_at = graph30_shown();      /* it was away: until a picture is taken again the plane is black */
    if (x != plane_x || y != plane_y || w != plane_w || h != plane_h) {
      plane_x = x; plane_y = y; plane_w = w; plane_h = h;
      graph30_place(x, y, w, h);
    }
    int up = plane_w > 0 && graph30_shown() != hidden_at;
    if (up != plane_up) { plane_up = up; set("pictureUp", up); }
  }

  /* The camera or a call has ended the phone's picture, and it comes again: its last one stays until then, if there is a copy of it. The page says for how long. */
  bool kept(int *x, int *y, int *w, int *h) { return keeps && last.layoutState == 4 && carplay_live != LIVE_YES && video_kept(x, y, w, h); }

  /* the size of the picture that is to be on the screen */
  int now_shown() { return (last.layoutState == 4 ? fits() || !video_plane() : in_tile() && fits()) && carplay_live == LIVE_YES ? carplay_w * 4096 + carplay_h : 0; }

  /* the phone's picture is only there in full view, and in the tile if that is wanted */
  void show()
  {
    tell_tile();
    shown = now_shown();
    int x = 0, y = 0, w = 0, h = 0;
    kept_shown = !shown && kept(&x, &y, &w, &h);
    if (shown && last.layoutState == 4) screen_place(carplay_x, carplay_y, carplay_w, carplay_h, DRAW_PHONE);
    else if (kept_shown) screen_place(x, y, w, h, DRAW_KEPT);
    else screen_place(0, 0, 0, 0, DRAW_PHONE);
    plane();
    set("live", carplay_live); set("pictureHeight", shown ? carplay_h : 0);
    view->quickWindow()->update();
  }

protected:
  /* right after a change the unit may not have settled the place yet: ask again for six seconds */
  void timerEvent(QTimerEvent *e) override
  {
    if (e->timerId() == beat) { onBeat(); return; }
    applyLayout();
    /* shown for two seconds and nothing drawn: the window is hidden and shown again, which brought the first frame of SPAppstore's early versions */
    if (allowed && !frames && ++blank % 8 == 0) {
      LOG("[view] no frame drawn yet: the window is shown again");
      view->window()->hide();
      view->window()->show();
      view->window()->requestActivate();
      if (blank < 40) ticks = 24;
    }
    if (--ticks <= 0 && timer) { killTimer(timer); timer = 0; LOG("[view] settled: state %u, %u frames drawn", last.layoutState, frames); }
  }

private:
  /* A hundred times a second: a new picture is reason to draw the window again, if it is the window that shows it. On the video plane the pictures are there without us, and the
   * window over them is see-through and stays as it is. Until 0.1.15 it was drawn again for each of them all the same: in a car 3875 times for 3895 pictures, and with 51 to 59
   * coming a second the plane needed two refreshes for nearly each one. The one is not the reason for the other: 0.1.16 drew it once a second, and the plane was no faster. Now and then
   * it is still drawn, in case something else was over it. Five times a second: how things stand */
  enum { PLANE_REDRAW_MS = 1000 };
  void onBeat()
  {
    SEEN(SEEN_VIEW);
    { static bool counted; if (!counted) { counted = true; logs_look(0); } }
    boot_open();                                       /* the first time: Qt's loop runs, and the page is there */
    tell_tile();
    plane();
    if (shown != now_shown()) show();
    unsigned now = GetTickCount();
    if (shown && allowed && seen != video_pictures && (!plane_mode_seen || now - redrawn >= PLANE_REDRAW_MS)) { seen = video_pictures; redrawn = now; trace(PATH_WINDOW); view->quickWindow()->update(); }
    int x, y, w, h;
    if (!shown && kept_shown != kept(&x, &y, &w, &h)) show();
    if (beats++ % 20) return;
    set("hold", carplay_hold); set("call", carplay_call); set("car", carplay_link); set("size", carplay_size); set("direct", carplay_direct); set("live", carplay_live);
#ifdef EMULATED
    set("again", carplay_again);
#endif
    set("high", carplay_high); set("highApart", fine_apart > 0); set("highMiddle", fine_middle > 0); set("boot", boot_state); set("own", second_own()); set("logs", logs_size);
    set("sound", sound_state); set("stable", IS_STABLE); set("door", door_state); set("doorHits", door_hits); set("doorSpeed", door_speed);
    { static const char *const AT[DOORS] = { "doorAt0", "doorAt1", "doorAt2", "doorAt3" }; for (int i = 0; i < DOORS; i++) set(AT[i], door_at[i]); }
    set("tileOn", tile_on());                          /* first: the two sizes are the tile's then, and not the size button's */
    set("resizing", resize_state); set("stick", stick_state); set("fills", resize_fills);
    set("mapPictures", map_pictures); set("keepMap", map_keeps); set("mapRate", map_rate); set("mapTold", map_told); set("mapNow", map_now); set("mapBest", map_best); set("smooth", carplay_smooth); set("carBest", carplay_best); set("largeMap", look_is(LOOK_LARGE)); set("mapping", map_says()); set("dimWay", dim_way); set("dim", dim_says());
    set("chip", chip_says()); set("damaged", resize_damaged); set("homeTaps", resize_home); set("fullTaps", resize_full); set("pinching", pinch_state); set("pinch", pinch_on()); set("chips", map_chips); set("mapMade", map_made); set("quick", dim_quick); set("tested", second_tested()); car_tick(GetTickCount()); set("refused", map_refused);
  }

  void watch()
  {
    ticks = 24;
    if (!timer) timer = startTimer(250, Qt::CoarseTimer);
  }

  void render(bool on)
  {
    if (on == allowed || (on && !loaded)) return;
    allowed = on;
    LOG("[view] window %s", on ? "shown" : "hidden");
    if (!on) { view->window()->hide(); return; }
    view->window()->show();
    view->window()->requestActivate();
  }

  QIVIBuiltInSystemUI *sysui;
  int timer, ticks;
  bool changing, allowed, loaded;
  unsigned frames, blank;
  int beat;                                            /* the timer of onBeat */
  int described;                                       /* the tile: 0 to be given, 1 name and picture, 2 empty */
  unsigned beats, seen;
  unsigned redrawn = 0;                                /* when the window was last drawn again over the video plane */
  int shown;                                           /* the size of the picture that is on the screen, 0: none */
  int tile_told;                                       /* where the iPhone was last told to draw for: 1 the tile, 0 full view, -1 nothing yet */
  u32 moved_at;                                        /* and when */
  bool plane_none;                                     /* the unit's renderer took no picture, and the app has drawn them itself, in this run: the tile needs the video plane */
  int plane_x, plane_y, plane_w, plane_h, plane_mode_seen, plane_up;
  unsigned hidden_at;                                  /* the renderer's count when the plane was put up */
  bool keeps = false, kept_shown = false;              /* the page wants the phone's last picture to stay; it is on the screen */
  SystemUI_LayoutInfo last;
};

static void shell_static_metacall(QObject *o, QMetaObject::Call c, int id, void **a)
{
  ViewShell *s = static_cast<ViewShell *>(o);
  if (c != QMetaObject::InvokeMetaMethod) return;
  if (id == 0) s->onWill();
  else if (id == 1) s->onDid();
  else if (id == 2) s->onFrame();
  else if (id == 3) s->onFull();
  else if (id == 4) s->onCommand(a);
  else if (id == 5) screen_draw();                     /* on Qt's drawing thread: touches nothing of the object */
}

static bool link_signal(QObject *sender, const char *signal, QObject *receiver, const char *slot, const char *what, Qt::ConnectionType how = Qt::AutoConnection)
{
  /* "2" and "1" are what Qt's SIGNAL() and SLOT() macros put in front */
  QMetaObject::Connection c = QObject::connect(sender, signal, receiver, slot, how);
  LOG("[view] connect %s: %s", what, c.d_ptr ? "ok" : "FAILED");
  return c.d_ptr != 0;
}

/* ---- IVIExtension.dll, loaded while running ------------------------------------------ */

struct LateImport { void **slot; const char *name; };
extern "C" LateImport late_IVIExtension[];                /* made by ihu/toolchain.py from qt.imports */

static bool load_ivi()
{
  HANDLE m = LoadLibraryW(L"IVIExtension.dll");
  if (!m) { LOG("[view] IVIExtension.dll cannot be loaded, error %u", GetLastError()); return false; }
  for (LateImport *f = late_IVIExtension; f->slot; f++) {
    wchar_t w[200];
    int i = 0;
    for (; f->name[i] && i < 199; i++) w[i] = (wchar_t)f->name[i];
    w[i] = 0;
    *f->slot = GetProcAddressW(m, w);
    if (!*f->slot) { LOG("[view] IVIExtension.dll has no %s", f->name); return false; }
  }
  register_app = (register_fn)GetProcAddressW(m, L"?registerAppDescriptions@QIVIBuiltInSystemUI@@QAAXVQString@@00W4SliderType@1@III_N@Z");
  if (!register_app) LOG("[view] IVIExtension.dll cannot register a name for the tile");
  wsprintfW(tile_picture, L"%sapp\\tile_icon.png", g_base);
  LOG("[view] IVIExtension.dll loaded");
  return true;
}

/* ---- setting it up ------------------------------------------------------------------- */

ViewShell *shell_start(QQuickView *view)
{
  QIVIBuiltInSystemUI *sysui = load_ivi() ? new (ihu_alloc(1024)) QIVIBuiltInSystemUI() : 0;
  shell_meta.d.superdata = qobject_meta_import;
  ViewShell *shell = new (ihu_alloc(sizeof(ViewShell) + 64)) ViewShell(view, sysui);
  link_signal(view->object(), "2frameSwapped()", shell, "1onFrame()", "frameSwapped");
  if (screen_start()) link_signal(view->object(), "2afterRendering()", shell, "1onDraw()", "afterRendering", Qt::DirectConnection);
  if (sysui) {
    link_signal(sysui->object(), "2notifyWillSetWidgetState()", shell, "1onWill()", "notifyWillSetWidgetState");
    link_signal(sysui->object(), "2notifyDidSetWidgetState()", shell, "1onDid()", "notifyDidSetWidgetState");
    SystemUI_StartUpInfo st = sysui->requestGetStartUpInformation();
    LOG("[view] start-up info: resume=%u category=%u audio=%u", st.isResume, st.appCategory, st.audioPriority);
    sysui->requestSwitchImageOperationOnTile(true);
  }
  return shell;
}

void shell_qml_loaded(ViewShell *shell)
{
  QObject *root = reinterpret_cast<QObject *>(shell->view->rootObject());
  if (root) {
    link_signal(root, "2fullScreenAsked()", shell, "1onFull()", "fullScreenAsked");
    link_signal(root, "2command(int,int)", shell, "1onCommand()", "command");
  }
  else LOG("[view] the QML did not load");
  shell->start();
}
