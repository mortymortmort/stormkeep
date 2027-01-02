/* carplay.c - the phone's CarPlay picture in full view, from the unit's own programs.
 *
 * The unit's DiPO.exe talks to the iPhone. It tells the phone how large the picture may be, puts the H.264 it gets into shared memory
 * (the "ring"), from where the unit's player takes it, and hands touches on. The menu tells it with one call what is on the screen.
 * So nothing of that is done again here. This
 *   1. writes a larger picture size (the unit has 748 x 480) to where DiPO.exe takes it from when an iPhone connects,
 *   2. makes the menu's call "CarPlay is on the screen" while the app is in full view, so that the phone sends its picture,
 *   3. reads along in the ring, and gives each picture to the unit's own hardware decoder and video plane (video.c / graph30.c), and
 *   4. tells DiPO.exe where the picture is, and which finger is meant for it.
 * An iPhone that was connected before the app was opened was told the unit's size. On a 3.0 it is made to connect once more, see rejoin().
 * Everything is in memory: when the unit restarts, it is as it was. No file or setting of the unit is changed.
 *
 * The screen is taken for the phone by the clean data poke (DiPO.exe's own notes: what the menu last said, who owns the screen, ask the phone)
 * and the menu's "CarPlay is on the screen" call - no borrowed thread. All places and names below were read out of the programs of an IHU 3.2
 * and a 3.0. Before anything is written, the code of the running DiPO.exe is compared with those by a checksum; with any other, this does nothing. */
#include "unit.h"
#include "h264.h"
#include "graph30.h"
#include "second.h"

volatile int carplay_link, carplay_size, carplay_live, carplay_hold, carplay_covered, carplay_unseen, carplay_high = HIGH_NOT, carplay_again, carplay_x, carplay_y, carplay_w, carplay_h;
static volatile int wanted, full, new_size, high_asked, presses, ending;      /* from the page. ending 1: the app is being closed, 2: all is put back */
volatile u32 carplay_tile;
static void where(u32 *x, u32 *y) { u32 tile = carplay_tile; *x = tile ? tile & 0xFFFF : (u32)carplay_x; *y = tile ? tile >> 16 : (u32)carplay_y; }      /* the picture's corner now */

/* ---- DiPO.exe's memory. It is always loaded at 0x10000 ---- */
enum { CODE = 0x1E000, CODE_BYTES = 0x1A000 };         /* the functions that are checksummed, same region on every unit so far */

/* One head-unit's DiPO.exe: the checksum of its code, and what differs in it from the others. All of it was read out of that unit's
 * own DiPO.exe. The other offsets (+0x.. below) are the same in both. */
typedef struct {
  const char *name;
  u32 sum;                                             /* FNV-1a over [CODE, CODE+CODE_BYTES) */
  u32 status;                                          /* what the menu last said is on the screen, see SAID_ */
  u32 client;                                          /* -> +settings -> +0x60: w, h, both mm, features, fps; -> +told -> what each iPhone is told (+0x10: fps, ?, w, h) */
  u32 session;                                         /* 3, 4: an iPhone is connected with CarPlay */
  u32 ask_kind;                                        /* what to open on the phone; 0: what was open last */
  u32 screen;                                          /* -> +0x1C: whose the screen is, see OWNER_ */
  u32 input;                                           /* -> +8: the touch thread; +0xC: x, y, w, h of the picture; +0x38: touches are wanted */
  u32 ask, ask_not, stream;                            /* bytes: ask the phone for its screen; but do not; a picture stream runs */
  u32 told, settings;                                  /* offsets in the client */
  u32 other;                                           /* how the menu says that something else is on the screen */
  u32 phone;                                           /* the screen is the phone's from this owner on */
  u32 terms;                                           /* offset in what `screen` leads to: how the car has the screen now, see let_go(); 0: not needed */
  u32 dll, list;                                       /* DiPO.exe's pointer to dipo_command_request_ui in DipoClient.dll, and how far behind that the list in told_first() is; 0: not needed */
  const struct rejoin_desc *rejoin;                    /* how a connected iPhone is made to connect once more; 0: it has to be unplugged */
} unit_desc;

/* What rejoin() needs. The places in DipoClient.dll count from where that is loaded. */
typedef struct rejoin_desc {
  u32 key;                                             /* DiPO.exe's pointer to dipo_notify_ui_button_state, called with the iPhone's session when a key of the car is let go */
  u32 info;                                            /* -> -> +0x120, +0x124: where the list of the phone's calls begins and ends */
  u32 ui, button;                                      /* where unit_desc.dll and `key` lead to */
  u32 stop, start;                                     /* DipoClient.dll's own two for a session, which DiPO.exe has it use when the cable goes and comes */
  u32 stop_bytes, stop_sum, start_bytes, start_sum;    /* their code, checksummed like DiPO.exe's */
  u32 busy;                                            /* whose session runs; 0: none */
  u32 screen, sound, unsent;                           /* only for the log: who has them as the phone says (1: the phone, 2: the car), and behind that what it was told last; what it is still to be told */
} rejoin_desc;
static const rejoin_desc rejoin_30 = { 0xB8120, 0xC9280, 0x3B644, 0x3B480, 0x3E950, 0x40254, 0x32C, 0xE0D2F859u, 0x2EC, 0x72482408u, 0x5A0D4, 0xC9134, 0xC9100, 0xC91B8 };

/* A 3.0 has one of two that we know, of 1 July 2018 and of 4 September 2019. The older one was compared with the newer one function by function: 2211 in each, in the same order; each use of each of these places is at the same
 * word of the same function; and the imports, and DipoClient.dll itself, are the same (tests/test_versions.py). The driver display, the tile and two fingers use places in DipoClient.dll only. What all this rests on is that comparison. */
#define PLACES_30 0xBBA60, 0xC9150, 0xC9154, 0xC915C, 0xC916C, 0xC9170, 0xC917D, 0xC9180, 0xC91B1, 0x24, 0x34, 4, 2, 8, 0xB810C, 0x1E8E8, &rejoin_30      /* it knows only 0 to 4, and drops the rest */
static const unit_desc units[] = {
  { "IHU 3.2", 0x4971FD1Fu, 0xC2ADC, 0xD038C, 0xD0390, 0xD0398, 0xD03A8, 0xD03AC, 0xD03B9, 0xD03BC, 0xD03ED, 0x2C, 0x3C, 6, 3, 0, 0, 0, 0 },
  { "IHU 3.0", 0xD9E75D0Du, PLACES_30 },
  { "IHU 3.0 of 2018", 0x08B3C81Fu, PLACES_30 },
};
static const unit_desc *unit;                          /* the row that matched this unit's DiPO.exe; set by known() */
#define STATUS   (unit->status)
#define CLIENT   (unit->client)
#define SESSION  (unit->session)
#define ASK_KIND (unit->ask_kind)
#define SCREEN   (unit->screen)
#define INPUT    (unit->input)
#define ASK      (unit->ask)
#define ASK_NOT  (unit->ask_not)
#define STREAM   (unit->stream)
#define SAID_OTHER (unit->other)
enum { SAID_CAMERA, SAID_CALL, SAID_MEDIA, SAID_CARPLAY };      /* and on a 3.2: 4 off, 5 a message */
enum { OWNER_CAR = 0, OWNER_FORCED, OWNER_PHONE = 3 };  /* FORCED: the camera, a call. 2: on a 3.0 also the phone's; 4: the phone's for a while */

static HANDLE dipo;
static u32 dipo_id;
static HANDLE (*open_process)(DWORD, BOOL, DWORD);
static BOOL (*read_memory)(HANDLE, const void *, void *, DWORD, DWORD *), (*write_memory)(HANDLE, void *, const void *, DWORD, DWORD *);

static int peek(u32 at, void *to, u32 n)
{
  DWORD got = 0;
  return read_memory(dipo, (const void *)at, to, n, &got) && got == n;
}
static u32 word(u32 at) { u32 v = 0; return peek(at, &v, 4) ? v : 0; }
static int poke(u32 at, const void *from, u32 n)
{
  DWORD put = 0;
  if (write_memory(dipo, (void *)at, from, n, &put) && put == n) return 1;
  LOGE("[car] writing %u bytes at %x failed, error %u", n, at, GetLastError());
  return 0;
}
static int poke_word(u32 at, u32 v) { return poke(at, &v, 4); }


/* which programs run: gives DiPO.exe's number, and tells the log who has come and gone */
/* Other apps that write the same places. The unit starts the next app some seconds before the last one has ended, and that one puts its settings back
 * as it goes: seen in this car, about five seconds. So these are waited for. Apps on nis057489's Sensus-CarPlay-Core, and this one, also have a
 * name that only one of them can have. */
static const wchar_t *const rivals[] = { L"lysview.exe", L"lysviewa9.exe", L"nemoview.exe", L"qwenplay.exe", L"nemoplay.exe" };      /* the last one is Mjolnir */
static int rival;
static int same_name(const wchar_t *exe, const wchar_t *low) { for (; *low && (*exe | 32) == *low; exe++, low++) { } return !*low && !*exe; }
static int alone(void)
{
  enum { EXISTS = 183 };
  static HANDLE mine;
  static void (*clear)(DWORD);
  if (rival) return 0;
  if (mine) return 1;
  if (!clear) clear = dll_function(dll_load("coredll.dll"), "SetLastError");
  if (!clear) return 1;                                /* an old error would look like another app */
  clear(0);
  HANDLE h = CreateMutexW(0, 0, L"CarPlayCoreOwner");
  if (h && GetLastError() == EXISTS) { CloseHandle(h); return 0; }
  mine = h;                                            /* the unit takes it back when this program ends, however it does */
  return 1;
}

static u32 programs(void)
{
  static HANDLE (*snapshot)(DWORD, DWORD);
  static BOOL (*done)(HANDLE), (*first)(HANDLE, void *), (*next)(HANDLE, void *);
  static process_entry p;
  static struct { u32 id; int there; wchar_t exe[32]; } have[96];
  static int n, before;
  u32 id = 0;
  int i;
  if (!snapshot) {
    HANDLE t = dll_load("toolhelp.dll"), core = dll_load("coredll.dll");
    open_process = dll_function(core, "OpenProcess"); read_memory = dll_function(core, "ReadProcessMemory"); write_memory = dll_function(core, "WriteProcessMemory");
    done = dll_function(t, "CloseToolhelp32Snapshot"); first = dll_function(t, "Process32First"); next = dll_function(t, "Process32Next");
    snapshot = dll_function(t, "CreateToolhelp32Snapshot");
  }
  if (!snapshot || !done || !first || !next || !open_process || !read_memory || !write_memory) return 0;
  HANDLE h = snapshot(2 | 0x40000000, 0);              /* programs, without their heaps */
  if (h == INVALID_HANDLE_VALUE) return 0;
  for (i = 0; i < n; i++) have[i].there = 0;
  rival = 0;
  p.size = sizeof p;
  for (int ok = first(h, &p); ok; ok = next(h, &p)) {
    if (same_name(p.exe, L"dipo.exe")) id = p.id;
    for (i = 0; i < (int)(sizeof rivals / sizeof *rivals); i++) if (same_name(p.exe, rivals[i])) rival = 1;
    for (i = 0; i < n && have[i].id != p.id; i++) ;
    if (i == 96) continue;
    if (i == n) {
      n++; have[i].id = p.id;
      for (int k = 0; k < 32; k++) if (!(have[i].exe[k] = k < 31 ? p.exe[k] : 0)) break;
      if (before) LOG("[unit] %S has started", have[i].exe);
    }
    have[i].there = 1;
  }
  done(h);
  for (i = 0; i < n; ) if (have[i].there) i++; else { LOG("[unit] %S has ended", have[i].exe); have[i] = have[--n]; }
  before = 1;
  return id;
}

static int checksum(u32 from, u32 bytes, u32 *sum)     /* FNV-1a over whole words; 0: it cannot be read */
{
  static u32 part[1024];
  *sum = 0x811C9DC5u;
  for (u32 at = from, n; at < from + bytes; at += n) {
    n = from + bytes - at < sizeof part ? from + bytes - at : sizeof part;
    if (!peek(at, part, n)) { LOGE("[car] DiPO.exe cannot be read at %x, error %u", at, GetLastError()); return 0; }
    for (u32 i = 0; i < n / 4; i++) *sum = (*sum ^ part[i]) * 0x01000193u;
  }
  return 1;
}

static int known(void)
{
  u32 sum;
  if (!checksum(CODE, CODE_BYTES, &sum)) return LINK_CLOSED;
  for (unsigned i = 0; i < sizeof units / sizeof units[0]; i++)
    if (units[i].sum == sum) {
      unit = &units[i];
      LOG("[car] DiPO.exe is a known %s (%x)", unit->name, sum);
      return LINK_READY;
    }
  unit = 0;
  LOGE("[car] this DiPO.exe is another one: %x. Nothing is changed", sum);
  return LINK_OTHER;
}

/* ---- the call that the menu makes. The menu's programs call each other through shared memory: a number of the function and its
 * arguments go into the callee's queue, and two events are set: one for a callee that is in a call already, one that wakes it. After the
 * answer it waits, without a limit, for the first event once more, and does nothing else until then: no iPhone, no touches, no menu.
 * Shared memory of theirs has its size in front, 4 bytes. ---- */
typedef struct { u32 bytes, room, put, got, state, data[4]; } queue;
enum { QUEUE_ROOM = 0x10400, FREE = 0, CALLED = 1, DONE = 4 };      /* 2: it runs, 3: its answer did not fit */
static volatile queue *calls;
static HANDLE calls_lock, calls_event, calls_wake;

static void *shared(const wchar_t *name)               /* only if it is there already */
{
  HANDLE h = CreateFileMappingW(INVALID_HANDLE_VALUE, 0, PAGE_READWRITE, 0, 0x100, name);
  if (h && GetLastError() != 183) { CloseHandle(h); h = 0; }
  void *p = h ? MapViewOfFile(h, 2, 0, 0, 0) : 0;
  if (!p) LOGE("[car] there is no shared memory %S", name);
  return p;
}

static int find_calls(void)
{
  static wchar_t w[80];
  const u8 *list = shared(L"UI_FUNCDB_SHAREDINFO_MEMORY");
  if (!list) return 0;
  list += 4;
  int n = *(const int *)(list + 0x80), i, mine = -1;
  for (i = 0; i < n && i < 40; i++) {
    u32 id = *(const u32 *)(list + 0x2888 + 4 * i);
    if (id == dipo_id) mine = i;
  }
  if (mine >= 0) {
    const wchar_t *wake = (const wchar_t *)(list + 0x1488 + 128 * mine);
    LOG("[car] called as %d: %S, woken by %S", mine, (const wchar_t *)(list + 0x88 + 128 * mine), wake);
    calls_wake = CreateEventW(0, 0, 0, wake);
  }
  UnmapViewOfFile(list - 4);
  if (mine < 0) { LOGE("[car] DiPO.exe is not among the %d programs that can be called", n); return 0; }
  wsprintfW(w, L"UI_FUNCDB_QUEUE_FUNCTION_%02d", mine);
  volatile queue *q = shared(w);
  if (!q) return 0;
  if (q->room != QUEUE_ROOM) { LOGE("[car] its queue has another form: %x %x", q->bytes, q->room); return 0; }
  wsprintfW(w, L"UI_FUNCDB_QUEUE_SYNC_FUNCTION_%02d", mine);
  calls_lock = CreateMutexW(0, 0, w);
  wsprintfW(w, L"UI_FUNCDB_SERVER_FUNCWAIT_%02d", mine);
  calls_event = CreateEventW(0, 0, 0, w);
  if (!calls_lock || !calls_event || !calls_wake) return 0;
  calls = q;
  return 1;
}

/* words: the function's number, and what it is given. first: what has to be done right before, once the queue is ours; 0 from it: not to be called.
 * Gives the queue's last state, or FREE: it could not be called. The menu fills the queue without its lock, so one that has just changed is left alone. */
enum { REFUSED, CHANGED, LOOKED, AGAIN };              /* what `first` gives: no call; call, and something was changed for it; call, and nothing was: it may be asked again; not yet: ask again */
/* 1: the lock is ours. So it is with 0x80, too: a program has ended while it had it. Taken for a failure, it would stay locked for all others (nis057489's CarPlay Core) */
static int locked(HANDLE it, u32 ms) { u32 r = WaitForSingleObject(it, ms); return r == 0 || r == 0x80; }
static u32 call(const u32 *words, u32 n, u32 *took, int (*first)(void))
{
  if (!calls && !find_calls()) return FREE;
  for (int i = 0; i < 100; i++) {
    u32 put = calls->put, state = calls->state;
    Sleep(5);
    if (state != FREE || calls->state != FREE || calls->put != put || !locked(calls_lock, 200)) continue;
    int ours = calls->state == FREE && calls->put == put;
    if (ours && first) {
      int go = first();
      int filled = calls->state != FREE || calls->put != put;      /* by the menu, meanwhile */
      if (go == REFUSED || go == AGAIN || filled) { ReleaseMutex(calls_lock); if (go == LOOKED || go == AGAIN) continue; return FREE; }
    }
    if (ours) {
      calls->got = 0;
      for (u32 k = 0; k < n; k++) calls->data[k] = words[k];
      calls->put = 4 * n;
      __sync_synchronize();
      calls->state = CALLED;
      SetEvent(calls_event); SetEvent(calls_wake);
    }
    ReleaseMutex(calls_lock);
    if (!ours) continue;
    u32 t = GetTickCount();
    while (calls->state < 3 && GetTickCount() - t < 2000) Sleep(1);
    WaitForSingleObject(calls_lock, 1000);             /* it has the lock until it has cleared the event for the wait after its answer */
    state = calls->state;
    calls->state = FREE;
    ReleaseMutex(calls_lock);
    SetEvent(calls_event);
    *took = GetTickCount() - t;
    return state;
  }
  LOGE("[car] its queue does not get free: %u", calls->state);
  return FREE;
}

static int lent;                                       /* the camera or a call has the screen, and "CarPlay" is noted meanwhile, see lend() */
static int lent_over;                                  /* the menu has said that this is over */
static u32 lent_word;                                  /* what the menu said then: which of the two it is */
static u32 said = 99;                                  /* what the menu itself said last, before we asked for the screen; 99: we have not yet */
/* DiPO.exe answers the menu's call at once and notes the word some milliseconds later (6 to 14 were seen). A call of ours in between would take its place, and the
 * camera's word would be lost. So a word in the queue that is neither noted nor ours is waited for. If it is never noted, it has been passed over, or our own note
 * went over it: then it does not count any more. After nis057489's CarPlay Core. */
enum { UNHEARD_MS = 300 };                             /* less than call() goes on trying */
static u32 our_word = 99;                              /* what say() said last */
static int unheard(void)
{
  static u32 since, which;
  u32 last = calls->data[1], t = GetTickCount();
  if (calls->data[0] || last == word(STATUS) || last == our_word || last == said || (lent && !lent_over && last == lent_word)) { since = 0; return 0; }
  if (!since || last != which || t - since > 1000) {   /* waited for some time ago, in vain: this may be a new one */
    since = t | 1; which = last; LOG("[car] the menu has just said %u, which is not noted yet", last);
  }
  return (int)(t - since) < UNHEARD_MS;
}
static u32 say_from;
static int say_went;                                   /* the last word has reached DiPO.exe, with or without an answer: it will be taken in, however late */
static int unsaid(void)                                /* the menu has said nothing since: asked again once the queue is ours, so that our word never comes after the camera's */
{
  if (unit->terms && unheard()) return AGAIN;
  if (!unit->terms || word(STATUS) == say_from) return LOOKED;
  LOG("[car] the menu was faster, and says %u: nothing is said", word(STATUS));
  return REFUSED;
}
static int say(u32 what, u32 from)                     /* function 0: what is on the screen now. from: what is noted as said */
{
  const u32 words[] = { 0, what };
  say_from = from;
  u32 took = 0, state = call(words, 2, &took, unsaid);
  say_went = state != FREE && state != CALLED;
  if (state != FREE) our_word = what;
  if (state == DONE) LOG("[car] said that %u is on the screen, done after %u ms", what, took);
  else if (state != FREE) LOGE("[car] said that %u is on the screen, but no answer: %u", what, state);
  return state == DONE;
}

/* A 3.0's DipoClient.dll makes a new object for each connection and adds it to a list, but tells every iPhone what is in the first one.
 * The client only has the newest, and none while no iPhone is there. The list: 0x56, 1, ...; +0x1C: how many; +0x20 -> they.
 * From kaamo5's Lysview. */
enum { TOLD_FPS = 0x10, TOLD_SIZE = 0x18, TOLD_WORDS = 4 };       /* in such an object: pictures a second; width, height, both in mm */
enum { LIST_KIND = 0x156, LIST_COUNT = 7, LIST_ITEMS = 8, LIST_WORDS };
static u32 told_first(u32 client)
{
  static int said_so;
  u32 list, head[LIST_WORDS];
  if (unit->dll) {
    u32 code = word(unit->dll);
    if (code && peek(code + unit->list, &list, 4)) {
      if (!list) return 0;
      if (peek(list, head, sizeof head) && (head[0] & 0xFFFF) == LIST_KIND) return head[LIST_COUNT] ? word(head[LIST_ITEMS]) : 0;
    }
    if (!said_so) { said_so = 1; LOGE("[car] the list of what iPhones are told cannot be read (%x, error %u): the size may be wrong after the iPhone was unplugged", code, GetLastError()); }
  }
  return client ? word(client + unit->told) : 0;
}

/* ---- marks: files in data\\ that say what was begun, for the next start of the app ---- */
typedef wchar_t file_name[300];
static const wchar_t *name_in(file_name w, const wchar_t *name) { wsprintfW(w, L"%s%s", g_data, name); return w; }
static const wchar_t *kept(const wchar_t *name) { static file_name w[2]; static int i; i ^= 1; return name_in(w[i], name); }      /* only on the thread that does all this */
static int there(const wchar_t *name) { return GetFileAttributesW(kept(name)) != 0xFFFFFFFFu; }
static int leave_mark(const wchar_t *name)
{
  file_name w;
  DWORD put;
  HANDLE h = CreateFileW(name_in(w, name), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL | WRITE_AT_ONCE, 0);
  if (h == INVALID_HANDLE_VALUE) { LOGE("[car] %S cannot be written, error %u", name, GetLastError()); return 0; }
  if (!WriteFile(h, "1", 1, &put, 0) || !FlushFileBuffers(h)) LOGE("[car] %S may be lost if the unit goes down now, error %u", name, GetLastError());
  CloseHandle(h);
  return 1;
}
int carplay_mark(const wchar_t *name, int on) { file_name w; if (on) return leave_mark(name); DeleteFileW(name_in(w, name)); return 1; }      /* on any thread */
int carplay_marked(const wchar_t *name) { file_name w; return GetFileAttributesW(name_in(w, name)) != 0xFFFFFFFFu; }

/* ---- what is going on in DiPO.exe ---- */
enum { DIPO_ALONE = 1, DIPO_WAITS = 2, DIPO_STARTED = 4, DIPO_FAILED };      /* DiPO.exe's note, is.session. ALONE: no iPhone; WAITS: for the phone's network connection */
static int careful;                                    /* the last start ended badly: nothing is done that was not tapped for */
static int rejoins, since_then;                        /* see rejoin() */
static int rejoin_known(void), needs_cable(void);
static struct { u32 client, settings, told, screen, input, session, status, owner, stream; } is;
static int between;                                    /* the iPhone's session has been ended by rejoin(), and the next one has not begun */
static const u32 unit_size[6] = { 748, 480, 134, 86, 8, 60 };      /* 748 pixels are 134 mm. The last one: the most pictures a second */
/* The unit asks for 60 a second itself. Asked for that, in a car, the iPhone sent 31 to 36, and 45 to 60 while something was scrolled. The decoder kept up, but the display took no more
 * than 30, as the decoder waited for each picture to be drawn. Since 0.1.14 it does not wait on a 3.0 (graph30.c, drawer()), so 60 are asked for there. Seen in a car, while
 * something is scrolled: 55 come and 30 are shown. With 30 asked for (0.1.19) only 25 came and were shown: an iPhone leaves some out, and then there is no other one to be shown instead.
 * If 60 do harm, see draw_as_before(), all is as it was in 0.1.13. Elsewhere it is 30. */
enum { FPS = 5, FPS_WANTED = 60, FPS_SAFE = 30 };
static volatile int anew;                              /* the iPhone is to connect once more although its size is right, see carplay_anew() */
static u32 usual_size[] = { FULL_W, FULL_H, 134, 153, 8, FPS_SAFE };      /* the last one: see draw_first() */
/* More points on the same millimetres, which the renderer makes smaller again. The unit's decoder takes 80 to 1920 x 80 to 1080 (READ in its DecoderFilterH264.dll), and the renderer
 * wants multiples of 4: 940 x 1080 fills the place, 0.4 % out of shape. From kaamo5's Lysview. Seen in a car (0.1.16 to 0.1.19):
 * with 30 a second asked for 26 come and are shown while something is scrolled, as in the usual size. With 60 some 52 come and 28 are shown, and none piles up (0.1.20). */
/* Since 0.6.0 it is told as larger, too, as Mjolnir does since 0.1.26: an iPhone takes 2 or 3 pixels for a point, by how close they are, so that there is more room and smaller writing, and not only finer lines */
static u32 high_size[] = { HIGH_W, HIGH_H, 177, 203, 8, FPS_WANTED };
/* One size between the two, for CarPlay and the driver map in the one decoder: whole blocks of 16 both ways, so that nothing of them is cut off; 3465 of them, where level 3.1 allows for 3600 and 940 x 1080 needs 4080; and 15 % less memory for each
 * kept picture. resize.c says when, see fine_ends() there. Not seen in a car yet */
static const u32 fine_sizes[2][4] = { { HIGH_W, HIGH_H, 177, 203 }, { MID_W, MID_H, 158, 180 } };
static int is_fine(const u32 *v) { return !memcmp(v, fine_sizes[0], sizeof *fine_sizes) || !memcmp(v, fine_sizes[1], sizeof *fine_sizes); }
enum { SIZE_WORDS = sizeof unit_size / sizeof *unit_size };
enum { AS_UNKNOWN = -1, AS_UNIT, AS_USUAL, AS_HIGH };
static const u32 *size_as(int as) { return as == AS_HIGH ? high_size : as == AS_USUAL ? usual_size : unit_size; }
static int chosen_as = AS_USUAL;                       /* what an iPhone is told while the app is open */
static int phone_as = AS_UNKNOWN;                      /* what the connected iPhone was told */
static int by_note = AS_UNIT;                          /* what a note says that the connected iPhone was told, if that is not what is chosen: until its picture shows whether it is true */
static h264_sps stream_is;                             /* what the phone sends; 0 x 0: nothing yet */
static int sent_as(void)                               /* the same by its picture; AS_UNKNOWN: none is there, or of another size */
{
  int as = AS_USUAL;
  if (stream_is.width > FULL_W && stream_is.height > FULL_H) return AS_HIGH;      /* also if it is not that size to the point: only an iPhone that was told it sends more than the place has */
  while (as > AS_UNKNOWN && (stream_is.width != (int)size_as(as)[0] || stream_is.height != (int)size_as(as)[1])) as--;
  return as;
}

/* The first iPhone after the unit's start is told the size in the settings, which is then noted down for all that follow. From then on the settings only scale touches:
 * dipo_ui_touch_event in DipoClient.dll divides a finger's place, in points of the screen, by their width and height, and drops what is beyond them (READ there). So once
 * the iPhone's picture is there they have to be the size that it is SHOWN in, also if it is a finer one. Found by kaamo5 (Lysview 0.2.1). */
static int size_in(const u32 *v, int n)                /* with 30 or 60 a second: another version of this app may have written it */
{
  for (int as = AS_HIGH; as > AS_UNIT; as--)
    if ((as == AS_HIGH ? is_fine(v) && (n <= 4 || v[4] == high_size[4]) : !memcmp(v, size_as(as), 4u * (u32)(n < FPS ? n : FPS))) && (n <= FPS || v[FPS] == FPS_WANTED || v[FPS] == FPS_SAFE)) return as;
  return !memcmp(v, unit_size, 4u * (u32)n) ? AS_UNIT : AS_UNKNOWN;
}
static int set_settings(int as)
{
  const u32 *to = size_as(as);
  box_step("the picture size in DiPO.exe's settings becomes %ux%u", to[0], to[1]);
  return poke(is.settings, to, 4 * SIZE_WORDS);
}
static int set_told(int as)
{
  const u32 *to = size_as(as);
  box_step("the next iPhone is told %ux%u, up to %u pictures a second", to[0], to[1], to[FPS]);
  return poke(is.told + TOLD_SIZE, to, 4 * TOLD_WORDS) && poke_word(is.told + TOLD_FPS, to[FPS]);
}
static int sizes(void)                                 /* does what the page has asked for; gives carplay_size, or -1: out of reach */
{
  static u32 unknown;                                  /* the last note that did not hold a size we know */
  u32 v[SIZE_WORDS], t[TOLD_WORDS];
  int wish = new_size;
  if (!is.settings || !peek(is.settings, v, sizeof v)) return 0;
  if (is.told && !peek(is.told + TOLD_SIZE, t, sizeof t)) is.told = 0;
  /* the next iPhone. While nothing is noted down it is told the settings, which may be there for touches: then it is to be what was chosen */
  int has = size_in(v, SIZE_WORDS), next = is.told ? size_in(t, TOLD_WORDS) : has > AS_UNIT ? chosen_as : has, noted = next;
  if (is.told && next < 0) {                           /* never written to: it may be anything */
    if (unknown != is.told) { unknown = is.told; LOGE("[car] what iPhones are told is not a size we know, left alone: %x: %x %x %x %x", is.told, t[0], t[1], t[2], t[3]); }
    new_size = 0;                                      /* no iPhone would get the size that is wished for */
    return has > 0 ? 3 : 0;
  }
  /* the finer picture has been taken back, by a start after a crash: nobody is to get it, also if the size is left alone otherwise */
  if (is.told && next == AS_HIGH && chosen_as != AS_HIGH) { if (!set_told(AS_USUAL)) return -1; next = AS_USUAL; }
  int alone = is.session <= 1 || !is.told || between;  /* no iPhone, or none has been told a size yet, though the first may be connecting */
  if (has < 0) {
    if (!wish) return 0;
    LOGE("[car] not the size that was expected, left alone: %ux%u, %ux%u mm, %x, %u a second", v[0], v[1], v[2], v[3], v[4], v[5]);
    return -1;
  }
  /* the unit's decoder has the driver map as well, in the same size: 26 to 30 of each a second are about what it did with the usual size (31 of the map in a car, 29 December 2026), and more of the finer one would be too many */
  if (wish) memcpy(high_size, fine_sizes[map_middle()], sizeof *fine_sizes);
  if (wish) high_size[FPS] = look_is(LOOK_SMOOTH) && map_wide() ? FPS_SAFE : FPS_WANTED;
  if (wish) {
    int as = wish > 0 ? chosen_as : AS_UNIT;
    if (is.told || is.session <= 1) new_size = 0;      /* or the first iPhone is just connecting: once more when it is noted down */
    if (is.told && (next != as || t[0] != size_as(as)[0] || word(is.told + TOLD_FPS) != size_as(as)[FPS]) && !set_told(as)) return -1;
    next = as;
  }
  int comes = is.session > 1 && !between ? resize_both ? AS_USUAL : sent_as() : AS_UNKNOWN;      /* resize_both: an iPhone that knows both sizes may begin a new stream for the small one */
  if (comes != AS_UNKNOWN) {
    phone_as = comes;
    if (by_note && comes == by_note) rejoins = 0;      /* it is true, so it is left as it is. Else it may still be made to connect once more */
    by_note = AS_UNIT;
  }
  else if (alone) phone_as = next;
  /* there before the app was opened. If that is after a crash, the settings may be there for touches: then it was most likely told what is noted */
  else if (phone_as == AS_UNKNOWN) phone_as = has == AS_USUAL && noted == AS_HIGH ? AS_HIGH : has;
  int to = comes != AS_UNKNOWN ? comes ? AS_USUAL : AS_UNIT : alone ? next : has;
  if ((to != has || v[0] != size_as(to)[0] || v[FPS] != size_as(to)[FPS]) && !set_settings(to)) return -1;
  if (is.session <= DIPO_ALONE || between) anew = 0;   /* no iPhone is there: the next one hears all */
  return !next ? phone_as ? 3 : 0 : phone_as == next && !anew ? 2 : 1;
}

/* ---- the unit's player: its decoder is set up for 748 x 480. See guard() ---- */
enum { ALL, FIRST, NONE };                             /* what it gets of the stream: all; to be seen by the first picture; nothing */
static volatile int player_gets;
static const volatile u32 *guarded;                    /* once the guard runs: how much is in the ring */

static int rounds;                                     /* how often take_back() has waited for it */
static int told_other;                                 /* our word at the end of it, see take_back(), is on its way. A second one could come after the camera's, if that is back on by then */
static int passed_over(void) { return word(is.input + 0x38) == 1; }      /* the menu has said "CarPlay" since */

static u32 client_dll(void);
int carplay_read(u32 at, void *to, u32 n) { return peek(at, to, n); }      /* on the worker's thread only */
u32 carplay_manager(void) { return unit && unit->rejoin ? unit->rejoin->info : 0; }      /* what has the song, and what the iPhone's calls are looked up by */
static struct { u32 pictures, bytes, keys, most, freed; } count;      /* of the stream's pictures, since its beginning */
static void look_for_call(int phone);
volatile int carplay_sound;                            /* who has the sound, as the phone says: 1 it, 2 the car, 0 not known */
static int look(void)                                  /* 0: DiPO.exe is not there any more */
{
  static u32 told[4] = { 99, 99, 99, 99 };
  u32 client;
  u8 stream = 0;
  if (!peek(CLIENT, &client, 4)) return 0;
  is.client = client;
  is.settings = client ? word(client + unit->settings) : 0;
  if (is.settings) is.settings += 0x60;
  is.told = told_first(client);
  is.screen = word(SCREEN); is.input = word(INPUT);
  is.session = word(SESSION); is.status = word(STATUS); is.owner = is.screen ? word(is.screen + 0x1C) : 0;
  if (lent && is.status == SAID_CARPLAY && !passed_over()) is.status = lent_word;      /* that is our own note, see lend(). Whoever the owner is: another session of the iPhone makes it the car, though the camera is still there */
  peek(STREAM, &stream, 1); is.stream = stream;
  if (guarded && !is.stream && (player_gets == ALL || !*guarded)) player_gets = FIRST;
  if (told[0] != is.session || told[1] != is.status || told[2] != is.owner || told[3] != is.stream)
    LOG("[car] iPhone %u, on the screen %u, owner %u, stream %u; the display's mode %d", told[0] = is.session, told[1] = is.status, told[2] = is.owner, told[3] = is.stream, graph30_mode());
  int phone = is.session == 3 || is.session == 4;
  static u32 has;                                      /* the phone's own answer, which is.owner does not tell */
  u32 has_now = unit->rejoin && phone ? word(unit->rejoin->screen) : 0;
  if (has_now != has) { has = has_now; if (has) LOG("[car] the phone says that %s has the screen", has == 1 ? "it" : has == 2 ? "the car" : "somebody else"); }
  static u32 sounds;                                   /* the same about the sound. A driver said that voice control stops his music (29 December 2026): nothing here touches the sound, but the log can show who had it, and when */
  u32 sounds_now = unit->rejoin && phone ? word(unit->rejoin->sound) : 0;
  carplay_sound = (int)sounds_now;
  if (sounds_now != sounds) { sounds = sounds_now; if (sounds) LOG("[car] the phone says that %s has the sound", sounds == 1 ? "it" : sounds == 2 ? "the car" : "somebody else"); }
  static int refused;                                  /* then the page says that it is out of reach */
  int size = refused ? 0 : sizes();
  if (size < 0) refused = 1;
  if (refused) size = new_size = 0;
  carplay_size = size;
  carplay_again = unit->rejoin && rejoins > 0 && !(phone && needs_cable());
  carplay_covered = is.owner == OWNER_FORCED || graph30_covered();
  look_for_call(phone);
  carplay_hold = careful ? 2 : carplay_covered;
  carplay_link = refused ? LINK_CLOSED : phone ? LINK_PHONE : LINK_READY;
  second_tick(GetTickCount());
  song_look(GetTickCount(), phone && !between);
  const resize_car c = { dipo, client_dll(), peek, poke, wanted && full && is.session > DIPO_ALONE, carplay_covered, count.pictures, count.keys };
  sound_look(&c);
  if (resize_due()) resize_look(&c);
  if (is.session <= DIPO_WAITS || between) resize_both = 0;
  return 1;
}

/* ---- the picture's place, for touches ---- */
static u32 area_was[4];
static void place_touches(const u32 *a)
{
  u32 v[4], thread = word(is.input + 8);
  if (is.input && peek(is.input + 0xC, v, 16) && memcmp(v, a, 16)) {
    if (!area_was[2]) memcpy(area_was, v, 16);
    LOG("[car] touches: from %u,%u %ux%u to %u,%u %ux%u", v[0], v[1], v[2], v[3], a[0], a[1], a[2], a[3]);
    poke(is.input + 0xC, a, 16);
  }
  if (thread && peek(thread + 0xF0, v, 16) && memcmp(v, a, 16)) poke(thread + 0xF0, a, 16);
}

/* ---- taking the screen for the phone, and giving it back ---- */
static int taken;
static const u8 no = 0;

static int wait_status(u32 v, u32 from)                /* a call is only noted down; its one thread for all of this comes to it later. Neither of the two: the menu spoke */
{
  u32 t = GetTickCount(), is_now = from;
  for (; GetTickCount() - t < 3000; Sleep(5)) {
    is_now = word(STATUS);
    if (is_now == v) { LOG("[car] %u taken in after %u ms", v, GetTickCount() - t); return 1; }
    if (is_now != from) break;
  }
  LOGE("[car] %u is not taken in; it is %u", v, is_now);
  return 0;
}

/* What is known of DiPO.exe is up to 250 ms old, and the camera or a call may come at any moment. DiPO.exe notes the owner for them first and then the word.
 * So both are looked at again around each of our own notes, on a 3.0, and theirs is put back if ours has gone over it. */
static int forced_now(void)                            /* right after a word has been noted. 1: the camera or a call has come just then */
{
  if (!unit->terms || word(is.screen + 0x1C) != OWNER_FORCED) return 0;
  LOG("[car] the camera or a call has come at the same moment: that stays noted");
  poke_word(STATUS, SAID_CAMERA);
  return 1;
}
static int note_phone(void)                            /* the screen is noted as the phone's; 0: it is not */
{
  u32 at = is.screen + 0x1C;
  if (!unit->terms) return poke_word(at, OWNER_PHONE);
  if (word(at) == OWNER_FORCED || !poke_word(at, OWNER_PHONE)) return 0;
  if (word(STATUS) > SAID_CALL) return 1;
  LOG("[car] the camera or a call has come at the same moment: the screen stays noted as theirs");
  poke_word(at, OWNER_FORCED);
  return 0;
}

static int car_takes(u32 noted)                        /* the menu says that something else is on the screen; that is news, as CarPlay is noted as what it said last. noted: what it is now */
{
  if (unit->terms && word(STATUS) != noted) return 0;
  int ok = poke_word(STATUS, SAID_CARPLAY) && !forced_now() && say(SAID_OTHER, SAID_CARPLAY) && wait_status(SAID_OTHER, SAID_CARPLAY);
  if (ok && word(STATUS) == SAID_OTHER) { poke_word(STATUS, said); forced_now(); }      /* anything else is the menu's own word, and stays. Not taken in yet: it has to be news still when it is */
  return ok;
}

/* A 3.0 tells each new iPhone that the car has the screen and that it may never take it. Only when the car takes the screen back from the unit's
 * own CarPlay does it say "you may, if the user wants it". Until then the phone answers our question with "the car has the screen". So the car is
 * made to take the screen back once before we ask. DiPO.exe says "never" again for each session, and an iPhone that connects once more begins
 * several within some seconds (seen in a car). So it is looked at afterwards, and done again if need be. */
enum { PHONE_HAS_IT = 1 };                             /* rejoin_desc.screen */
enum { LET_NOT, LET_ASK, LET_TAKEN };                 /* it failed, and the phone would refuse; it may be asked; it has taken the screen by itself */

/* From the moment in which the phone may take the screen, it can do so by itself, before it is asked. DiPO.exe then has the menu change to its own CarPlay page if the car is noted as the
 * owner, and that ends this app. Seen in a car on 28 December, with an iPhone that was new to it: the page went 0.3 s after the permission. But DiPO.exe passes over all that the phone says
 * of the screen while it is noted as the camera's. So that is noted until the phone is asked. "CarPlay" and "other" from the menu count as ever
 * meanwhile and make the car the owner. The camera or a call then finds the screen noted as its own already: DiPO.exe does not tell the phone of it, passes over whatever the phone says, and takes the screen back
 * at the end, as ever. A further session of the phone begins with "never" as ever, and is allowed once more.
 *
 * After our question it is noted as the owner itself, and all is well whether it says yes or nothing. But a no makes the car the owner once more, and a yes can be right behind it. Seen in a car on 28 December,
 * with an iPhone that had only been there for a second: the no came 453 ms after the question, the yes 40 ms after that, and the car's own page came. So it is the same again after a no.
 *
 * An iPhone without a cable, through a device in the car's USB port, first says yes and sends four whole pictures, which the decoder still holds. A second later it gives the screen back, and 1.3 s after that it takes it by
 * itself, for its real pictures. Seen in a car on 29 December, each time such a connection was new, and each time the car's own page came. So that no counts as well, and is waited for longer. */
enum { ANSWER_OF_IT_MS = 500, TAKES_AGAIN_MS = 3000 };      /* so long it is waited for: usually; after it has given the screen back */
static void log_answers(void);
static int phone_took_it(u32 no_after, u32 most)       /* most: so many ms, as the phone's answer to the permission must not come after our question. no_after: so many ms after that it has said no; 0: it has not. 1: it has taken the screen */
{
  enum { LOOK_MS = 5 };
  u32 at = is.screen + 0x1C, from = GetTickCount();
  int had = !unit->rejoin || word(unit->rejoin->screen) == PHONE_HAS_IT, took = 0;
  int kept_off = word(at) == OWNER_CAR && word(STATUS) == said && poke_word(at, OWNER_FORCED);
  if (no_after) { LOG(most > ANSWER_OF_IT_MS ? "[car] the iPhone gives the screen back, %u ms after it was asked, and nothing of its picture was seen: it may take it again by itself" : "[car] the iPhone says no, %u ms after it was asked: it is asked again", no_after); log_answers(); }      /* only now, as each ms counts */
  while (!took && !ending && word(STATUS) == said && (!kept_off || word(at) == OWNER_FORCED) && GetTickCount() - from < (kept_off ? most : ANSWER_OF_IT_MS)) {      /* the owner is another one: the iPhone has gone */
    if (carplay_live == LIVE_ASKED || carplay_live == LIVE_NO) carplay_live = wanted && full ? LIVE_ASKED : LIVE_NO;      /* the page says at once that it was stopped. It is waited for all the same: the iPhone may still take the screen */
    Sleep(LOOK_MS);
    took = !had && word(unit->rejoin->screen) == PHONE_HAS_IT;
  }
  if (!kept_off || word(at) != OWNER_FORCED || word(STATUS) <= SAID_CALL) return took && word(at) == OWNER_PHONE;      /* the menu has said something, or the camera or a call is there: it is right as it is */
  poke_word(at, ending || word(STATUS) != said ? OWNER_CAR : OWNER_PHONE);
  if (word(STATUS) <= SAID_CALL) { poke_word(at, OWNER_FORCED); return 0; }      /* just then, see note_phone() */
  return took;
}
static int let_go(u32 no_after, u32 most)              /* see phone_took_it() */
{
  enum { TAKE = 1, NEVER = 1000, TIMES = 6 };
  u32 t[5];                                            /* what the car did last, how urgent, and who may do when: take, borrow, end a loan */
  if (!unit->terms || !is.screen || is.owner != OWNER_CAR) return LET_ASK;
  int took = no_after ? phone_took_it(no_after, most) : 0;
  for (int n = 0;; n++) {
    if (ending || word(STATUS) != said) return LET_ASK;      /* take() looks at that */
    if (took) { LOG("[car] the iPhone has taken the screen by itself"); return LET_TAKEN; }
    if (!peek(is.screen + unit->terms, t, sizeof t)) return LET_NOT;
    LOG("[car] the car has the screen: %u, %u, taking %u, borrowing %u, ending %u", t[0], t[1], t[2], t[3], t[4]);
    if (t[0] == TAKE && t[2] != NEVER) return LET_ASK;      /* after a refusal it is not TAKE */
    if (n == TIMES) { LOG("[car] the phone still may not take it, after %d times: asked all the same", n); return LET_ASK; }
    if (!note_phone()) return LET_NOT;
    if (!car_takes(said)) {                            /* all as it was, so that nothing happens when it is taken in late */
      if (word(is.screen + 0x1C) == OWNER_PHONE) poke_word(is.screen + 0x1C, OWNER_CAR);
      if (word(STATUS) == SAID_CARPLAY) poke_word(STATUS, said);
      return LET_NOT;
    }
    took = phone_took_it(0, ANSWER_OF_IT_MS);
  }
}

static int left_meanwhile(void)                        /* the driver has left full view, or stopped, while it was waited for: the phone is not asked, as its yes would only come when the screen is the car's again, and bring up the car's own page */
{
  u32 at = is.screen + 0x1C;
  if (!unit->terms || !is.screen || (unit->rejoin && word(unit->rejoin->screen) == PHONE_HAS_IT)) return 0;      /* it has the screen: that is given back as ever */
  LOG("[car] not wanted any more: the iPhone is not asked");
  if (word(at) == OWNER_PHONE && poke_word(at, OWNER_CAR) && word(STATUS) <= SAID_CALL) poke_word(at, OWNER_FORCED);      /* the camera, just then */
  return 1;
}

static int by_itself;                                  /* the phone has taken the screen without our question */
/* As the screen is already noted as the phone's, DiPO.exe asks the phone but does not ask the menu to switch to its own CarPlay page,
 * which would end this one. Then its note of what the menu said is put back, so that the menu's next word counts as news. */
static int take(u32 no_after, u32 most)                /* see phone_took_it() */
{
  said = is.status;
  if (unit->terms && word(STATUS) != said) return 1;
  if (unit->terms) poke(ASK, &no, 1);                  /* the menu has said "CarPlay" while the iPhone was away: that question would go out with the next word, and get in the way of ours */
  int may = let_go(no_after, most);
  if (ending || word(STATUS) != said) return 1;        /* the menu has said something since: worker() begins anew */
  if (!may) return unit->terms && word(is.screen + 0x1C) == OWNER_FORCED;      /* 1: the camera, a call */
  if (may == LET_ASK && !(wanted && full) && left_meanwhile()) return 1;
  by_itself = may == LET_TAKEN;
  u8 ask = may != LET_TAKEN;                           /* the menu's "CarPlay" is told all the same: DiPO.exe gets the touches ready with it */
  box_step(ask ? "asking the phone for its screen; the menu said %u" : "the phone has its screen already; the menu said %u", said);
  if (!is.screen) return 0;
  if (!note_phone()) return unit->terms && (word(STATUS) != said || word(is.screen + 0x1C) == OWNER_FORCED);      /* 1: the camera, a call */
  if (!poke_word(ASK_KIND, 0) || !poke(ASK_NOT, &no, 1) || !poke(ASK, &ask, 1) || !say(SAID_CARPLAY, said)) {
    poke(ASK, &no, 1);
    if (!unit->terms || word(is.screen + 0x1C) == OWNER_PHONE) poke_word(is.screen + 0x1C, is.owner);
    return unit->terms && word(STATUS) != said;
  }
  taken = 1;
  if (!wait_status(SAID_CARPLAY, said)) return word(STATUS) != said;      /* 1: the menu was faster, and worker() sees it */
  poke_word(STATUS, said);
  is.status = said;
  if (forced_now()) { taken = 0; is.status = SAID_CAMERA; }
  return 1;
}

/* If the phone had the screen before the camera or a call, the menu of a 3.0 says "CarPlay" when that is over, though this page is still there. DiPO.exe
 * then gives the screen up and asks the phone, which answers twice: that the car has it, and that it has it itself. With the second answer DiPO.exe has the
 * menu change to its own CarPlay page, which ends this app: seen in a car, twice. Noting the phone as the owner after that word is no help, as the first
 * answer undoes it (0.1.8 did that). But DiPO.exe passes over a word that it has noted already. So "CarPlay" is noted while the camera still has the screen:
 * any other word counts as ever, and of "CarPlay" there only remains the mark at INPUT + 0x38, which stays and can be read at any later time. */

static void lend(void)
{
  enum { NEVER = 1000, MAY_TAKE = 2 };                 /* the terms, see let_go() */
  if (!is.input || word(STATUS) != is.status || !poke_word(is.input + 0x38, 0)) return;      /* the mark: DiPO.exe does the same, but only after it has noted the word */
  lent_word = is.status; told_other = rounds = 0; lent_over = 0;
  lent = poke_word(STATUS, SAID_CARPLAY);
  if (lent && word(is.screen + 0x1C) != OWNER_FORCED) {      /* over at the same moment; or only the iPhone's session has ended, or another has begun, and the camera is still there */
    u32 t[5];
    int still = !peek(is.screen + unit->terms, t, sizeof t) || t[MAY_TAKE] == NEVER;      /* the menu's next word would have allowed it */
    lent = 0;
    if (word(STATUS) == SAID_CARPLAY && !passed_over()) poke_word(STATUS, still ? lent_word : SAID_OTHER);
    LOG("[car] the owner has changed at the same moment: %s", still ? "the camera or the call is still there" : "it is over");
  }
  LOG("[car] the menu says %u: the screen is lent, and \"CarPlay\" is noted meanwhile: %d", lent_word, lent);
}

static int take_back(void)                             /* 0: DiPO.exe has not taken it in yet; it can need some seconds */
{
  LOG("[car] the camera or a call is over, and the menu says CarPlay: the car takes the screen first");
  lent_over = 1;                                       /* that word again would be a new camera */
  if (!told_other) { say(SAID_OTHER, SAID_CARPLAY); told_other = say_went; }
  if (!told_other && word(STATUS) != SAID_CARPLAY) return 1;      /* the menu was faster */
  return wait_status(SAID_OTHER, SAID_CARPLAY) || word(STATUS) != SAID_CARPLAY;
}

/* This page goes meanwhile: the menu's next word is to count as ever, and one that was passed over as well. If the iPhone's session has ended, that has made the car the owner, though the camera is still there */
static void lent_end(void)
{
  if (!lent) return;
  lent = 0;
  u32 owner = word(is.screen + 0x1C);
  if (word(STATUS) != SAID_CARPLAY || (owner != OWNER_FORCED && owner != OWNER_CAR)) return;
  if (owner == OWNER_CAR && carplay_link != LINK_PHONE && !passed_over() && (calls || find_calls()) && !calls->data[0] && calls->data[1] == SAID_CARPLAY) return;      /* it is over: without an iPhone DiPO.exe leaves no mark, but the menu's last call is still to be seen */
  poke_word(STATUS, lent_word);
  Sleep(20);                                           /* the mark comes a moment after the word */
  int again = passed_over() && word(STATUS) == lent_word;
  LOG("[car] the menu's word is noted again: %u%s", lent_word, again ? "; it has said CarPlay since" : "");
  if (again) say(SAID_CARPLAY, lent_word);
}

/* An iPhone whose session ends during the camera or a call makes the car the owner of the screen, and may be back soon: it comes and goes some times within seconds (seen in a car), and the quiet connecting once more
 * does it, too. The menu's word still says who is there, but nobody lends any more, and after it the car's own page comes. So the screen is noted as the camera's once more, already while the iPhone is away, as it
 * may be back only a moment before the camera is over. Not at once, as DiPO.exe notes the owner some moments before the word. */
static void still_on(u32 now)
{
  enum { SURE_MS = 100 };
  static u32 since;
  u32 at = is.screen + 0x1C, noted = word(STATUS);
  if (carplay_link == LINK_CLOSED || is.status > SAID_CALL || is.owner != OWNER_CAR || !is.screen) { since = 0; return; }
  if (!since) since = now | 1;
  if ((int)(now - since) < SURE_MS || !poke_word(at, OWNER_FORCED)) return;
  since = 0;
  Sleep(20);
  if (word(STATUS) != noted && word(STATUS) > SAID_CALL) {      /* over at the same moment */
    if (word(at) == OWNER_FORCED) poke_word(at, OWNER_CAR);
    return;
  }
  is.owner = word(at);
  LOG("[car] the car is noted as the owner, but the menu still says %u: the camera or the call has the screen", is.status);
}

/* The other way round: this app has noted the screen as the camera's, see phone_took_it(), and was ended just then. DiPO.exe passes over the phone's answers for as long as that stays, so nothing would come */
static void not_on(u32 now)
{
  enum { SURE_MS = 1000 };
  static u32 since;
  u32 at = is.screen + 0x1C;
  if (carplay_link == LINK_CLOSED || (is.status != SAID_OTHER && is.status != SAID_MEDIA) || is.owner != OWNER_FORCED || lent || graph30_covered() || !is.screen) { since = 0; return; }
  if (!since) since = now | 1;
  if ((int)(now - since) < SURE_MS || word(STATUS) != is.status || !poke_word(at, OWNER_CAR)) return;
  since = 0;
  if (word(STATUS) <= SAID_CALL) { poke_word(at, OWNER_FORCED); return; }      /* just then */
  is.owner = word(at);
  LOG("[car] the camera is noted as the owner, but the menu has said %u for a second: the car has the screen", is.status);
}

/* What has become of the loan, at each look. NOT: nothing new; LOOK: something, and all is to be looked at anew; OVER: the car has the screen, or whoever the menu named; DEAF: over, but DiPO.exe does not answer */
enum { LENT_NOT, LENT_LOOK, LENT_OVER, LENT_DEAF };
static int lent_goes(void)
{
  enum { ROUNDS = 4 };
  if (!lent && is.owner == OWNER_FORCED && is.status == SAID_CARPLAY && is.input) { lent = 1; told_other = rounds = 0; lent_word = SAID_CAMERA; return LENT_LOOK; }      /* of an app that broke off there */
  if (lent && is.status > SAID_CALL) {
    if (is.status == SAID_CARPLAY && is.owner == OWNER_FORCED && !take_back()) return ++rounds < ROUNDS ? LENT_LOOK : LENT_DEAF;
    lent = 0;
    if (word(STATUS) == SAID_CARPLAY && word(is.screen + 0x1C) == OWNER_CAR) { poke_word(STATUS, SAID_OTHER); forced_now(); }      /* that is still our own note: "CarPlay" is to be news when the driver opens the car's own page */
    return LENT_OVER;
  }
  if (lent && word(STATUS) != SAID_CARPLAY) { lent = 0; return LENT_LOOK; }      /* the menu has said something else meanwhile, a call during the camera for one: it is looked at anew, and lent again before anything else */
  return LENT_NOT;
}
/* This app is open, with an iPhone, and does not show CarPlay: a message is to be read first, or it was stopped, or the home screen is there. The menu says "CarPlay" after the camera or a call all the same, and
 * that brings up the car's own page, which ends this app within a second or so: seen in a car three times, the last two on 29 December 2026. So the same is done as while CarPlay is up; only nobody
 * asks the phone afterwards. If the car's own page had the picture before the camera, or was about to get it, it is that page's, and nothing is done. */
static int deaf;                                       /* DiPO.exe has not answered after the camera or a call: left alone until somebody else has the screen */
static int by_the_unit;                                /* it has started the app itself, in the background */
static int page_stays(u32 now)                         /* 1: all is to be looked at anew at once, before the menu's next word comes */
{
  enum { ANSWERS_MS = 2000 };                          /* the car stays the owner until the iPhone has answered: the menu's "CarPlay" of longer ago is out of date */
  static int theirs = -1;                              /* the car's own page has the picture, or had it when the camera came */
  static u32 since;                                    /* the menu's "CarPlay" */
  if (theirs < 0) theirs = by_the_unit;                /* the camera may be there already, over the car's own page */
  if (is.status != SAID_CARPLAY) since = 0; else if (!since) since = now | 1;
  if (is.owner != OWNER_FORCED) deaf = 0;
  if (is.status > SAID_CALL && is.owner != OWNER_FORCED) theirs = since && (is.owner != OWNER_CAR || (int)(now - since) < ANSWERS_MS);
  if (carplay_link != LINK_PHONE) { lent_end(); return 0; }
  if (deaf || (theirs && !full && !lent)) return 0;    /* full: then it is this page that is there */
  if (!lent && is.owner == OWNER_FORCED && is.status <= SAID_CALL) {
    lend();
    if (lent) LOG("[car] CarPlay is not on show here, and this page is to stay");
    return 0;
  }
  int how = lent_goes();
  if (how == LENT_OVER) LOG("[car] it is over, and this page stays: the menu says %u", is.status);
  if (how == LENT_DEAF) { LOGE("[car] DiPO.exe does not answer: the car's own page may come"); lent_end(); deaf = 1; }
  return how == LENT_LOOK;
}

static void give_back(void)
{
  if (!taken) return;
  taken = 0;
  is.status = word(STATUS); is.owner = word(is.screen + 0x1C);
  LOG("[car] giving the screen back; the menu said %u, owner %u", is.status, is.owner);
  if (is.status != said) return;                       /* the menu has done it */
  if (unit->terms && said == SAID_CARPLAY) said = SAID_OTHER;         /* so that "CarPlay" is news when the menu says it next */
  poke(ASK, &no, 1);                                   /* if it has not asked yet, it must not: the phone's answer would bring up the unit's own CarPlay */
  if (is.owner >= unit->phone) car_takes(is.status);
}

/* ---- the ring. A record is its length, the data, and zeros up to a multiple of 4; it goes on at the start of the data where it does not
 * fit. Each picture is two records: 8 bytes of time, then H.264. The writer moves `put` on after the length and after the data. */
#define RING 0x70800u
typedef struct { u32 magic, put, got, used, readers, stop; u8 data[RING]; } ring_map;      /* stop: the reader is to end, once it is empty */
static volatile ring_map *ring;
static HANDLE ring_lock, ring_event;
static u8 *picture;
static u32 at, seen, was_behind;                       /* where we are; `put` a round ago: what is before it has surely arrived in memory */
static u32 first_seen, got_before, got_moved;
static int begun, need_key, lost;
static struct { u32 since, n, most; } rate;            /* pictures within one second; the most since the last line in the log */
static u32 came;                                       /* when the last picture did */

/* The unit's player is set up for 748 x 480 and its decoder fails with anything larger. So larger pictures are taken out before it sees them,
 * and it goes on waiting for its first one, as it does while nothing moves on the phone. Of the threads that wait for the ring's event only the
 * most urgent one is woken: this one. Two signals are not for it and are given back: "stop", for which the player is waited for, and pictures of
 * the unit's own size. read_ring() finds the pictures all the same, as it goes by `put` only. This runs from an iPhone's connection on, as the
 * unit's own CarPlay page may be the one that asks for the pictures. */
static struct { u32 hidden, slipped; } gate;

static int first_is_large(void)                        /* at `got`: 8 bytes of time with their length, a picture's length, its first unit's length, that unit */
{
  u8 b[64];
  h264_sps s;
  if (resize_both) return 1;
  for (u32 i = 0; i < sizeof b; i++) b[i] = ring->data[(ring->got + 16 + i) % RING];
  u32 n = (u32)b[0] << 24 | b[1] << 16 | b[2] << 8 | b[3];
  return h264_read_sps(&s, b + 4, n < 60 ? n : 60) && (s.width > (int)unit_size[0] || s.height > (int)unit_size[1]);
}

static DWORD guard(void *unused)
{
  u32 left = 0;                                        /* where `got` was put last */
  (void)unused;
  touch_stack(2);
  for (;;) {
    if (player_gets == ALL) { Sleep(20); continue; }
    DWORD r = WaitForSingleObject(ring_event, 100);
    if (r && r != 258) { LOGE("[ring] its event cannot be waited for: %x", r); player_gets = ALL; continue; }
    if (!locked(ring_lock, 1000)) continue;
    if (ring->used) {
      if (player_gets == FIRST) player_gets = !ring->stop && first_is_large() ? NONE : ALL;
      if (player_gets == NONE && ring->got != left) gate.slipped++;
      if (player_gets == NONE && *(volatile u32 *)(ring->data + ring->got % RING) == 8) { ring->got = ring->put; ring->used = 0; gate.hidden++; }
    }
    left = ring->got;
    int others = ring->used || ring->stop;
    if (others) SetEvent(ring_event);
    ReleaseMutex(ring_lock);
    if (others) Sleep(10);                             /* so that it is the other one that waits now */
  }
  return 0;
}

static int open_ring(void)
{
  if (!ring) {
    volatile ring_map *r = shared(L"DIPOQUEUEMEM");
    if (!r) return 0;
    if (r->magic != 0x11435612) { LOGE("[ring] another form: %x", r->magic); return 0; }
    ring_lock = CreateMutexW(0, 0, L"DIPOQUEUELOCK"); ring_event = CreateEventW(0, 0, 0, L"DIPOQUEUEEVENT");
    if (!(picture = ihu_alloc(RING)) || !ring_lock || !ring_event) return 0;
    ring = r;
    if (thread_start("guard", guard, 0, 0, 100)) guarded = &r->used;
  }
  at = seen = ring->put; was_behind = 0;
  got_before = ring->got; got_moved = GetTickCount();
  begun = 0; first_seen = 0; need_key = 1; lost = 0;
  LOG("[ring] open: put %u, got %u, used %u, %u open it", ring->put, ring->got, ring->used, ring->readers);
  return 1;
}

/* The phone sends each unit with its length in front, 4 bytes, the highest first. The decoder wants start codes, which are as long. */
void set_start_codes(u8 *p, u32 n)
{
  static const u8 code[4] = { 0, 0, 0, 1 };
  u32 i, k;
#define UNIT_BYTES (k = (u32)p[i] << 24 | p[i + 1] << 16 | p[i + 2] << 8 | p[i + 3])
  for (i = 0; n - i > 4 && UNIT_BYTES && k <= n - i - 4; i += 4 + k) ;
  if (i != n) return;                                  /* those are no lengths */
  for (i = 0; i < n; i += 4 + k) { UNIT_BYTES; memcpy(p + i, code, 4); }
}

/* The unit's hardware video plane shows the stream w x h, taking the `wide` columns from `from` and fitting them into the full place (video.c ->
 * graph30_open). So the crop is worked out here and handed on whole; the renderer scales it to the place. */
enum { LEAST_SIDE = 16 };                              /* of a picture, and of what is cut out of it: one block of H.264 */
static int size_anew;                                  /* a picture of another size has begun in the middle of the running one: resize.c. worker() then waits for it as for a first one */
static void crop_for_full(const h264_sps *s, int *x, int *y, int *w, int *h)
{
  int cw = s->width, ch = s->height;
  if (cw > FULL_W || ch > FULL_H) {
    if ((u32)cw * FULL_H > (u32)ch * FULL_W) cw = (int)((u32)ch * FULL_W / FULL_H);
    else ch = (int)((u32)cw * FULL_H / FULL_W);
    cw &= ~1; ch &= ~1;
    if (cw < LEAST_SIDE) cw = LEAST_SIDE;
    if (ch < LEAST_SIDE) ch = LEAST_SIDE;
  }
  *x = ((s->width - cw) / 2) & ~1;
  *y = ((s->height - ch) / 2) & ~1;
  *w = cw; *h = ch;
}

static void new_way(void);
static u32 left_ms;                                    /* until the picture that comes next is to be seen, as the iPhone wants it; 0: late already, or not said */
static u32 time_left(const void *eight)                /* nanoseconds, see ways.c */
{
  enum { NS = 1000000, MOST_MS = 200 };
  u32 v[2];
  memcpy(v, eight, sizeof v);
  return v[1] || v[0] / NS > MOST_MS ? 0 : v[0] / NS;
}
static void show_picture(u32 n, u32 now)
{
  static int odd;
  h264_info i;
  set_start_codes(picture, n);
  h264_look(&i, picture, n);
  if (!i.starts || i.bad) { if (odd++ < 5) { char h[80]; LOGE("[ring] %u bytes that are no H.264: %s", n, hex_text(h, sizeof h, picture, n, 16)); } return; }
  count.pictures++; count.bytes += n; came = now;
  trace_size(n); trace(PATH_CAME);
  if (now - rate.since >= 1000) { rate.since = now; rate.n = 0; }
  if (++rate.n > rate.most) rate.most = rate.n;
  if (unit->dll && is.status == SAID_CAMERA) return;   /* no decoder is opened beside the camera */
  if (unit->dll && !carplay_w && graph30_covered()) { lost = 1; return; }      /* nor while it still has the display. The key picture is gone then: worker() begins anew */
  if (n > count.most) count.most = n;
  if (i.sps) {
    h264_sps s;
    char h[200];
    LOG("[ring] settings in %u bytes, units %x: %s", n, i.types, hex_text(h, sizeof h, i.sps, i.sps_bytes, 40));
    if (!h264_read_sps(&s, i.sps, i.sps_bytes) || s.width < LEAST_SIDE || s.height < LEAST_SIDE) { LOGE("[ring] a picture of %dx%d cannot be shown", s.width, s.height); return; }
    if (s.width != stream_is.width || s.height != stream_is.height || !carplay_w) {
      int crop_x, crop_y, crop_w, crop_h;
      crop_for_full(&s, &crop_x, &crop_y, &crop_w, &crop_h);
      stream_is = s; size_anew = resize_both && carplay_w;
      LOG("[ring] the phone sends %dx%d, profile %d, level %d", s.width, s.height, s.profile, s.level);
      new_way();
      video_start(s.width, s.height, crop_x, crop_y, crop_w, crop_h);      /* OpenMAX rounds up; the renderer keeps the actual crop */
      if (crop_w > FULL_W || crop_h > FULL_H) { crop_w = FULL_W; crop_h = FULL_H; }      /* what is larger has the place's shape by now, and is made smaller */
      carplay_x = FULL_X + (FULL_W - crop_w) / 2; carplay_y = FULL_Y + (resize_top(crop_w, crop_h) ? 0 : (FULL_H - crop_h) / 2); carplay_h = crop_h; carplay_w = crop_w;
    }
    need_key = 0;
  }
  if (i.types & 1 << 5) count.keys++;
  if (need_key) return;                                /* nothing to begin with yet */
  video_push(picture, n, now, now + left_ms, i.body == ~0u);          /* settings alone go in front of the next picture */
}

/* How long the unit's player has to have left the ring alone. Once is enough to know it: a moving map fills the ring within a second (97 % were seen). */
enum { IDLE_MS = 1000, IDLE_AGAIN_MS = 100 };
static void read_ring(u32 now)
{
  u32 end = seen, behind = (ring->put - at + RING) % RING;
  seen = ring->put;
  __sync_synchronize();
  if (behind < was_behind) { LOGE("[ring] overtaken by the writer"); at = seen; was_behind = 0; lost = 1; return; }
  if (ring->got != got_before || !ring->used) { got_before = ring->got; got_moved = now; if (first_seen) begun = 1; }
  if (!begun) {                                        /* the unit's player goes first: it gets its decoder before we ask for one */
    was_behind = behind;
    if (behind && !first_seen) { first_seen = now; got_moved = now; LOG("[ring] something comes"); }
    if (!first_seen || now - first_seen < 2000) return;
    LOG("[ring] the unit's player has taken nothing for two seconds");
    begun = 1;
  }
  while (video_room() > 1) {
    if (at == RING && end != RING) at = 0;
    if (at == end || at + 4 == end) break;             /* nothing, or only its length */
    u32 n = *(volatile u32 *)(ring->data + at), from = at + 4, part = RING - from;
    if (!n || n > RING - 8) { LOGE("[ring] a length of %x at %u", n, at); at = seen; lost = 1; break; }
    if (n < part) part = n;
    copy_fast(picture, (const void *)(ring->data + from), part);
    copy_fast(picture + part, (const void *)ring->data, n - part);
    u32 next = part < n ? ((n + 3) & ~3u) - part : from + ((n + 3) & ~3u);
    if ((ring->put - at + RING) % RING < behind) { LOGE("[ring] overtaken by the writer while reading"); at = ring->put; lost = 1; break; }
    behind = (ring->put - next + RING) % RING;
    at = next;
    if (n != 8) { show_picture(n, now); left_ms = 0; } else { trace_stamp(picture); left_ms = time_left(picture); }
  }
  was_behind = (ring->put - at + RING) % RING;
  if (ring->used > RING / 2 && now - got_moved > (count.freed || graph30_alone() ? IDLE_AGAIN_MS : IDLE_MS) && was_behind < RING / 4 && locked(ring_lock, 20)) {
    ring->got = ring->put; ring->used = 0;             /* the unit's player does not read: the writer would wait for it, half a second for each picture */
    SetEvent(ring_event);
    ReleaseMutex(ring_lock);
    if (!count.freed++) LOG("[ring] the unit's player does not read any more: the ring is emptied for it");
    got_moved = now;
  }
}

/* How many pictures have been on the screen: the video plane draws by itself. And how it went since the last time, a second. */
static u32 on_screen(void) { return video_plane() ? video_pictures : screen_drawn; }
static void log_speed(u32 now)
{
  static u32 at_then, came_then, shown_then, window_then;
  static int by_then;
  int by = video_plane();                              /* on_screen() counts from anew when that changes, as after the camera */
  u32 ms = now - at_then, shown = on_screen(), held_most = 0, held_once = 0, steps[G30_STEPS], held = graph30_hold(&held_most, &held_once, steps);
  if (at_then && by == by_then && ms < 15000 && count.pictures >= came_then && shown >= shown_then)
    LOG("[speed] a second: %u came, %u on the screen; %d wait for the decoder; the last one came %u ms ago; at most %u within a second, up to %u are asked for; the display keeps each for %u ms, at most %u, and %u of them for one refresh; our window was drawn %u times since the last such line", (count.pictures - came_then) * 1000 / ms, (shown - shown_then) * 1000 / ms, graph30_waiting(), now - came, rate.most, word(is.told + TOLD_FPS), held, held_most, held_once, window_drawn - window_then);
  if (steps[0] + steps[1] + steps[2] + steps[3]) LOG("[rhythm] from one picture to the next: one refresh %u times, two %u times, three %u times, more %u times", steps[0], steps[1], steps[2], steps[3]);
  rate.most = 0;
  window_then = window_drawn;
  at_then = now; by_then = by; came_then = count.pictures; shown_then = shown;
}

/* ---- what is new is tried first. A trial's mark is in data\\ from the first picture's opening until it has gone well for a while: a start that finds it knows that the last run
 * ended in it. Another mark says that it has gone well, so that none is needed any more. Only one thing is tried at a time, so that it is known what was to blame. ---- */
enum { PROVEN_MS = 20000, PROVEN = 100 };              /* for so long, and with so many pictures since the filters were joined */
typedef struct { const wchar_t *mark, *well; const char *what; int on; } trial;
static int blamed;                                     /* a trial was found to have ended the last run */
static int trial_died(const trial *t)                  /* at the start. 1: the last run ended in it, and the mark is still there */
{
  if (!there(t->mark)) return 0;
  if (!there(t->well)) return blamed = 1;
  DeleteFileW(kept(t->mark));                          /* both: it had gone well, and the power went before the first one was deleted for good */
  return 0;
}
static int trial_begins(trial *t) { return t->on || there(t->well) || (t->on = leave_mark(t->mark)); }      /* 0: the mark cannot be written */
static void trial_ends(trial *t, int well)
{
  if (!t->on) return;
  if (well) { leave_mark(t->well); if (t->what) LOG("[car] %s for %u s, and all is well", t->what, PROVEN_MS / 1000); }
  DeleteFileW(kept(t->mark));
  t->on = 0;
}

/* ---- 60 a second, and the pictures drawn on a thread of their own: is that good for this unit? Else both are given up, for good, and all is as it was in 0.1.13.
 * data\\draw-old: given up. 0.1.14 to 0.1.17 wrote draw-30 instead, and also if no more than 30 a second were shown, which is no reason: it counts only if the new way has never gone well. ---- */
#define DRAW_30 L"draw-30"
#define DRAW_OLD L"draw-old"
static trial drawn = { L"draw-try", L"draw-ok", "the pictures have been drawn on a thread of their own", 0 };
static void direct_gone(void);
static void draw_plainly(void)                         /* for this run; an iPhone that is there keeps what it was told */
{
  graph30_own_drawing = 0;
  direct_gone();
  usual_size[FPS] = FPS_SAFE;
  if (!ending) new_size = 1;
}
static void draw_as_before(const char *why)            /* for good */
{
  LOGE("[car] %s: from the next connection on the iPhone is asked for %u pictures a second, and the decoder draws them itself again", why, (u32)FPS_SAFE);
  if (leave_mark(DRAW_OLD)) trial_ends(&drawn, 0);      /* else the next start finds the other mark, which says the same */
  drawn.on = 0;
  draw_plainly();
}
static void draw_first(void)                           /* once it is known which unit this is, before any iPhone is told anything by this run */
{
  if (!unit->dll) { graph30_own_drawing = 0; return; }
  int died = trial_died(&drawn);
  if (died) {
    if (leave_mark(DRAW_OLD)) DeleteFileW(kept(drawn.mark));
    LOGE("[car] an earlier run ended while the pictures were drawn on a thread of their own for the first time");
  }
  if (there(DRAW_30) && there(drawn.well)) { LOG("[car] an earlier version gave up the new way of drawing, though it had gone well: once more"); DeleteFileW(kept(DRAW_30)); }
  graph30_own_drawing = !died && !there(DRAW_30) && !there(DRAW_OLD);
  usual_size[FPS] = graph30_own_drawing ? FPS_WANTED : FPS_SAFE;
  LOG("[car] %u pictures a second are asked for%s", usual_size[FPS], graph30_own_drawing ? "" : ", as more did not go well in an earlier run");
}

/* ---- the finer picture, if the driver has chosen it: data\\high. If it does not go well, that is taken back, and another tap tries it anew. ---- */
#define HIGH L"high"
static trial high = { L"high-try", L"high-ok", "the finer picture has been up", 0 };
static void high_is(int as, int says)
{
  chosen_as = as; carplay_high = says; by_note = AS_UNIT;
  if (!ending && (carplay_size == 1 || carplay_size == 2)) new_size = 1;      /* only if ours is wanted at all, see careful */
  carplay_rejoin();
}
void carplay_rejoin(void) { if (!since_then && !careful) rejoins = unit->rejoin && (is.session <= DIPO_ALONE || (!needs_cable() && rejoin_known())); }      /* a connected iPhone gets it without the cable */
/* Something else than the size is new, or it is another of the finer sizes: DiPO.exe's memory has it already, and the iPhone hears of it when it connects. Until 0.10.0 resize.c called only the one above for that. The size was "right", so nothing
 * happened before somebody took the cable out */
void carplay_anew(void) { anew = 1; carplay_rejoin(); }
static void high_ends(const char *why, int says)
{
  LOGE("[car] %s: from the next connection on the iPhone is asked for the usual one again", why);
  DeleteFileW(kept(HIGH)); DeleteFileW(kept(high.well));      /* so another tap is a trial again */
  trial_ends(&high, 0);
  high_is(AS_USUAL, says);
}
static void high_off(const char *why) { high_ends(why, HIGH_FAILED); }
void carplay_high_no_map(const char *why) { high_ends(why, HIGH_NO_MAP); }
/* 0.1.20 had a trial of its own for more than 30 of the finer pictures a second. It went well in a car (28 Dec: 52 came, none piled up), so its marks only lie about. */
static const wchar_t *const old_marks[] = { L"high60-try", L"high60-ok", L"high60-died", L"high-30" };
static void high_tidy(void) { for (u32 i = 0; i < sizeof old_marks / sizeof *old_marks; i++) if (there(old_marks[i])) DeleteFileW(kept(old_marks[i])); }
static void high_first(void)                           /* like draw_first() */
{
  if (!unit->dll) return;                              /* a 3.2's picture goes another way */
  high_tidy();
  int died = trial_died(&high);
  if (died) {
    LOGE("[car] an earlier run ended while the finer picture was up for the first time: the usual one again");
    DeleteFileW(kept(HIGH)); DeleteFileW(kept(high.mark));
  }
  chosen_as = there(HIGH) ? AS_HIGH : AS_USUAL;
  carplay_high = died ? HIGH_FAILED : chosen_as == AS_HIGH ? HIGH_ON : HIGH_OFF;
  if (chosen_as == AS_HIGH) LOG("[car] the finer picture is chosen: up to %dx%d", HIGH_W, HIGH_H);
}
static int tapped;                                     /* the driver has chosen in this run, and so wants this iPhone to be tried, whatever a note says */
static void high_choose(void)                          /* the page has asked for it, or for the usual one */
{
  int on = high_asked > 0;
  high_asked = 0;
  if (carplay_high == HIGH_NOT) return;
  tapped = 1;
  if (on) on = leave_mark(HIGH); else DeleteFileW(kept(HIGH));
  LOG("[car] the %s picture is chosen", on ? "finer" : "usual");
  high_is(on ? AS_HIGH : AS_USUAL, on ? HIGH_ON : HIGH_OFF);
}

/* ---- the direct drawing, see direct.c; the page calls it Odinforce. It went well in a car (0.1.23, 28 Dec): 50 to 55 pictures a second while something was scrolled instead of 30, with the finer picture and after the camera as well. So it
 * is on unless data\\direct-off is there: the driver does not want it, a run has died before it had gone well, or the renderer is not to be passed by. A tap tries it anew. ---- */
#define DIRECT_OFF L"direct-off"
enum { PILE = 15 };                                    /* so many before the decoder: they pile up */
static trial direct = { L"direct-try", L"direct-well", "pictures have gone into the display directly", 0 };
static int left_out[WAYS];                             /* for the rest of this run */
static volatile int direct_asked;                      /* 1, -1: the page wants it, or does not */
volatile int carplay_direct = CHOICE_NOT;
volatile int carplay_smooth, carplay_best;
void carplay_choose_direct(int on) { direct_asked = on ? 1 : -1; }
/* 0.1.20 to 0.1.22 had a smoothness test there. It has told what it was to tell, so its marks only lie about. */
static const wchar_t *const test_marks[] = { L"test", L"test-try", L"test-ok", L"swap-try", L"swap-ok" };
/* In 0.1.23 direct drawing was on only while `direct` was there, and from when it had gone well for a while on there was direct-ok, too. So that one alone means that the driver had turned it off again. */
static void direct_older(void)
{
  static const wchar_t on[] = L"direct", well[] = L"direct-ok";
  if (there(well)) {
    if (!leave_mark(there(on) ? direct.well : DIRECT_OFF)) return;      /* both stay for the next start */
    DeleteFileW(kept(well));                           /* this one first: `direct` alone says nothing */
  }
  if (there(on)) DeleteFileW(kept(on));
}
static void direct_first(void)                         /* like high_first() */
{
  if (!unit->dll) return;
  for (u32 i = 0; i < sizeof test_marks / sizeof *test_marks; i++) if (there(test_marks[i])) DeleteFileW(kept(test_marks[i]));
  direct_older();
  if (!graph30_own_drawing) return;
  if (!there(L"direct-known") && leave_mark(DIRECT_OFF)) leave_mark(L"direct-known");      /* off at first, other than in Mjolnir: nobody has seen it in a car together with the map between the gauges */
  int died = trial_died(&direct);
  if (died) {
    LOGE("[car] an earlier run ended while the pictures went into the display directly for the first time: as before again");
    if (leave_mark(DIRECT_OFF)) DeleteFileW(kept(direct.mark));      /* else the next start finds that one, which says the same */
  }
  carplay_direct = died ? CHOICE_FAILED : there(DIRECT_OFF) ? CHOICE_OFF : CHOICE_ON;
  LOG("[car] direct drawing is %s", carplay_direct == CHOICE_ON ? "on" : "off");
}
static void direct_off(const char *why)
{
  LOGE("[car] %s: the pictures are drawn as before again", why);
  int noted = leave_mark(DIRECT_OFF);
  DeleteFileW(kept(direct.well));                      /* so another tap is a trial again */
  if (noted) trial_ends(&direct, 0);                   /* else the next start finds its mark, if there is one, which says the same */
  direct.on = 0; direct_want(0);
  carplay_direct = CHOICE_FAILED;
}
static void direct_gone(void) { trial_ends(&direct, 0); direct_want(0); carplay_direct = CHOICE_NOT; }      /* only a thread of its own can do it */
static void direct_choose(void)
{
  int on = direct_asked > 0;
  direct_asked = 0;
  if (carplay_direct == CHOICE_NOT) return;
  if (on) DeleteFileW(kept(DIRECT_OFF)); else { leave_mark(DIRECT_OFF); direct_want(0); trial_ends(&direct, 0); }
  LOG("[car] direct drawing is %s", on ? "on" : "off");
  carplay_direct = on ? CHOICE_ON : CHOICE_OFF;
}
/* Each picture if it goes into the display directly and that is quick enough, else each second one: in a car the movement was three times as even with it as with the newest one, at the same 30 a second
 * (0.1.21, 28 Dec). graph30.c shows the newest one all the same if the stream does not keep enough pictures for it, and so does this run once they have piled up. */
static int usual_way(void) { return direct_state == DIRECT_ON ? WAY_ORDER : graph30_two ? WAY_NEWEST : left_out[WAY_SECOND] ? WAY_NEWEST : WAY_SECOND; }
/* Together with the driver map by the chips it rested until 0.17.0, as nobody had seen the two together: so CarPlay itself stayed at 30 or less (in a car, 31 December 2026: 29 at most). Stormbreaker 0.3.1 has both, one new thing
 * after the other: the map comes first, and once it has gone well for a while this one begins, while CarPlay is up. If the pictures pile up it goes, see watch_drawing() */
static int direct_waits;
/* A mark is on the disk while both are on. If a run ends badly with it, this version has only one of them at a time from then on: the map */
#define BOTH L"direct-and-map"
#define BOTH_NOT L"direct-and-map-not-" APP_VERSION
static int both_on;
static int both_may(void)
{
  static int may = -1;
  if (may < 0) {
    if (box_end_was != BOX_WELL && carplay_marked(BOTH)) { LOGE("[car] the last run ended badly with direct drawing and the driver map together: this version has only the map then"); carplay_mark(BOTH_NOT, 1); }
    carplay_mark(BOTH, 0);
    may = !carplay_marked(BOTH_NOT);
  }
  return may;
}
void carplay_both_ended(void) { if (both_on) { both_on = 0; carplay_mark(BOTH, 0); } }
static void direct_begins(void)                        /* right before the decoder is opened. Not beside another trial: one thing at a time */
{
  int on = carplay_direct == CHOICE_ON;
  carplay_smooth = on ? SMOOTH_NOT_YET : SMOOTH_OFF; carplay_best = 0;
  direct_waits = 0;
#ifdef STABLE
  if (on && graph30_two) { LOG("[car] direct drawing rests while the video chips draw the driver display as well"); on = 0; carplay_smooth = SMOOTH_WAITS; }
#else
  if (on && graph30_two && !both_may()) { on = 0; carplay_smooth = SMOOTH_WAITS; }
  if (on && graph30_two && !second_proven()) { LOG("[car] direct drawing waits until the video chips have drawn the driver display for a while"); on = 0; direct_waits = 1; carplay_smooth = SMOOTH_NOT_YET; }
#endif
  if (on && (high.on || drawn.on)) { LOG("[car] direct drawing waits for the next time: another trial comes first"); on = 0; carplay_smooth = SMOOTH_WAITS; }
  if (on && !trial_begins(&direct)) { LOGE("[car] without a mark direct drawing does not begin"); on = 0; }
#ifndef STABLE
  if (on && graph30_two) { both_on = 1; if (!carplay_mark(BOTH, 1)) { LOGE("[car] without a mark direct drawing does not begin beside the map"); on = both_on = 0; carplay_smooth = SMOOTH_WAITS; } }
#endif
  direct_want(on);
}
static void best_second(u32 now)                       /* each time round while the picture is up, for the page */
{
  static u32 at, then;
  static int by_then;
  int by = video_plane();
  u32 ms = now - at, shown = on_screen();
  if (ms < 1000) return;
  if (ms < 1500 && by == by_then && shown >= then) { int is = (int)((shown - then) * 1000 / ms); if (is > carplay_best) carplay_best = is; }
  at = now; then = shown; by_then = by;
}
static u32 direct_since;                               /* the pictures go there directly since then; 0: they do not */
static void direct_goes_on(u32 now)                    /* each time round while the picture is up */
{
  if (direct_waits && (second_proven() || !graph30_two)) { direct_waits = 0; LOG("[car] now it is direct drawing's turn"); direct_begins(); }
  if (direct_state == DIRECT_ON) carplay_smooth = SMOOTH_ON; else if (direct_state == DIRECT_SLOW) carplay_smooth = SMOOTH_HALF;
  if (direct_state < DIRECT_ON) direct_since = 0; else if (!direct_since) direct_since = now | 1;
  if (carplay_direct == CHOICE_ON && direct_state == DIRECT_REFUSED) direct_off("the picture cannot go into the display directly");
  ways_change(usual_way());
}

/* What has gone well once has no mark any more, and may still end the app, or the unit with it, on another day. box.c knows how the last run ended. Two bad ends in a row with CarPlay's picture up are no
 * chance: Odinforce is left out then, until the driver chooses it again on the page. */
#define CRASHED L"crashed"
static void crash_first(void)                          /* after the others: if one of them was on trial, it has paid for it already */
{
  static int looked;
  if (!unit->dll || looked++) return;
  int before = there(CRASHED);
  if (box_end_was == BOX_WELL) { if (before) DeleteFileW(kept(CRASHED)); return; }
  if (box_end_was != BOX_IN_PICTURE || blamed) return;
  if (!before) { leave_mark(CRASHED); LOGE("[car] an earlier run broke off while CarPlay was up: if that happens once more, direct drawing is left out"); return; }
  DeleteFileW(kept(CRASHED));
  if (carplay_direct == CHOICE_ON) direct_off("two runs in a row broke off while CarPlay was up");
}
static void new_way(void)                              /* right before the decoder is opened */
{
  if (sent_as() == AS_HIGH) {
    if (!trial_begins(&high) && chosen_as == AS_HIGH) high_off("without a mark the finer picture is not tried");
  } else if (graph30_own_drawing && unit->dll && !trial_begins(&drawn)) { LOGE("[car] without that mark the new way of drawing is not tried"); draw_plainly(); }
  direct_begins();
}
static void trials_left(void)                          /* the page has none open: left again before it could tell anything, or the filters could not even be joined */
{
  int none = graph30_state() == G30_NONE;
  if (none) { trial_ends(&high, 0); trial_ends(&direct, 0); }
  if (none || !graph30_apart()) trial_ends(&drawn, 0);
}
static void trials_go_on(u32 ms)                       /* so long it has been up. Also while nothing moves: the ignition may go off next, and the mark would count as a crash */
{
  if (ms <= PROVEN_MS || graph30_shown() < PROVEN) return;
  trial_ends(&high, 1);
  if (graph30_apart()) trial_ends(&drawn, 1);
  if (direct_since && (int)(GetTickCount() - direct_since) > (int)PROVEN_MS) trial_ends(&direct, 1);      /* it may have begun late: it is compared first */
}
void carplay_closed(void) { if (!video_failed) { trial_ends(&drawn, 0); trial_ends(&high, 0); trial_ends(&direct, 0); } }

/* Pictures that pile up before the decoder. Not right after the stream has begun, when those of the opening are caught up with. And how many are shown while much moves, for the log. */
enum { PILE_MS = 10000, RATE_MS = 5000, RATE_BUSY = 50, RATE_AFTER_MS = 20000 };
static void watch_drawing(u32 now, u32 since)
{
  static u32 piled, at, came_then, shown_then;
  u32 ms = now - at, shown = on_screen();
  int is_high = sent_as() == AS_HIGH;
  if (is_high ? chosen_as != AS_HIGH : usual_size[FPS] != FPS_WANTED) return;      /* given up already */
  if (graph30_capture()) {
    if (is_high) { high_off("the renderer does not take the finer picture"); return; }
    LOG("[car] the pictures are copied, as the renderer takes none: %u a second are enough for that", (u32)FPS_SAFE); trial_ends(&drawn, 0); draw_plainly(); return;
  }
  if (!is_high && graph30_in_turn()) { draw_as_before("the decoder has to wait for each picture"); return; }
  if (!video_plane() || carplay_unseen || now - since < RATE_AFTER_MS) { piled = at = 0; return; }
  if (graph30_waiting() < PILE) piled = 0;
  else if (piled && (int)(now - piled) >= PILE_MS && is_high && graph30_second_run()) { piled = 0; map_piles_up(); }      /* two videos may be too much for the decoder: a smaller size for both, or the map by the processor */
  else if (!piled) piled = now | 1;
  else if ((int)(now - piled) >= PILE_MS && direct_state >= DIRECT_ON) { piled = 0; direct_off("the pictures pile up"); }
  else if ((int)(now - piled) >= PILE_MS && ways_now() == WAY_SECOND) {      /* the last thing that is new, so it goes first */
    LOGE("[car] the pictures pile up: from now on the newest one is shown");
    left_out[WAY_SECOND] = 1; piled = 0;
    ways_change(usual_way());
  } else if ((int)(now - piled) >= PILE_MS) { if (is_high) high_off("the finer pictures pile up"); else draw_as_before("the pictures pile up"); return; }
  if (is_high || (at && ms < RATE_MS)) return;
  if (at && ms < 2 * RATE_MS && count.pictures >= came_then && shown >= shown_then && (count.pictures - came_then) * 1000 >= RATE_BUSY * ms)
    LOG("[car] while %u a second came, %u were shown", (count.pictures - came_then) * 1000 / ms, (shown - shown_then) * 1000 / ms);
  at = now | 1; came_then = count.pictures; shown_then = shown;
}

static u32 free_memory(void)                           /* in MB, of the whole unit */
{
  static void (*status)(u32 *);
  u32 m[8] = { sizeof m };
  if (!status) status = dll_function(dll_load("coredll.dll"), "GlobalMemoryStatus");
  if (status) status(m);
  return m[3] >> 20;
}

/* The app has been opened: full view comes by itself some seconds later (main.qml), and CarPlay with it. If the iPhone has to connect once more for that, it can begin
 * at once: 3.3 s were lost with waiting in each car log. Not if the unit has started the app by itself, or if the phone's picture is up elsewhere. */
enum { SOON_MS = 15000 };
static volatile u32 opened_at;                         /* 0: not opened, or full view has been there */
static int soon(void) { u32 t = opened_at; return t && (int)(GetTickCount() - t) < SOON_MS; }
static int awaited(void)                               /* carplay_full() sets the one and then clears the other, so they are read the other way round */
{
  int s = soon();
  __sync_synchronize();
  return s || (wanted && full);
}

static int rejoins = 1;                                /* how often a connected iPhone may still be made to connect once more */
/* How an iPhone is since rejoin(). Seen in a car: it was back after 0.6 s, took part in everything, and never sent a picture until it was unplugged. Its last
 * session had ended only 0.04 s before the next one began; with the cable six seconds went by. So now there is a pause, and whether it answers is watched. */
enum { FINE, UNPROVEN, SILENT, MUTE };                 /* UNPROVEN: it has not sent anything yet. SILENT: nor will it, so once more with a longer pause. MUTE: that did not help either */
static int since_then;
enum { REFUSALS = 6 };                                 /* so often it is asked again at once when it says no: it has begun a new session then, see let_go() */
enum { RETURNS = 2 };                                  /* so often it is waited for when it gives the screen back before anything was seen, see phone_took_it(). After that it goes on without: in the end the page says that no picture comes */
enum { PAUSE_MS = 6000, LONG_PAUSE_MS = 15000 };
/* How short may it be? Seen in a car, with an iPhone that had the unit's size: 0.04 and 2.5 s were too short; after 3.5 and 4 s it answered; after 3 s twice, and once not; after 6 s once, and
 * once not. So the pause is not all there is to it. What else, is NOT known: how long the end itself takes does not explain it either (4.4 s in all were too short, 4.3 s enough). An iPhone that was not kept away for long
 * enough stays silent until its cable is pulled, whatever is done then. So after a pause that was too short it is the one before from then on, for good, and what comes before the
 * cable is pulled says nothing about that one. data\\pauses keeps it: which one is next, which one is the last allowed, whether the iPhone is silent, which list that is about, and `ours`.
 *
 * All that is about an iPhone that was told the unit's size, by the unit's own CarPlay: 5 of 7 answered after 3 s or more. One that had been given one of OUR sizes is another matter: 0 of 3
 * answered, after 3, 3.3 and 3.5 s (a tap on "High resolution", what was left of that at the next start, and Stormbreaker, which did not know that Mjolnir had been there). Why is NOT known.
 * So such an iPhone is left as it is when the app is opened, as a picture of the other size is better than none. After a tap it is tried once with the longest pause. If that is not enough
 * either, this car needs the cable for it from then on, which is then said at once. The two never count for each other. */
static const u16 pauses[] = { PAUSE_MS, 4000, 3500 };
enum { PAUSES = sizeof pauses / sizeof *pauses, NO_PAUSE = -1, FROM_OURS = PAUSES, THIS_LIST = 3, EVER = 5 };      /* the lists of 0.1.12 (two bytes) and 0.1.13 to 0.1.15 (three) began with the same ones, and went on with 3 or 2.5 s: EVER at most. The four bytes of 0.1.16 and 0.1.17 are not used: they may be about an iPhone that had one of our sizes */
enum { OURS_NEW, OURS_WELL, OURS_NOT };
static struct { u8 next, last, silent, list, ours; } pause_note = { PAUSES - 1, PAUSES - 1, 0, THIS_LIST, OURS_NEW };
static u32 pause_of(int which) { return which == FROM_OURS ? PAUSE_MS : pauses[which]; }
static int asked_more;                                 /* how often it has been asked again since it was connected once more */
static int needs_cable(void) { return phone_as > AS_UNIT && pause_note.ours == OURS_NOT; }      /* the iPhone has one of our sizes, and that this car's one can be given another without the cable was tried in vain */
static int pausing = NO_PAUSE;                         /* the one this connection was made with, until it shows whether it was enough */
static void read_pause(void)
{
  enum { OF_0116 = 4 };
  u8 v[sizeof pause_note + 1] = { 0 };                 /* one more than is written, so that a longer file is seen */
  DWORD got = 0;
  HANDLE h = CreateFileW(kept(L"pauses"), GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
  if (h == INVALID_HANDLE_VALUE) return;
  if (!ReadFile(h, v, sizeof v, &got, 0)) got = 0;
  CloseHandle(h);
  if (got == OF_0116 && v[3] == 2) return;
  if ((got == 2 || got == 3 || (got == sizeof pause_note && v[3] == THIS_LIST && v[4] <= OURS_NOT)) && v[0] <= v[1] && v[1] < EVER && v[2] <= 1) {
    pause_note.next = v[0] < PAUSES ? v[0] : PAUSES - 1;      /* a shorter one than there is now: the shortest */
    pause_note.last = v[1] < PAUSES ? v[1] : PAUSES - 1;
    pause_note.silent = v[2];
    pause_note.ours = v[4];
  }
  else LOGE("[car] data\\pauses makes no sense, and is not used");
}
static void write_pause(void)
{
  DWORD put = 0;
  HANDLE h = CreateFileW(kept(L"pauses"), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
  if (h == INVALID_HANDLE_VALUE) { LOGE("[car] pauses cannot be written, error %u", GetLastError()); return; }
  if (!WriteFile(h, &pause_note, sizeof pause_note, &put, 0) || put != sizeof pause_note) LOGE("[car] pauses cannot be written, error %u", GetLastError());
  CloseHandle(h);
}
static void pause_was(int enough)
{
  int i = pausing, next = enough ? i + 1 : i - 1;
  pausing = NO_PAUSE;
  if (i < 0) return;
  if (!enough && pause_note.silent) { LOG("[car] the iPhone has been silent since an earlier pause, so this says nothing about %u ms", pause_of(i)); return; }
  pause_note.silent = !enough;
  if (i == FROM_OURS) {
    pause_note.ours = enough ? OURS_WELL : pause_note.ours == OURS_WELL ? OURS_NEW : OURS_NOT;      /* once in vain after it had worked may be chance */
    LOG("[car] a pause of %u ms %s for an iPhone that had one of our sizes%s", pause_of(i), enough ? "was enough" : "was too short", pause_note.ours == OURS_NOT ? ": from now on such a one needs its cable" : "");
    write_pause();
    return;
  }
  if (!enough && i) pause_note.last = (u8)next;
  pause_note.next = (u8)(next < 0 ? 0 : next > pause_note.last ? pause_note.last : next);
  LOG("[car] a pause of %u ms %s; the next time it is %u ms", pauses[i], enough ? "was enough" : "was too short", pauses[pause_note.next]);
  write_pause();
}
static void awake(void) { if (pause_note.silent) { pause_note.silent = 0; write_pause(); } }      /* the cable was pulled, or it sends a picture: pulled while the app was not there */
enum { ASK_AGAIN_MS = 2000, ASKS_MORE = 2, ANSWER_LAST_MS = 3000 };      /* until 0.1.11 it was asked once, and then waited for */
enum { ANSWER_MS = 6000 };                             /* an iPhone that answers begins its stream within half a second */

/* ---- the full size is set as soon as the unit has started the app, as the iPhone connects at about the same time. data\\full-try is there for
 * the first minute of that: if a start finds it, the last one ended badly, and this one leaves the size alone. ---- */
enum { SETTLE_MS = 60000 };
enum { OPENING_MOST_MS = 30000 };                      /* so long an opening decoder excuses that there is no picture */
enum { ASK_MS = 1000 };                                 /* An iPhone that has just connected is not asked in the first moment: three of eight times the menu then went to its own CarPlay page, which ends this
                                                        * app; after 0.2 s and more never. Seen by nis057489 on a 3.2; not known of a 3.0 */
enum { QUIET_MS = 500, QUIET_OURS_MS = 250 };          /* so long the menu has to have said nothing new before the phone is asked. After the camera, when it is our own word that ends it: in nine
                                                        * of nine logs the car had the screen after 0.02 to 0.04 s, and nothing came after that */
enum { SETTLED_MS = 6000 };                            /* a new iPhone is asked when DiPO.exe says that all has started, or after this */
enum { FIRST_PICTURE_MS = 8000 };                      /* longer than graph30.c waits before it gives a silent decoder up (SILENT_MS) */
static u32 trying;                                     /* since when; 0: not */
static void first_size(void)
{
  read_pause();
  if (there(L"keep-try")) { LOG("[car] the app ended while the last picture was copied: that is not done any more"); video_keeps_none = 1; }      /* and the mark stays */
  if (there(L"rejoin-try")) { LOG("[car] the app ended while the iPhone was to connect once more, so that is not done this time"); DeleteFileW(kept(L"rejoin-try")); careful = 1; rejoins = 0; }
  if (there(L"full-try")) { LOG("[car] the last start ended within a minute, so the size is left alone this time"); DeleteFileW(kept(L"full-try")); careful = 1; return; }
  if (!leave_mark(L"full-try")) return;
  trying = GetTickCount() | 1;                         /* perhaps one ahead of the clock */
  new_size = 1;
}

/* ---- an iPhone that is connected already gets the full size without being unplugged. It is told the size only when it connects, so it has to do that
 * once more. DipoClient.dll has a stop and a start for a session, but they have to run in DiPO.exe. When a key of the car is let go, DiPO.exe
 * calls DipoClient.dll through a pointer, with the session in front. For a moment that pointer leads to the stop, later to the start, and each
 * time a key that means nothing to the phone is let go. Both only look at the session, and do nothing if there is nothing for them to do: so a real key just then
 * does no harm. This is what happens when the cable goes and comes, only without the cable. Read out of the programs of a 3.0. ---- */
enum { SESSION_STATE = 0x5C };                         /* in the client */
enum { IDLE, STARTING, RUNS, STOPPING, UNREADABLE = 99 };

static u32 session_state(void) { u32 v; return is.client && peek(is.client + SESSION_STATE, &v, 4) ? v : UNREADABLE; }
static u32 client_dll(void) { u32 ui = unit->rejoin ? word(unit->dll) : 0; return ui ? ui - unit->rejoin->ui : 0; }

static int in_a_call(void)                             /* what cannot be read counts as a call */
{
  u32 v[2], info = word(unit->rejoin->info), lists = info ? word(info) : 0;
  return is.status == SAID_CALL || !lists || !peek(lists + 0x120, v, sizeof v) || v[0] != v[1];
}

volatile int carplay_call;
static void look_for_call(int phone)                   /* unlike in_a_call(), what cannot be read is no call here: the page comes back after one, and that is not to happen without any */
{
  u32 v[2] = { 0, 0 }, info = phone && unit->rejoin ? word(unit->rejoin->info) : 0, lists = info ? word(info) : 0;
  int now = is.status == SAID_CALL || (lent && lent_word == SAID_CALL) || (lists && peek(lists + 0x120, v, sizeof v) && v[0] != v[1]);
  if (now != carplay_call) LOG("[car] a phone call %s; the menu says %u, owner %u, full view %d", now ? "goes on" : "is over", is.status, is.owner, full);
  carplay_call = now;
  call_look(GetTickCount(), now && lists && peek(lists + 0x120, v, sizeof v) ? v[0] : 0, v[1]);
}

static void mend_key(void)                             /* if the app ended just while DiPO.exe's pointer led elsewhere */
{
  u32 dll = client_dll(), at = dll ? word(unit->rejoin->key) : 0;
  if (!at || (at != dll + unit->rejoin->stop && at != dll + unit->rejoin->start)) return;
  LOGE("[car] DiPO.exe's pointer for keys still led to %x: put right", at);
  poke_word(unit->rejoin->key, dll + unit->rejoin->button);
}

static int rejoin_known(void)                          /* everything is where it was in the programs that were read */
{
  const rejoin_desc *r = unit->rejoin;
  u32 dll = client_dll(), stop, start;
  if (dll && word(r->key) == dll + r->button && checksum(dll + r->stop, r->stop_bytes, &stop) && checksum(dll + r->start, r->start_bytes, &start) && stop == r->stop_sum && start == r->start_sum) return 1;
  LOG("[car] this DipoClient.dll is another one: the iPhone has to be unplugged for the full size");
  return 0;
}

/* The app puts the unit's size back when it is closed, but an iPhone that has ours keeps it. Which one that was is kept in a file: DiPO.exe's
 * number, the object that DipoClient.dll has made for this connection, and AS_USUAL or AS_HIGH. */
static int phone_now(u32 *v) { v[0] = dipo_id; v[1] = is.client ? word(is.client + unit->told) : 0; return v[1] != 0; }
enum { UNANSWERED = 0x100 };                           /* in the note: it was made to connect once more, and has not sent a picture since */
static void keep_phone(void)
{
  u32 v[3];
  DWORD put = 0;
  if (phone_as <= AS_UNIT || !phone_now(v)) return;
  v[2] = (u32)phone_as | (since_then != FINE ? UNANSWERED : 0);
  HANDLE h = CreateFileW(kept(L"full-phone"), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
  if (h == INVALID_HANDLE_VALUE) { LOGE("[car] full-phone cannot be written, error %u", GetLastError()); return; }
  if (!WriteFile(h, v, sizeof v, &put, 0) || put != sizeof v) LOGE("[car] full-phone cannot be written, error %u", GetLastError());
  CloseHandle(h);
}
static int read_phone(const wchar_t *path, const u32 *v)      /* what such a note says about the iPhone that is there now */
{
  enum { ONE_SIZE = 2 * sizeof(u32) };                 /* as until 0.1.15, and in Stormbreaker, which have only the usual one */
  u32 old[3] = { 0, 0, AS_USUAL };
  DWORD got = 0;
  HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
  if (h == INVALID_HANDLE_VALUE) return AS_UNIT;
  if (!ReadFile(h, old, sizeof old, &got, 0)) got = 0;
  CloseHandle(h);
  if ((got != sizeof old && got != ONE_SIZE) || memcmp(v, old, ONE_SIZE)) return AS_UNIT;
  if (got == sizeof old && old[2] & UNANSWERED) since_then = MUTE;      /* so it is asked, and if it stays silent the page asks for the cable. Its pause is no more to be judged */
  return got == ONE_SIZE || (old[2] & ~UNANSWERED) != AS_HIGH ? AS_USUAL : AS_HIGH;
}
static int kept_phone(void)                            /* AS_USUAL, AS_HIGH: this iPhone was given that by an earlier start of the app; AS_UNIT: not. Asked once: its picture shows if it is wrong */
{
  static int looked;
  u32 v[2];
  if (looked++ || !phone_now(v)) return AS_UNIT;
  int as = read_phone(kept(L"full-phone"), v);
  DeleteFileW(kept(L"full-phone"));
  static const wchar_t *const SISTER[] = { L"\\HDD3\\Qt\\0x000000CB\\data\\full-phone", L"\\HDD3\\Qt\\0x000000CC\\data\\full-phone" };      /* Mjolnir and Stormbreaker, which this app is made from. Their own notes are left alone */
  for (u32 i = 0; i < sizeof SISTER / sizeof *SISTER && as == AS_UNIT; i++) if ((as = read_phone(SISTER[i], v)) != AS_UNIT) LOG("[car] %s gave this iPhone its size", i ? "Stormbreaker" : "Mjolnir");
  return as;
}

/* Where the key is to lead, and from which state of the session. Done by call() when nothing can come in between any more, as the car's own keys take
 * the same way: until then all is as it was. `begins`: DiPO.exe takes keys only while an iPhone is there, so its note says "started" meanwhile. */
static struct { u32 to, before; int begins, led, given, ever; } aim;      /* led: changed for this key. given: this key was handed over; ever: any was, since rejoin() began */
static int aim_key(void)
{
  u32 note = word(SESSION);
  if (unheard()) return AGAIN;                         /* the key's call would take its place */
  if (!aim.begins && (word(STATUS) <= SAID_CALL || graph30_covered())) { LOG("[car] the camera or a call has just come: not now"); return REFUSED; }      /* only the end of a session: once that is done, the next one has to begin */
  if (word(CLIENT) != is.client || note < DIPO_WAITS || note > DIPO_STARTED || session_state() != aim.before) { LOG("[car] not any more: iPhone %u, session %u", note, session_state()); return REFUSED; }
  aim.led = 1;
  return poke_word(unit->rejoin->key, aim.to) && (!aim.begins || poke_word(SESSION, DIPO_STARTED)) ? CHANGED : REFUSED;
}
static int through_key(u32 to, u32 before, int begins, const char *what)      /* has DiPO.exe call `to`. 1: the session is not in the state `before` any more */
{
  enum { F_KEY = 2, KEY = 2, LET_GO = 2, TAKEN_MS = 3000 };
  static const u32 words[] = { F_KEY, KEY, LET_GO };
  const rejoin_desc *r = unit->rejoin;
  u32 dll = client_dll(), took = 0, answer, state, t;
  if (!dll) return 0;
  aim.to = dll + to; aim.before = before; aim.begins = begins; aim.led = 0;
  answer = call(words, 3, &took, aim_key);
  aim.given = answer != FREE; aim.ever |= aim.given;
  for (t = GetTickCount(); (state = session_state()) == before && answer != FREE && GetTickCount() - t < TAKEN_MS; Sleep(2)) ;
  if (aim.led) for (int i = 0; !poke_word(r->key, dll + r->button) && i < 5; i++) Sleep(20);
  if (begins && aim.led && word(SESSION) == DIPO_STARTED) poke_word(SESSION, DIPO_WAITS);      /* the iPhone is only accepted while DiPO.exe waits for it */
  LOG("[car] to %s: answered with %u after %u ms, then the session went from %u to %u in %u ms", what, answer, took, before, state, GetTickCount() - t);
  return state != before && state != UNREADABLE;
}

/* Has the next session begin. Looked at again right before, in aim_key(), as the cable may have been pulled meanwhile. */
static int begin_next(void)
{
  enum { TRIES = 3, JAM_MS = 10000 };                  /* DiPO.exe may have been busy. While the menu has the queue it does not count for a while: without a next session the cable has to go and come */
  u32 t = GetTickCount();
  box_step("the iPhone's next session is to begin");
  for (int i = 0; i < TRIES; ) {
    SEEN(SEEN_CAR);
    u32 note = word(SESSION);
    if (word(CLIENT) != is.client || note < DIPO_WAITS || note > DIPO_STARTED) { LOG("[car] the iPhone has gone meanwhile: %u", note); return 0; }
    if (session_state() != IDLE) return 1;             /* the last try was only late */
    if (through_key(unit->rejoin->start, IDLE, 1, "begin")) return 1;
    if (aim.given || GetTickCount() - t > JAM_MS) i++;
  }
  LOGE("[car] the next session does not begin");
  return 0;
}

static int rejoin_steps(int which, u32 pause)                     /* 1: the iPhone is back; 0: it has to be unplugged and connected */
{
  enum { STOP_MS = 25000, BACK_MS = 20000 };           /* the stop gives a phone that does not answer 20 seconds. Also when the app is being closed: without a next session the unit's own CarPlay would stay dead */
  const rejoin_desc *r = unit->rejoin;
  u32 t = GetTickCount(), busy = 0, state;
  box_step("the iPhone's session is to end, so that it connects once more");
  if (!through_key(r->stop, RUNS, 0, "end")) { if (aim.given) LOGE("[car] the iPhone's session does not end"); return 0; }      /* not given: the queue was not free, or the camera has come, and rejoin() says so */
  for (;; Sleep(20)) {
    SEEN(SEEN_CAR);
    if (!look() || is.session <= DIPO_ALONE) { LOG("[car] DiPO.exe or the iPhone has gone meanwhile"); return 0; }
    state = session_state();
    if (state == IDLE && peek(client_dll() + r->busy, &busy, 4) && !busy) break;
    if (state == STARTING || state == RUNS) break;     /* the car has begun the next one by itself */
    if (GetTickCount() - t > STOP_MS) { LOGE("[car] the iPhone's session has not ended: state %u, busy %x, iPhone %u", state, busy, is.session); return 0; }
  }
  LOG("[car] the iPhone's session has ended after %u ms; state %u, iPhone %u", GetTickCount() - t, state, is.session);
  box_step("the iPhone is given %u ms to notice that", pause);
  for (t = GetTickCount(); session_state() == IDLE && GetTickCount() - t < (ending ? PAUSE_MS : pause); Sleep(20)) {      /* the app is being closed: nobody would see whether a shorter one was enough */
    SEEN(SEEN_CAR);
    if (!look() || is.session <= DIPO_ALONE) { LOG("[car] DiPO.exe or the iPhone has gone meanwhile"); return 0; }
  }
  int waited = GetTickCount() - t >= pause;            /* else the car has begun the next one by itself, and that says nothing about this pause */
  between = 1;                                         /* the settings follow what the next session is told */
  if (ending) new_size = -1;
  look();
  between = 0;
  if (session_state() == IDLE && !begin_next()) return 0;
  if (!ending && waited) pausing = which;
  for (t = GetTickCount(); GetTickCount() - t < BACK_MS && !ending && awaited(); Sleep(50)) {
    SEEN(SEEN_CAR);
    if (!look() || is.session <= DIPO_ALONE || is.session == DIPO_FAILED) {      /* FAILED: it gives the iPhone ten seconds. A cable that goes and comes mends that */
      LOGE("[car] the iPhone has not come back: iPhone %u after %u ms", is.session, GetTickCount() - t);
      return 0;
    }
    if (carplay_link == LINK_PHONE) { LOG("[car] the iPhone is back after %u ms", GetTickCount() - t); return 1; }
  }
  if (ending || !awaited()) return 1;                  /* nobody waits for it any more */
  LOGE("[car] the iPhone has not come back");
  return 0;
}

static volatile int rejoining;                         /* the program must not end now, see carplay_end() */
static int rejoin(void)
{
  rejoins--;
  if (!leave_mark(L"rejoin-try")) return 1;
  rejoining = 1; aim.ever = 0; asked_more = 0;
  int which = since_then == SILENT ? NO_PAUSE : phone_as > AS_UNIT ? FROM_OURS : pause_note.next, back = rejoin_steps(which, which == NO_PAUSE ? LONG_PAUSE_MS : pause_of(which));
  if (!back) { if (is.session > DIPO_ALONE) pause_was(0); pausing = NO_PAUSE; }      /* it has not come back. Not if the cable was pulled */
  rejoining = 0;
  DeleteFileW(kept(L"rejoin-try"));
  enum { VAIN_MOST = 4 };
  static int vain;
  if (!back && !aim.ever && ++vain < VAIN_MOST) { LOG("[car] nothing has been changed: that try does not count"); rejoins++; return 1; }      /* the menu had the queue */
  since_then = back ? UNPROVEN : FINE;
  return back;
}

/* what DiPO.exe knows of the phone's side, for the log */
static void log_answers(void)
{
  u32 a[7], b[7], unsent;
  const rejoin_desc *r = unit->rejoin;
  if (!r || !peek(r->screen, a, sizeof a) || !peek(r->sound, b, sizeof b) || !peek(r->unsent, &unsent, 4)) return;
  LOG("[car] as the phone says: the screen %u, the sound %u. It was told: screen %u %u %u %u %u, sound %u %u %u %u %u; still to be told: %x", a[0], b[0], a[2], a[3], a[4], a[5], a[6], b[2], b[3], b[4], b[5], b[6], unsent);
}

/* The iPhone hears of the driver map only when it connects. If it was there before the app, as when all starts with the car, this one time that it is made to connect once more has to come after our code for the map is in place:
 * else the map would wait for the cable. Not for ever: CarPlay comes first */
static int all_told(void)
{
  enum { TOLD_MS = 12000 };
  static u32 since;
  if (resize_placed()) { since = 0; return 1; }
  if (!since) { since = GetTickCount() | 1; LOG("[car] the iPhone is not made to connect once more before the map is there to be offered"); }
  return (int)(GetTickCount() - since) > TOLD_MS;
}
static int rejoin_due(void)                            /* the iPhone has the unit's size and the next one would get ours, or it is silent; and nothing important is going on */
{
  return unit->rejoin && !lent && rejoins > 0 && !by_note && (carplay_size == 1 || since_then == SILENT) && !ending && is.status != SAID_CAMERA && !graph30_covered() && session_state() == RUNS && !in_a_call() && all_told();
}

/* ---- the thread that does all this ---- */
static void picture_ends(int how)
{
  if (area_was[2]) place_touches(area_was);
  ways_end();
  video_stop();
  if (video_failed && direct.on) direct_off("the picture has failed");
  carplay_w = 0; memset(&stream_is, 0, sizeof stream_is); memset(&count, 0, sizeof count);
  carplay_live = how;
}
static void end_live(int how)
{
  LOG("[car] end (%d): %u pictures, %u key pictures, %u kB, the largest %u bytes, emptied %u times; decoded %u, drawn %u", how, count.pictures, count.keys, count.bytes >> 10, count.most, count.freed, video_pictures, on_screen());
  if (gate.hidden) LOG("[ring] the unit's player: %u pictures kept from it, %u times it was faster", gate.hidden, gate.slipped);
  gate.hidden = gate.slipped = 0;
  lent_end();
  give_back();
  picture_ends(how);
}

enum { SENDS_MS = 2000 };                              /* the stream begins 0.25 to 0.37 s after the phone has the screen (13 of 13 in the logs of one car), also without a cable */
static int says_no(void) { return unit->terms && !is.stream && is.screen && word(is.screen + 0x1C) == OWNER_CAR; }      /* after our question. A 3.2 does not tell it like that */

static DWORD worker(void *unused)
{
  u32 looked = 0, listed = 0, changed = 0, since = 0, asked_at = 0, tries = 0, decoded = 0, decoded_at = 0, given = 0, reported = 0;
  u32 phone_since = 0;                                 /* 0: there is none */
  int refusals = 0, returned = 0;
  int seen_now = 0;                                    /* a picture has been on the screen since the phone was asked */
  u32 started_at = 0;                                  /* when DiPO.exe said that all has started; 0: that was so when the app was opened */
  int session_was = -1;
  int ready = 0, state = 0;
  static int retried;                                  /* a silent iPhone has had its longer pause */
  static int shown_ever;                               /* a picture has been on the screen in this run */
  (void)unused;
  touch_stack(8);
  for (;; Sleep(ready ? 4 : 100)) {
    u32 now = GetTickCount();
    SEEN(SEEN_CAR);
    trace_watch(now, ending);
    if (trying && (ending || (int)(now - trying) > SETTLE_MS)) { trying = 0; DeleteFileW(kept(L"full-try")); }
    if (!state && !video_opening) trials_left();
    else if (!taken && !video_opening && graph30_state() == G30_NONE) trial_ends(&direct, 0);      /* the camera or a call has the display, and the filters are gone: the ignition may go off next */
    if (ending) {                                      /* the unit's own CarPlay page comes next, perhaps: it needs the unit's size */
      if (ready) { const resize_car c = { dipo, client_dll(), peek, poke, 0, 0, 0, 0 }; resize_end(); sound_end(&c); }
      if (ready && look()) {                           /* also without an iPhone: the next one is told what is noted, and the unit's own player cannot show our size */
        u32 v[SIZE_WORDS], t[TOLD_WORDS];
        if (is.told && peek(is.told + TOLD_SIZE, t, sizeof t) && size_in(t, TOLD_WORDS) > AS_UNIT) set_told(AS_UNIT);
        if (is.settings && peek(is.settings, v, sizeof v) && size_in(v, SIZE_WORDS) > AS_UNIT) { if (carplay_link == LINK_PHONE) keep_phone(); set_settings(AS_UNIT); }
        log_sync();
      }
      if (state) end_live(LIVE_NO); else lent_end();   /* before the program may end: a call to DiPO.exe that is left half done stops it for good */
      ending = 2;                                      /* draw-try stays until the filters are gone, too: carplay_closed() */
      return 0;
    }
    int go = wanted && full;
    static int went;
    if (go != went) { went = go; looked = 0; }         /* the camera may have come since the last look, and then full view is left in another way, see below */
    if (ready && now - listed > 2000) { listed = now; programs(); }
    if (now - looked >= (state || lent || is.status <= SAID_CALL || !ready || resize_quick() ? 40u : 250u) || (ready && taken && is.owner == OWNER_PHONE && says_no())) {
      looked = now;
      graph30_tidy();
      static u32 searched;
      if (!ready) {
        if (searched && now - searched < 2000) continue;
        searched = now | 1;
        if (carplay_link < 0 && carplay_link != LINK_RIVAL) continue;
        dipo_id = programs();
        if (!alone()) {
          if (carplay_link != LINK_RIVAL) LOG("[car] another CarPlay app still runs: it is waited for, and nothing is changed until then");
          carplay_link = LINK_RIVAL;
          continue;
        }
        if (carplay_link == LINK_RIVAL) { LOG("[car] the other CarPlay app has ended"); carplay_link = LINK_NONE; }
        if (!dipo_id) continue;
        dipo = open_process(0, 0, dipo_id);
        if (!dipo) dipo = open_process(0x1F0FFF, 0, dipo_id);
        LOG("[car] DiPO.exe is process %x, handle %x, error %u", dipo_id, (u32)dipo, dipo ? 0 : GetLastError());
        carplay_link = dipo ? known() : LINK_CLOSED;
        ready = carplay_link > 0;
        if (ready) { mend_key(); high_first(); draw_first(); direct_first(); crash_first(); }
        continue;
      }
      if (!look()) {
        LOGE("[car] DiPO.exe has ended");
        resize_gone(); sound_gone();
        calls = 0; taken = lent = 0; ready = 0; area_was[2] = 0; player_gets = ALL; carplay_link = LINK_NONE; carplay_size = 0; phone_as = AS_UNKNOWN; by_note = AS_UNIT; since_then = FINE; pausing = NO_PAUSE;      /* its handle stays open: the other thread may be using it */
        if (state) { state = 0; end_live(LIVE_NO); }
        continue;
      }
    }
    if (!ready) continue;
    if (carplay_link == LINK_PHONE) song_glance(now);
    if (direct_asked) direct_choose();
    resize_glance(count.pictures, count.keys);
    if (high_asked) high_choose();
    if (is.session <= DIPO_ALONE) { if (since_then == UNPROVEN && wanted && full && pausing != FROM_OURS) pause_was(0); pausing = NO_PAUSE; since_then = FINE; by_note = AS_UNIT; if (is.session == DIPO_ALONE) awake(); }      /* unplugged: the next connection is a real one. Before anything came: the driver may not have wanted to wait any longer. That is no proof, and a pause can take it, but not `ours` */
    if (carplay_link != LINK_PHONE) phone_since = 0; else if (!phone_since) phone_since = now | 1;
    if (is.session == DIPO_STARTED && session_was != DIPO_STARTED) started_at = session_was >= 0 ? now | 1 : 0;
    session_was = (int)is.session;
    static int opened;
    if (!opened && carplay_link == LINK_PHONE) { opened = 1; open_ring(); }
    if (unit->terms && looked == now) { still_on(now); not_on(now); }
    if (!state) {
      if (unit->terms && looked == now && page_stays(now)) { looked = 0; continue; }
      int early = !go && soon() && !careful && (is.status == SAID_OTHER || is.status == SAID_MEDIA) && is.owner == OWNER_CAR && !is.stream;
      if (!go) { if (carplay_live > 0) carplay_live = LIVE_NO; if (!early) continue; }
      if (carplay_link != LINK_PHONE) continue;
      if (!early && carplay_live != LIVE_ASKED && carplay_live != LIVE_REJOIN) carplay_live = LIVE_ASKED;
      if (unit->rejoin && is.session != DIPO_STARTED && (int)(now - phone_since) < SETTLED_MS) continue;
      if (started_at && (int)(now - started_at) < ASK_MS) continue;
      if (since_then == SILENT && rejoins <= 0) since_then = MUTE;      /* the second try could not even begin */
      if (since_then == SILENT && !rejoin_due()) continue;      /* a call, the camera: after that */
      if (rejoin_due()) {
        int as = since_then != SILENT ? kept_phone() : AS_UNIT;
        if (as != AS_UNIT) { LOG("[car] this iPhone still has %ux%u, and the pictures a second that it was asked for then: no more than 30, if that was by 0.1.19", size_as(as)[0], size_as(as)[1]); phone_as = as; set_settings(as); if (as != chosen_as && !tapped) { LOG("[car] so it is left as it is: it gets the other size when its cable goes and comes"); by_note = as; } }
        else if (needs_cable() || !rejoin_known()) rejoins = 0;
        else {
          carplay_live = LIVE_REJOIN;
          carplay_live = rejoin() ? LIVE_ASKED : LIVE_NOT_BACK;
          phone_since = 0; session_was = DIPO_WAITS;
        }
        looked = 0;
        continue;
      }
      if (early) continue;
      if (carplay_high == HIGH_FAILED && phone_as == AS_HIGH && rejoins <= 0) {      /* what failed is not opened again, and the usual one takes the cable */
        LOG("[car] this iPhone still sends the finer picture, and cannot be made to connect once more");
        wanted = 0; end_live(LIVE_NOT_BACK);
        continue;
      }
      graph30_anew();
      box_step(STEP_SHOWS "; size %d; before the phone is asked the decoder's events are %s", carplay_size, graph30_held() ? "there" : "not there");
      video_failed = 0;                                /* a failure of the last try does not end this one */
      tries = 0; refusals = returned = 0; changed = now - 1000; taken = 0;
      carplay_live = LIVE_ASKED;
      if (!open_ring()) { wanted = 0; end_live(LIVE_NO_RING); continue; }
      state = 1;
    }
    if (unit->terms && looked == now && !lent && is.owner == OWNER_FORCED && is.status <= SAID_CALL) lend();
    /* Full view is left while the camera or a call has the screen, by the key for the home screen for one, and the app stays open. The menu's "CarPlay" after that
     * still has to be passed over, or the car's own page would come and end this app (seen in a car). So only the picture ends here, and the rest when it is over. */
    int waits = !go && lent && carplay_link == LINK_PHONE;
    if (waits && carplay_live != LIVE_NO) { LOG("[car] not in full view any more, while the menu says %u: its next \"CarPlay\" is passed over all the same", lent_word); taken = 0; picture_ends(LIVE_NO); }
    if (go && carplay_live == LIVE_NO) carplay_live = LIVE_ASKED;      /* in full view again, before that */
    if (!waits && (!go || carplay_link != LINK_PHONE)) { LOG("[car] %s", !wanted ? "stopped" : !full ? "not in full view any more" : "the iPhone is gone"); state = 0; end_live(LIVE_NO); continue; }
    if (looked == now && rejoin_due()) { LOG("[car] the iPhone's picture is not of the size that is wanted, and it may connect once more now"); state = 0; end_live(LIVE_ASKED); continue; }      /* it had to wait: a call, the camera */

    if (taken && is.status != said) {                  /* the menu shows something else: a call, the camera, a message. It has taken the screen back itself */
      LOG("[car] the menu now says %u, it said %u", is.status, said);
      taken = 0; tries = 0; changed = now;
      if (unit->dll) { video_stop(); carplay_w = 0; need_key = 1; carplay_live = LIVE_ASKED; }      /* a 3.0: the picture is away before the camera comes, and new filters are made for it afterwards, see part() in graph30.c */
    }
    if (unit->terms && looked == now) {
      int how = lent_goes();
      if (how) looked = 0;
      if (how == LENT_DEAF) { LOGE("[car] given up: DiPO.exe does not answer"); wanted = 0; state = 0; end_live(LIVE_NO_ANSWER); deaf = 1; }
      if (how == LENT_OVER) { tries = 0; changed = GetTickCount() - (QUIET_MS - QUIET_OURS_MS); }
      if (how) continue;
    }
    if (waits) continue;
    if (graph30_covered()) changed = now;              /* the camera still has the display, whatever the menu says: half a second after that */
    u32 no_after = 0;                                  /* the iPhone has said no: at once, see phone_took_it() */
    int came_unseen = carplay_w && !seen_now;          /* pictures have come, and all of them are still in the decoder */
    if (taken && unit->terms && looked == now && is.owner == OWNER_CAR && !is.stream && !video_failed && !graph30_covered() && (came_unseen ? returned < RETURNS : !carplay_w && !video_opening && refusals < REFUSALS)) {
      no_after = (now - asked_at) | 1; taken = 0; tries = 0;
      if (came_unseen) { returned++; video_stop(); carplay_w = 0; need_key = 1; } else refusals++;      /* what the decoder holds is of the old stream */
    }
    /* if the menu said "CarPlay" last and this page is there all the same for three seconds, that is out of date */
    if (no_after || (!taken && (is.status == SAID_MEDIA || is.status == SAID_OTHER ? now - changed > QUIET_MS : is.status == SAID_CARPLAY && now - changed > 3000))) {
      if (tries++ >= 3 || !take(no_after, came_unseen ? TAKES_AGAIN_MS : ANSWER_OF_IT_MS)) { LOGE("[car] given up after %u tries", tries); int how = tries > 3 ? LIVE_NO_PICTURE : LIVE_NO_ANSWER; wanted = 0; state = 0; end_live(how); continue; }
      if (!taken) { tries--; looked = 0; changed = now; continue; }      /* the menu was faster: that was no try. What it says is looked at first */
      since = decoded_at = asked_at = GetTickCount(); decoded = video_pictures; need_key = 1; lost = seen_now = 0; given = count.pictures;
      continue;
    }
    if (is.status == SAID_CAMERA || is.status == SAID_CALL) changed = now;      /* half a second after it ends */
    read_ring(now);
    if (!taken) continue;

    if (graph30_covered()) { since = decoded_at = now; decoded = video_pictures; given = count.pictures; continue; }      /* the camera, though the menu says nothing of it: nothing is asked of the phone or the menu meanwhile */
    if (size_anew) { size_anew = 0; since = decoded_at = asked_at = now; decoded = video_pictures; given = count.pictures; }
    if (carplay_unseen && decoded_at != since) { decoded_at = now; given = count.pictures; }      /* nothing can be drawn */
    if (video_opening && now - asked_at < OPENING_MOST_MS) { since = decoded_at = now; given = count.pictures; }
    if (video_pictures != decoded) { shown_ever = seen_now = 1; decoded = video_pictures; decoded_at = now; given = count.pictures; carplay_live = LIVE_YES; refusals = returned = 0; if (now - since > (unit->dll ? 5000u : 20000u)) tries = 0; }      /* a 3.0 may be too slow for a while, and is not given up for that */
    if (carplay_w) {
      u32 a[4] = { 0, 0, (u32)carplay_w, resize_top(carplay_w, carplay_h) ? FULL_H : (u32)carplay_h };      /* the whole picture, also in the tile: DiPO.exe scales touches by this, and what is outside the tile is left out in fingers() */
      where(&a[0], &a[1]);
      if (looked == now) { place_touches(a); if (is.input && !word(is.input + 0x38)) poke_word(is.input + 0x38, 1); }
    }
    if (now - reported > (now - since < 20000 ? 1000u : 10000u)) {
      reported = now;
      log_speed(now);
      LOGD("[ring] %u pictures, %u kB, the largest %u; decoded %u, drawn %u; used %u, %u kept from the unit's player; %u MB free", count.pictures, count.bytes >> 10, count.most, video_pictures, on_screen(), ring->used, gate.hidden, free_memory());
    }
    direct_goes_on(now); best_second(now);
    if (looked == now) watch_drawing(now, since);
    if (video_failed && sent_as() == AS_HIGH) {
      if (graph30_other_width()) { LOG("[car] once more, with the other width"); state = 0; end_live(LIVE_ASKED); continue; }
      if (chosen_as == AS_HIGH && high.on) {           /* the usual one comes by itself, if the iPhone can be made to connect once more. Once it has gone well this is a failure like any other */
        high_off("the finer picture has not come up, or has failed soon");
        int again = unit->rejoin && rejoins > 0;
        if (!again) wanted = 0;
        state = 0; end_live(again ? LIVE_ASKED : LIVE_NOT_BACK);
        looked = 0;                                    /* the size is to be known before the next round, or this iPhone is asked again first */
        continue;
      }
    } else if (video_failed && graph30_apart() && usual_size[FPS] == FPS_WANTED && (!shown_ever || drawn.on)) draw_as_before("the picture has not come up, or has failed soon");
    if (video_failed) { wanted = 0; state = 0; end_live(LIVE_NO_DECODER); continue; }
    trials_go_on(now - since);
    if (is.owner == OWNER_CAR && decoded_at != since && now - since > 1500) { LOG("[car] the phone has given the screen back"); wanted = 0; state = 0; end_live(LIVE_NO); continue; }
    if (is.stream) { if (since_then != FINE) log_answers(); since_then = FINE; pause_was(1); awake(); }
    if (since_then != FINE && asked_more < ASKS_MORE && now - since > ASK_AGAIN_MS && is.owner == OWNER_PHONE && word(unit->rejoin->screen) != PHONE_HAS_IT) {      /* it has said nothing. Else its picture is on the way, or lost */
      asked_more++;
      LOG("[car] the iPhone has not answered for %u ms: it is asked again", now - since);
      log_answers();
      give_back(); tries = 0; changed = now;
      continue;
    }
    if (since_then != FINE && now - since > (asked_more ? ANSWER_LAST_MS : ANSWER_MS)) {
      LOGE("[car] the iPhone is back, but does not answer");
      int cable = pausing > 0;                         /* seen in a car, twice: 15 s and a further connection did not wake it. Only the cable does, so that is said at once */
      pause_was(0);
      log_answers();
      since_then = since_then == UNPROVEN && !cable && !retried++ ? SILENT : MUTE;
      state = 0;
      if (since_then == SILENT) { rejoins = 1; end_live(LIVE_REJOIN); } else { asked_more = 0; wanted = 0; end_live(LIVE_NOT_BACK); }      /* a tap asks as often again */
      continue;
    }
    /* it begins anew where a key picture is needed: the phone sends one only at the start */
    const char *why = lost ? "a piece is missing" : by_itself && !is.stream && !seen_now && count.pictures == given && now - since > SENDS_MS ? "it has taken the screen by itself, but sends nothing" : resize_stuck() ? "it stands still after a change of its size" : decoded_at != since && !is.stream && is.owner == OWNER_PHONE && !resize_patient() ? "the stream has ended, though nobody else wants the screen" : decoded_at == since && now - since > 12000 ? "no picture came" : graph30_wants_key() && carplay_w && now - decoded_at > (tries > 1 ? 3000u : 300u) ? "the hardware decoder waits for a whole picture" : count.pictures - given > 20 && now - decoded_at > (decoded_at == since ? FIRST_PICTURE_MS : 3000u) ? "pictures come, but none can be decoded" : 0;
    if (why) {
      LOGE("[car] once more: %s; the last picture came %u ms ago, %u MB free", why, now - came, free_memory());
      log_answers();
      box_step("letting the stream go, to begin anew");
      video_stop();                                    /* what still waits for the decoder is of the old stream */
      give_back(); changed = now; carplay_w = 0; carplay_live = LIVE_ASKED;
    }
  }
  return 0;
}

/* ---- fingers. DiPO.exe gets all touches itself, keeps the last 60 of them, and passes on those of one finger: which, the menu tells it, by the
 * number of the finger and the time from when it counts. We take both from what it keeps. ---- */
typedef struct { u32 finger, time, down, x, y; } touch;

static int (*finger_call(void))(BYTE, const u32 *, u32)
{
  static u32 room[512];
  HANDLE ipi = dll_load("IPILib.dll");
  void *(*have)(void) = dll_function(ipi, "?GetInstance@IPI_ExternalInterface@@KAPAV1@XZ");
  void (*make)(void *) = dll_function(ipi, "??_FIPI_ExternalInterface@@QAAXXZ");
  int (*name)(BYTE, const u32 *, u32) = dll_function(ipi, "?NotifyTouchEvent@IPI_DiPO@@SA?AW4IPI_RESULT@@EPAKK@Z");
  if (!have || !make || !name) return 0;
  box_step("IPILib's object is made, for touches");
  if (!have()) make(room);
  LOG("[touch] IPILib's object: %x", (u32)have());
  return have() ? name : 0;
}

/* The times are the lowest 16 bits of the unit's clock and begin anew every 65.5 seconds: here they are made whole. Compared as they
 * are, no touch arrives any more after that. */
static u32 whole(u32 time) { u32 now = GetTickCount() + 1000; return now - (u16)(now - time); }
static int apart(u32 a, u32 b) { int d = (int)(a - b); return d < 0 ? -d : d; }

/* Two fingers. DiPO.exe passes on the one that was named, and keeps what the other ones do. While the first is down, the app says where the second is, and our code in DiPO.exe puts it into the same
 * report (resize/inside30.c). The second one ends with the first; what it still does then is nothing new, until it was up. */
static struct { u32 finger, seen, since, moves; int down, x, y, first_x, first_y; } pair;      /* finger: the second one, 0: none yet; seen: up to when its movements are known; first_x, first_y: where it began */
enum { GONE_MS = 300 };                                /* nothing of a finger for so long: it is up. While it is down there is something about a hundred times a second (in the car, December 2026) */
static void pair_ends(void)
{
  if (pair.moves) LOG("[touch] two fingers: the second one from %d,%d to %d,%d of %d in %u ms, %u places", pair.first_x, pair.first_y, pair.x, pair.y, PINCH_MOST, pair.seen - pair.since, pair.moves);
  pair.moves = 0;
}
static int part_of(u32 at, u32 from, u32 all) { u32 d = at - from; return at < from || !all || d > all ? -1 : (int)(d * PINCH_MOST / all); }
static void second_finger(const touch *t, int n, u32 first)
{
  u32 x, y;
  where(&x, &y);
  for (int i = 0; i < n; i++) {                        /* all that is new, as it came: only the last place counts, but none of its ups is to be missed */
    if (t[i].finger == first || (int)(whole(t[i].time) - pair.seen) <= 0 || (pair.down && t[i].finger != pair.finger)) continue;
    int u = part_of(t[i].x, x, (u32)carplay_w), v = part_of(t[i].y, y, resize_top(carplay_w, carplay_h) ? FULL_H : (u32)carplay_h);
    int down = t[i].down && u >= 0 && v >= 0 && !(carplay_tile && (t[i].x >= x + TILE_W || t[i].y >= y + TILE_H));
    pair.seen = whole(t[i].time);
    if (!down && !pair.down) continue;
    if (down) {
      if (!pair.down) { pair_ends(); pair.finger = t[i].finger; pair.since = pair.seen; pair.first_x = u; pair.first_y = v; }
      pair.x = u; pair.y = v; pair.moves++;
    }
    pair.down = down;
    pinch_second(down, pair.x, pair.y);
  }
}
/* 1: the second finger of what has just ended is still there */
static int still_the_second(const touch *t, int n, u32 now)
{
  if (!pair.finger) return 0;
  pair_ends();
  if (pair.down) pinch_second(0, pair.x, pair.y);      /* it ends with the first one in DiPO.exe too; but if that one's end got lost there, it would still be down with the next touch */
  pair.down = 0;
  for (int i = n - 1; i >= 0; i--) if (t[i].finger == pair.finger && (int)(whole(t[i].time) - pair.seen) >= 0) {
    if (!t[i].down) break;
    pair.seen = whole(t[i].time);
    return (int)(now - pair.seen) < GONE_MS;
  }
  return 0;
}

/* A touch is passed on when the page says that it was pressed. The unit does not tell the page of every swipe, so one that begins on the
 * picture is passed on without that; a tap is not, as it may be meant for something of the unit's over the picture. */
static DWORD fingers(void *unused)
{
  static touch t[64];
  int (*name_finger)(BYTE, const u32 *, u32) = 0;
  int done = 0, waits = 0, named = 0, tried = 0;
  u32 before = 0, named_at = 0;
  (void)unused;
  touch_stack(4);
  for (;; Sleep(carplay_live == LIVE_YES ? 8 : 200)) {
    u32 k[4] = { 0 }, thread, now = GetTickCount();
    int n = 0, i, from = -1;
    if (carplay_live == LIVE_YES && !tried++) name_finger = finger_call();
    if (carplay_live != LIVE_YES || !name_finger) { waits = 0; done = presses; continue; }
    int pressed = done != presses;
    thread = word(is.input + 8);
    if (thread && peek(thread + 0x100, k, 16) && (!k[0] || pinch_told())) {
      n = (int)(k[3] - k[2]) / (int)sizeof(touch);
      if (n < 1 || n > 64 || !peek(k[2], t, (u32)n * sizeof(touch))) n = 0;
    }
    if (k[0]) {                                        /* one is being passed on, and all further ones of that number */
      done = presses; waits = 0;
      if (pinch_told()) { if ((int)(before - pair.seen) > 0) pair.seen = before; second_finger(t, n, k[0]); }
      continue;
    }
    if (still_the_second(t, n, now)) { before = pair.seen; done = presses; waits = 0; continue; }
    if (pair.finger) { if (n) before = whole(t[n - 1].time); memset(&pair, 0, sizeof pair); }
    for (i = n - 1; i >= 0 && t[i].finger == t[n - 1].finger && (!before || (int)(whole(t[i].time) - before) > 0); i--) {
      if (t[i].down) from = i; else if (from >= 0) break;      /* the touch before, of the same number */
    }
    if (from >= 0 && (int)(now - whole(t[from].time)) > 1500) from = -1;      /* an old one, that was not for the picture */
    int swipe = 0;
    u32 x, y;
    where(&x, &y);
    if (from >= 0 && !pressed && now - named_at > 100) {       /* until then DiPO.exe may still have what was just passed on */
      const touch *f = &t[from];
      for (i = from + 1; i < n; i++) if (t[i].down && apart(t[i].x, f->x) + apart(t[i].y, f->y) > 24) swipe = 1;
      if (resize_covers((int)f->x - FULL_X, (int)f->y - FULL_Y)) swipe = 0;
      if (carplay_unseen) swipe = 0;                   /* nobody can mean what is not to be seen */
      if (carplay_tile && (f->x < x || f->x >= x + TILE_W || f->y < y || f->y >= y + TILE_H)) swipe = 0;      /* the rest of the home screen is the unit's */
      /* what is outside the picture is kept as "up, in its corner": this one came in from there */
      if (from && !f[-1].down && f[-1].x == x && f[-1].y == y && whole(f->time) - whole(f[-1].time) < 60) swipe = 0;
    }
    if (from < 0 || (!pressed && !swipe)) {
      if (pressed && ++waits > 50) {
        LOGD("[touch] a press that DiPO.exe does not have; %d kept, the last one %u ms ago, clock %u", n, n ? now - whole(t[n - 1].time) : 0, now);
        done = presses; waits = 0;
      }
      continue;
    }
    before = whole(t[n - 1].time); named_at = now; done = presses; waits = 0;
    if (!named++) box_step("the first touch is passed on");
    /* shortcut: of a touch during which the 16 bits begin anew, what came after that and before this call is left out; matters once in thousands */
    int e = name_finger(1, &t[from].finger, t[from].time);
    trace(PATH_FINGER);
    LOGD("[touch] finger %u from %u at %u,%u: %d; %d kept%s", t[from].finger, t[from].time, t[from].x, t[from].y, e, n, swipe ? "; a swipe that the page was not told of" : "");
  }
  return 0;
}

void carplay_start(int opened, int unasked) { graph30_check(); first_size(); map_first(careful); by_the_unit = unasked; opened_at = opened ? GetTickCount() | 1 : 0; thread_start("carplay", worker, 0, 128 * 1024, 249); thread_start("fingers", fingers, 0, 0, 249); }
void carplay_resize(void) { new_size = 1; }
void carplay_choose_high(int on) { high_asked = on ? 1 : -1; }
void carplay_show(int on)
{
  if (on == SHOW_UNASKED && careful) { LOG("[car] the last start ended badly: CarPlay waits for a tap"); return; }
  if (on && carplay_live < 0) carplay_live = LIVE_NO;
  wanted = on != SHOW_NOT;
}
void carplay_full(int on)
{
  full = on;
  __sync_synchronize();
  if (on) opened_at = 0;
}
void carplay_press(void) { presses++; }
void carplay_end(void) { ending = 1; for (int i = 0; i < 550 + 200 && ending != 2; i = rejoining ? 0 : i + 1) Sleep(20); }      /* DiPO.exe can take five seconds, twice, and resize_end() four. rejoin() ends by itself, after STOP_MS and three tries at most */
