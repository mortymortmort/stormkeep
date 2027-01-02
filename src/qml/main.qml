// Stormbreaker's page, while the iPhone's picture is not there: how things stand, the five tests, and the button for CarPlay.
//
// Unlike Mjolnir's, it never opens CarPlay by itself, so that the tests can be reached with an iPhone connected, too. The exception is a test with the iPhone: there CarPlay opens when the iPhone
// is connected again, as the test needs its picture. When such a test is over, CarPlay goes and the page is here again, with the question: whether a button over CarPlay can be reached is not certain.
//
// The window covers all 768 x 1024 pixels, see-through; view/shell.cpp sets the properties below. 748 x 856 of it are the app's in
// full view. The iPhone's picture lies on the unit's video plane under this page, or view/screen.c draws it over it.
import QtQuick 2.0
import "Theme.js" as T

Item {
    id: plane
    width: 768; height: 1024

    property int safeX: 0
    property int safeY: 0
    property int safeWidth: 0
    property int safeHeight: 0
    property int freeY: 0                         // on the home screen a banner of the unit covers what is above
    property int layoutState: 0                   // 3: a place on the home screen, 4: full view
    property int planeMode: 0                     // 1: DirectShow draws CarPlay on the unit's video plane
    property int car: 0                           // the car's CarPlay program. -3: another CarPlay app has it, -2: another one than we know, -1: out of reach, 0: not found yet, 1: there, 2: with an iPhone
    property int size: 0                          // 0: the car's own, 1: full once the iPhone is unplugged, 2: full
    property int live: 0                          // 0: no, 1: the iPhone is asked, 2: its picture is there, 3: it connects once more for the full size, below 0: why it ended
    property int pictureHeight: 0                 // of the iPhone's picture while it is on the screen
    property int hold: 0                          // why full view does not come by itself. 1: the camera or a call has the screen, 2: the last start ended badly
    // The iPhone's map between the gauges, view/resize.c. 0: off; 1: on, the iPhone has not been told yet; 2: it was told of the driver display; 3: its map comes; 4: it is between the gauges; 5: over; 6: over, none came.
    // Below 0: it has ended by itself, for this reason
    property int mapping: 0
    property int mapPictures: 0
    // The iPhone's own button for the size, view/resize.c. 0: off; 1: on, the iPhone has not been told yet; 2: it knows both sizes; 3: it has been told which one counts; 4: CarPlay is small; 5: it said no;
    // 6: it does not answer; 7: over. Below 0: it has ended by itself, for this reason. Not together with the map: both need the same place in the car's CarPlay program
    property int resizing: 0
    property bool sizeOn: !tileOn && resizing > 0 && resizing < 7
    property int fills: 1                         // the video plane is only as high as a small CarPlay, so what is below can be seen
    property int smallHeight: 480                 // so much of full view CarPlay has when it is small. Its picture stays as large as ever, and is empty below that
    property bool strip: showing && !tileOn && resizing === 4      // what is below is ours
    property int last: 0                          // what was tapped last, so what the page speaks of: 1 the driver map, 2 the size button
    property string what: last === 2 ? "size button" : "driver display"
    onSizeOnChanged: if (sizeOn) next(); else if (full && car === 1 && !mapOn && !asked) command(2, 0)      // turned off before an iPhone came: CarPlay does not open with it any more
    property int direct: -1                       // direct drawing, view/direct.c. -1: not on this unit, 0: off, 1: on, 2: off again, as it did not go well
    property int keepMap: 0                       // 1: the map begins with the app, and comes back by itself after a failure, view/keep.h
    property bool mapOn: mapping > 0 && mapping < 5
    onMappingChanged: if (mapping === 4 && showing) labelTime.restart()
    // How the map from the iPhone is to be, view/look.c. view: 0 the map with the next turn, 1 the map, 2 the next turn. largeMap and dock count from the next time that the map is turned on
    property int view: 0
    property bool arrival: true
    property int highMiddle: 0                   // with the driver map both have a size in between
    property int highApart: 0                    // with High resolution the processor draws the driver map
    property int cardAt: 0                       // where the iPhone puts the next turn and the arrival time: 0 it finds a place, 1 top, 2 left, 3 right
    property bool compass: false
    property int largeMap: 0                      // SIZE_ in view/unit.h: 0 as it is, 1 large, 2 small, 3 medium, 4 extra large
    property int night: 0                         // CarPlay and the driver map are light or dark. 0: as the car says, 1: always light, 2: always dark
    // How it goes, for the page. mapTold: pictures a second that this iPhone was asked for; mapNow, mapBest: how many were shown in the last seconds, and the most so far. carBest: the most pictures of CarPlay within a second,
    // and smooth: how direct drawing went, since CarPlay was opened last. 0: off, 1: it waits for the next time, 2: it has not begun, 3: on, 4: for each second picture
    property int mapTold: 0
    property int mapNow: 0
    property int mapBest: 0
    property int carBest: 0
    property int smooth: 0
    property string smoothSays: direct === 2 ? "Smoother CarPlay failed. Your car uses the usual way"
                              : smooth === 1 ? "Smoother CarPlay starts the next time you open it"
                              : smooth === 2 ? "Smoother CarPlay did not start" : smooth === 3 ? "Smoother CarPlay was active"
                              : smooth === 4 ? "Smoother CarPlay was active, at half speed" : direct === 1 ? "Smoother CarPlay starts when you open it" : "Smoother CarPlay is off"
    property int chips: 0                         // 1: the video chip draws the driver map now, view/second.c
    property int refused: 0                       // 1: the connection broke off each time that the map was offered, as with some wireless adapters
    // The page's own look, and the logs
    property int menu: 0                          // 0: dark, 1: light
    property int accent: 0                        // which colours, see Theme.js
    property var c: T.colours(menu === 1, accent)
    property int stick: 0                         // the logs, view/stick.c. 0: nothing, 1: they are being saved, 2: they are on the stick, -1: there is none, -2: it did not go well
    property string report: ""                  // view/report.h, set when it is asked for
    property bool reporting: false
    property int saved: 0                        // 1: "Save settings" has written them and read them back; -1: it could not
    property int stable: 0                       // 1: the version with every feature, but without the two newest ways to draw: see STABLE in view/
    property int tone: 0                         // the sound of CarPlay's music, view/sound.c and tests/make_sound.py: 0 flat, 1 bass, 2 warm, 3 clear voice, 4 bright, 5 to 10 the profiles, 11 the owner's own
    property int eq0: 0                          // its five bands: 0, 1 to 6 up, 7 to 12 for 1 to 6 down
    property int eq1: 0
    property int eq2: 0
    property int eq3: 0
    property int eq4: 0
    property int loud: 0                         // 0 as loud as the original, 1 and 2 louder
    property bool tuning: false                  // the page with them is open
    property var sounds: [{ tone: 0, name: "Flat", wide: 0, even: 0, says: "As your iPhone sends it" }, { tone: 5, name: "Studio", wide: 0, even: 0, says: "Clean and balanced, with less boom from the doors" },
        { tone: 8, name: "Signature", wide: 1, even: 0, says: "Deep bass, clear highs and a wider sound" }, { tone: 6, name: "Stage", wide: 1, even: 0, says: "Singers up front, the band wide around them" },
        { tone: 7, name: "Concert", wide: 2, even: 0, says: "Wide and soft, like a seat further back" }, { tone: 9, name: "Deep bass", wide: 0, even: 0, says: "The lowest notes. Turn it down if the doors rattle" },
        { tone: 1, name: "Bass", wide: 0, even: 0, says: "More bass" }, { tone: 2, name: "Warm", wide: 0, even: 0, says: "Fuller, with softer highs" }, { tone: 4, name: "Bright", wide: 0, even: 0, says: "More highs" },
        { tone: 3, name: "Voice", wide: 0, even: 0, says: "For podcasts and audiobooks" }, { tone: 10, name: "Night", wide: 0, even: 1, says: "Less bass, and even volume" }, { tone: 11, name: "My EQ", wide: -1, even: -1, says: "Your own five bands. Tap My EQ again to change them" }]
    function soundIs(one) {                      // width and even volume go with a profile, and can be changed after it; My EQ leaves them
        if (one.tone === 11) tuning = true
        if (tone !== one.tone) { tone = one.tone; command(37, tone) }
        if (one.wide >= 0 && wide !== one.wide) { wide = one.wide; command(38, wide) }
        if (one.even >= 0 && even !== one.even) { even = one.even; command(39, even) }
    }
    function eqIs(band) { var v = [eq0, eq1, eq2, eq3, eq4][band]; return v > 6 ? 6 - v : v }      // in dB
    function eqTo(band, db) {
        db = Math.max(-6, Math.min(6, db))
        if (db === eqIs(band)) return
        var v = db < 0 ? 6 - db : db
        if (band === 0) eq0 = v; else if (band === 1) eq1 = v; else if (band === 2) eq2 = v; else if (band === 3) eq3 = v; else eq4 = v
        command(68 + band, v)
    }
    property int wide: 0                         // 0 off, 1 wide, 2 extra wide
    property int even: 0
    property int sound: 0                        // 0 off, 1 waits for music, 2 on, 3 what plays is of another kind, -1 it did not go well, -2 not on this unit
    property int door: 0                         // the wireless check, see view/door.c: 1 open, no address yet; 2 open; 3 and 4 over, reached or not; -1 it could not be opened
    property int doorHits: 0
    property int doorSpeed: 0                    // in tenths of a million bits a second
    property int doorAt0: 0
    property int doorAt1: 0
    property int doorAt2: 0
    property int doorAt3: 0
    function webAt(a) { return (a >>> 24) + "." + (a >>> 16 & 255) + "." + (a >>> 8 & 255) + "." + (a & 255) + ":52299"; }
    function doorList() { var all = [doorAt0, doorAt1, doorAt2, doorAt3], out = ""; for (var i = 0; i < 4; i++) if (all[i]) out += (out ? "\n" : "") + webAt(all[i]); return out; }
    property int logs: -1                         // how much the logs take in the car, in tenths of a MB
    property int own: 0                           // why there are none, view/second.h. 1: there are, 2: the map stands still, 3: it learns, 4: too much stands still, 5: the map turns, 6, 7, 8: not on this unit
    property string ownSays: own === 2 ? "Extra ones come when you drive" : own === 3 ? "Extra ones come soon" : own === 4 ? "Too much on it for extra ones" : own === 5 ? "No extra ones in a turn"
                           : own === 6 ? "Unit is too slow for extra ones" : own === 7 ? "Extra ones did not look right, so they are off" : own === 8 ? "No extra ones on this unit" : own === 0 ? "The video chip does not draw it yet" : ""
    property bool calls: false                    // who calls, in the song's place, view/song.c
    property bool bar: false                      // the driver display's line, view/player.c: how far the song is
    property bool upNext: false                   // and what comes after it
    property bool gauge: false                    // how many pictures a second the map has
    property bool breaks: false                   // a word after each two hours
    property int design: 0                        // of the song line: 0 a line, 1 a pill, 2 a card with two rows. view/player.h
    property int lineStyle: 0                     // 0 dark, 1 light, 2 the theme's colour
    property bool brief: false                    // the song goes after some seconds, until something changes
    property int mirror: 0                        // the driver display shows 0 the iPhone's map, 1 to 3 a part of CarPlay
    property bool mapFirst: false                 // High resolution goes before the driver map's speed
    property bool trips: false                    // the other lines of what the car says
    property bool road: false
    property bool force: false
    property bool tires: false
    property bool warns: false                    // doors, tires, fuel
    property int fastAt: 0                        // a speed of the owner's own: 0 none, else 65 mph and up, in steps of 5; car_limit() in view/car.c
    property bool mix: false                      // these lines also while music plays
    property bool lineTop: false                  // the line is above the map
    property bool lineDims: false
    property bool songColor: false
    property bool hello: false
    property bool trip: false                     // range and fuel use while no song is there, view/car.c
    property bool lining: false                   // the page with all of that is open
    property bool covers: false                   // the song's cover in the player
    property bool pops: false                     // a new song stands out for a moment
    property bool player: false                   // the song below the driver map, view/player.c
    property int high: -1                         // the finer picture, as in Mjolnir. -1: not on this unit, 0: off, 1: on, 2: off again, as it did not go well
    property int boot: 0                          // the unit opens the app by itself, view/boot.h. -1: that cannot be changed, 0: off, 1: on, 2: it has gone off by itself
    property bool quick: false                    // pictures of our own are asked for, view/resize.c
    onTestedChanged: if (reporting) command(41, 1)
    property int tested: 0                        // the display's own test, view/second.h: more than 0: so many a second
    property int mapMade: 0                       // of mapNow, so many a second are made by the app, view/between.c
    // Two fingers in CarPlay, from the iPhone's next connection on: with the map, the size button and the tile, and by itself. pinching: how it is by itself, as resizing
    property bool pinch: false
    property int pinching: 0
    onPinchChanged: next()
    // CarPlay goes on in the open tile of the home screen, view/resize.c. It uses the two sizes, so not together with the map or the size button
    property bool tileOn: false
    property int pictureUp: 0                     // the video plane has got a picture since it was put up: until then it is black
    property int fullTaps: 0                      // the iPhone's own button for the size was tapped, in the tile
    onFullTapsChanged: if (!full && tileOn) fullScreenAsked()
    property bool place: full || (tileOn && layoutState === 3)      // CarPlay may be here
    property bool fitting: showing && tileOn && (pictureHeight === 0 || (planeMode && !pictureUp))      // CarPlay has moved, and its picture for the new place is not there yet
    onTileOnChanged: if (tileOn) next(); else if (full && car === 1 && !mapOn && !sizeOn && !pinch && !asked) command(2, 0)
    property int tab: 0                           // of the settings: 0 the map, 1 CarPlay, 2 how it looks, 3 the car
    property int mapRate: 15                      // pictures a second that the iPhone is asked for, view/rate.h. It too counts from the next time
    function withMusic(on) { if (on && !mix) { mix = true; command(62, 1) } }      // what the car says would not be seen otherwise while music plays
    function sing() { player = !player; command(33, player ? 1 : 0) }
    function turnNight() { night = (night + 1) % 3; command(27, night) }
    property int homeTaps: 0                      // our icon in CarPlay was tapped: this page comes, as after the home button and Open full view. The map goes on
    onHomeTapsChanged: if (showing) { comeBack = false; if (full) close(); else fullScreenAsked() }      // in the tile it leads to full view
    property int dock: 0                          // where CarPlay has its bar of icons. 0: where the iPhone puts it, 1: at the bottom, 2: at the driver's side
    // Nothing of this page was to be seen over CarPlay in the car (the owner, 28 December 2026), though a finger reached it there: so the keys for the map are on the page itself. This label is there for a moment, for
    // view/gauge.c to look for it in the display's memory. It takes no finger
    property bool labelled: showing && mapOn && labelTime.running
    onLabelledChanged: command(19, labelled ? 1 : 0)
    onShowingChanged: { if (showing) { settings = why_ = false; opened = true } if (showing && mapOn) labelTime.restart() }
    Timer { id: labelTime; objectName: "labelTime"; interval: 10000 }
    property bool over: false                     // the map has ended while CarPlay had the screen: the page comes back
    property int dim: 0                           // view/dim.c. -7: an earlier run of the app was cut off, and the car's map could not be put back
    property int chip: 0                          // view/chip.h. -8: an earlier version of the app was cut off in its video test, and the unit was not restarted since: CarPlay gets no decoder before that
    property bool settings: false                 // the second page, with what is set once. CarPlay, and leaving full view, close it
    property bool inSettings: settings && full && car > 0
    property bool calm: !mapOn && !sizeOn && !tileOn && live < 1      // what the iPhone hears only when it connects can be changed now
    property bool opened: false                   // CarPlay was on the screen since the app was opened: the large key leads back to it
    // How it stands, as one colour: 2 all is well, 1 something is waited for, 0 it needs the owner
    property bool wrong: damaged || chip === -8 || dim === -7 || car === -1 || car === -2 || live < 0 || (full && live === 0 && car > 0 && leftAlone) || (last !== 2 && mapping < 0) || (last === 2 && resizing < 0)
    property int level: wrong ? 0 : car !== 2 || live === 1 || live === 3 || mapping === 1 || mapping === 2 || mapping === 6 || resizing === 1 || resizing === 5 || resizing === 6 || pinching === 1 ? 1 : 2
    property bool why_: false                     // the line was tapped: all is said, also what does not matter now
    property bool idle: says === about            // nothing is to be said but what the app is for
    function lead(to) { tab = to; settings = true }
    property bool tapped: false                   // the map's key: before that there is nothing to say about it

    function ended(why) {                         // the map, by itself
        return why === -1 ? "The " + what + " function cannot operate in your car. The app made no changes."
             : why === -2 ? "A different app changed CarPlay in your car. Restart your head unit."
             : why === -3 ? "The " + what + " function did not start. The app made no changes. To try again, restart your head unit."
             : why === -4 ? "The app cannot change CarPlay now. Restart your head unit."
             : why === -5 ? "The " + what + " function stopped, because your iPhone did not send a picture. Turn it on again."
             : why === -6 ? "An older version of the app is in the memory. Restart your head unit."
             : why === -7 ? "CarPlay in your car stopped. Restart your head unit."
             : why === -9 ? "The app could not show your iPhone on the driver display. The map of your car is there again. Turn on the function again."
             : why === -10 ? "The app did not find the map of your car on the driver display. Make it visible. Then try again."
             : why === -11 ? "The app cannot use the driver display now. The map of your car is there again. Turn on the function again. If you see this text again, restart your head unit."
             : why === -12 ? "The app cannot show the map of your car again. Restart your head unit."
             : why === -13 ? "The picture from your iPhone stopped after a change of the size. The app opened CarPlay again. Turn on the size button again." : ""
    }
    property string reconnect: car === 2 ? "Disconnect your iPhone. Then connect it again. CarPlay opens automatically." : "Connect your iPhone now. CarPlay opens automatically."
    property bool damaged: false                  // the car's CarPlay program had settings that were no settings any more: see resize.c
    property string mapSays: mapping === 1 ? reconnect + " Then look at the driver display. To change it, tap the Nordlys icon in CarPlay. If there is no icon, push the home button."
                           : mapping === 2 ? "The driver display waits for your iPhone."
                           : mapping === 3 ? "Your iPhone sent " + mapPictures + " pictures. The app prepares the driver display."
                           : mapping === 4 ? "Your iPhone is on the driver display." + (!quick ? (mapRate < 60 ? "" : chips ? " Extra ones are paused." : " The video chip does not draw it, so there are no extra ones.") : mapMade > 0 ? " " + mapMade + " of " + mapNow + " pictures a second are extra ones." : ownSays !== "" ? " " + ownSays + "." : "")
                           : mapping === 5 ? "The map of your car is on the driver display again."
                           : mapping === 6 && refused === 1 ? "The connection stopped each time that the app asked for the map. Some wireless adapters cannot send it. CarPlay works without it. For the driver map, use a cable."
                           : mapping === 6 ? "Your iPhone did not send a picture for the driver display. Open Maps in CarPlay." + (largeMap ? " Set Directions and text to Normal." : "") + " Then turn on Driver map again." : ended(mapping)
    property string sizeSays: resizing === 1 ? reconnect + " Then tap the button with two arrows in CarPlay. It makes CarPlay smaller or larger."
                            : resizing === 5 ? "Your iPhone did not accept the other size."
                            : resizing === 6 ? "Your iPhone did not answer. Disconnect your iPhone. Then connect it again."
                            : resizing === 7 ? "The size button is off." : resizing > 1 ? "Your iPhone is ready. Open CarPlay. Then tap the button with two arrows." : ended(resizing)
    property string about: "Nordlys shows Maps from your iPhone on the driver display (DIM). Use it only when you are parked."
    property string says: damaged ? "Restart your head unit before you use CarPlay again. This corrects a problem in its memory."
                        : chip === -8 ? "The app stopped during a video test. Restart your head unit before you use CarPlay again."
                        : last === 2 && sizeSays !== "" ? sizeSays
                        : (tapped || keepMap) && mapSays !== "" ? mapSays : dim === -7 ? ended(-12) : about
    signal fullScreenAsked()
    signal command(int what, int value)           // 1: the full size, from the iPhone's next connection on; 2: show CarPlay, 1 for a tap, 2 without one, 0 ends it; 3: a finger comes down on it; 4: its last picture stays; 11: the iPhone's map between the gauges, 1 on, 0 off; 14: the scale of the map from the iPhone, 1 larger, 0 smaller; 15 to 18: view, arrival, compass, largeMap; 19: the label over CarPlay is there (1) or gone (0); 20: the dock's place, 0 the iPhone's, 1 at the bottom, 2 at the driver's side. The numbers in between are tests that this page no longer has (view/shell.cpp)
    // The car leaves full view for a phone call, and nothing brought the page back after it (in the car, 29 December 2026). Now it comes back by itself, with CarPlay, if CarPlay was in use when the call took the screen.
    // The unit may take the place away a moment before the call is known
    property int call: 0                          // 1: a phone call goes on
    property bool comeBack: false
    // Three ways in which it goes, all of them told of by drivers (30 December 2026: "after a call I have to open CarPlay by hand"): the unit takes the place away; or full view stays, and the iPhone gives the screen to the car, which ends
    // CarPlay here (carplay.c, "the phone has given the screen back"), a moment before or after the call is known; or the unit needs longer than some seconds after the call before it gives full view. So what counts is that
    // CarPlay was in use LATELY, and after the call both are seen to, until CarPlay is there
    property bool lately: live > 0 || back || asked || used.running
    Timer { id: justLeft; objectName: "justLeft"; interval: 8000 }
    Timer { id: used; objectName: "used"; interval: 8000 }
    Timer { id: returns; objectName: "returns"; interval: 1500; property int tried: 0; property int opened: 0
        onTriggered: {
            if (!plane.comeBack || plane.call === 1) return
            if (plane.full && plane.live === 2) { plane.comeBack = false; return }      // it is there
            if (plane.hold === 1) { restart(); return }                    // the camera
            if (tried++ >= 10) { plane.comeBack = false; return }          // the unit does not want it
            if (!plane.full) plane.fullScreenAsked()
            else if (plane.car === 1) { plane.asked = true; plane.command(2, 2) }      // the iPhone has gone with the call: with its next connection
            else if (plane.car === 2 && plane.live < 1 && opened < 3) { opened++; plane.command(2, 1) }      // as after a tap on Open CarPlay
            restart()
        }
    }
    onCallChanged: {
        if (call === 1) { if (lately || justLeft.running) comeBack = true; returns.stop() }
        else if (comeBack) { returns.tried = returns.opened = 0; returns.restart() }
    }
    property bool large: size === 1 || size === 2 // what is wanted
    property bool leftAlone: hold === 2 && !large      // carplay.c has left the size alone, until a tap says that it may be tried again
    property bool full: layoutState === 4
    property bool showing: place && live === 2
    property bool back: false                     // the picture was there and is asked for again, as after the reversing camera: the last one stays until then. If there is none, the screen is plain
    onBackChanged: command(4, back ? 1 : 0)
    property int liveBefore: 0
    onLiveChanged: { if (liveBefore > 0 && live < 1 && !leaving) used.restart(); back = full && live === 1 && (back || liveBefore === 2); liveBefore = live; if (live > 0) leaving = false; if (live === 2) asked = false; leave() }

    // The app has just been opened: full view comes by itself, as the keys are there. Only once: after the key for the home screen the app stays there.
    property bool fresh: true                     // it has not been in full view since it was opened
    property bool opening: false
    onLayoutStateChanged: {
        if (layoutState === 3) { if (fresh && !opening) { opening = true; patience.restart(); straight() }; return }
        opening = false
        if (layoutState === 2 && !comeBack && !justLeft.running) fresh = true; else if (layoutState === 4) fresh = false
    }
    onHoldChanged: straight()
    function mayGo() { return opening && layoutState === 3 && car !== 0 && hold !== 1 }
    function straight() { if (mayGo()) goFull.restart() }
    Timer { id: goFull; interval: 1000; onTriggered: if (plane.mayGo()) { plane.opening = false; plane.fullScreenAsked() } }      // the unit is still moving the tile
    Timer { id: patience; objectName: "patience"; interval: 120000; onTriggered: plane.opening = false }      // much later it does not take the screen

    // CarPlay: only by a tap, or for the map. If no iPhone is connected then, it opens with the next one: for the map that is the one which has been told of it
    property bool asked: false                    // by a tap, and its picture has not been there yet
    function next() { if (full && car === 1 && (mapOn || sizeOn || tileOn || pinch || asked)) command(2, 2) }
    onMapOnChanged: { over = full && !mapOn && !keepMap; if (mapOn) next(); else leave() }
    // Not while CarPlay is on its way: after the camera, or when it has only just been asked for. Closed halfway, the iPhone's stream begins after that, and what the car itself shows of it was a black part of the screen (in the car,
    // 28 December 2026). So its picture comes first, for a moment, and then it is closed as always; if none comes, it is closed all the same
    function leave() {
        if (!over || !full || asked) return
        if (live === 1 || live === 3) { if (!back && !halfway.running) halfway.start(); return }
        close()
    }
    property bool leaving: false                  // CarPlay is closed by the page itself: that is not a call
    function close() { halfway.stop(); over = false; leaving = true; used.stop(); command(2, 0) }
    Timer { id: halfway; objectName: "halfway"; interval: 10000; onTriggered: if (plane.over && plane.full && !plane.asked && !plane.back) plane.close() }
    onFullChanged: {
        settings = why_ = false
        if (full) {
            justLeft.stop()
            if (comeBack && call !== 1) { if (car === 2 && live < 1) { returns.opened = 1; command(2, 1) } returns.restart(); return }      // as after a tap on Open CarPlay; returns looks whether it comes
            next(); return
        }
    }
    onPlaceChanged: {
        if (place) return
        if (lately) { if (call === 1) comeBack = true; else justLeft.restart() }
        back = false; asked = false; close()
    }
    onCarChanged: { next(); straight() }

    property string why: live === -1 ? "Nordlys cannot find CarPlay in your car. Tap Try again." : live === -2 ? "CarPlay in your car did not answer. Tap Try again."
                       : live === -3 ? "Your iPhone did not send a picture. Tap Try again." : live === -4 ? "Your car cannot show the picture now. Tap Try again. If this does not help, restart your head unit." : ""
    property string stands: {
        if (car === -3) return "Nordlys is taking over CarPlay. This can take a few seconds."
        if (car === -2) return "Nordlys does not operate with the CarPlay version in your car. It made no changes."
        if (car === -1) return "Nordlys cannot connect to CarPlay in your car. It made no changes."
        if (live === 3) return "Your iPhone connects again to get full view. This can take 30 seconds."
        if (live === -5) return "Your iPhone did not send a picture. Disconnect your iPhone. Then connect it again."
        if (full && live === 0 && car > 0 && leftAlone) return "Your head unit stopped soon after the last start. To try full view again, tap Open CarPlay."
        if (full && live === 1) return "Nordlys waits for the picture from your iPhone."
        if (car === 0) return "Nordlys looks for CarPlay in your car."
        if (car === 1) return full && mapOn ? "Your iPhone is not connected." : "Connect your iPhone."
        return full && live < 0 ? why : "Your iPhone is connected."
    }

    Rectangle {
        id: box
        objectName: "box"
        visible: plane.safeWidth > 0
        x: plane.safeX; y: plane.freeY
        width: plane.safeWidth; height: plane.safeY + plane.safeHeight - plane.freeY
        clip: true
        color: plane.showing && plane.planeMode && !plane.fitting ? "transparent" : plane.c.surface
        Image { objectName: "fits"; visible: plane.fitting; anchors.centerIn: parent; width: 104; height: width; source: "axe.png"; smooth: true }

        // After a minute without a picture the page below says how things stand, for as long as the camera or a call has the screen. Without them carplay.c gives up earlier.
        // CarPlay stays asked for: ended here, the car would open its own page after the camera or the call, see lent_end()
        Timer { id: late; objectName: "late"; interval: 60000; running: plane.back; onTriggered: plane.back = false }

        Item {
            objectName: "page"
            anchors.fill: parent
            visible: !plane.showing && !plane.back
            Image { objectName: "nightSky"; anchors.fill: parent; source: plane.c.sky; fillMode: Image.PreserveAspectCrop; smooth: true }      // it does not move: the processor is for the map

            // ---- the main page ----
            Item {
                id: mainPage
                objectName: "main"
                anchors.fill: parent
                visible: !plane.inSettings
                Image { x: 32; y: 18; width: 64; height: width; source: "axe.png"; smooth: true }
                Words {
                    objectName: "heading"
                    x: 112; y: 30
                    text: "Nordlys"; color: plane.c.text; font.pixelSize: 34; strong: true
                }
                Key {
                    objectName: "settings"
                    visible: plane.full && plane.car > 0
                    anchors.right: parent.right; anchors.rightMargin: 36; y: 18
                    width: 160; height: 64; size: 28
                    label: "Settings"; onTapped: plane.settings = true
                }
                Item {                            // how it stands, in one line; a tap says more
                    id: card
                    objectName: "status"
                    x: 36; y: 98; width: parent.width - 72; height: standsText.height + 20
                    Rectangle { objectName: "dot"; x: 4; y: 18; width: 18; height: width; radius: 9; color: plane.level === 2 ? plane.c.good : plane.level === 1 ? plane.c.warn : plane.c.bad }
                    Words {
                        id: standsText
                        objectName: "stands"
                        x: 38; y: 8; width: parent.width - 46
                        text: plane.stands; color: plane.c.text; font.pixelSize: 28; wrapMode: Text.WordWrap
                    }
                    MouseArea { anchors.fill: parent; onClicked: plane.why_ = !plane.why_ }
                }
                Key {
                    objectName: "open"
                    visible: !plane.full
                    x: 36; width: parent.width - 72
                    anchors.bottom: parent.bottom; anchors.bottomMargin: 36
                    label: "Open full view"; strong: true; onTapped: plane.fullScreenAsked()
                }
                Words {
                    objectName: "says"
                    visible: plane.full && (!plane.idle || plane.why_ || !plane.opened)      // what it is for, until CarPlay was open once
                    x: 74; y: card.y + card.height + 2; width: parent.width - 110
                    text: plane.says; color: plane.c.text2; font.pixelSize: 24; wrapMode: Text.WordWrap
                }
                Column {
                    visible: plane.full
                    x: 36; width: parent.width - 72; spacing: 16
                    anchors.bottom: parent.bottom; anchors.bottomMargin: 30
                    Key {
                        objectName: "carplay"
                        visible: plane.car > 0 && plane.resizing !== 1 && (plane.mapping !== 1 || plane.keepMap === 1) && (plane.live === 1 || (plane.live !== 3 && (plane.car === 2 || plane.leftAlone)))      // else there is nothing that a tap could do
                        width: parent.width; height: 124; strong: plane.live !== 1; size: 40
                        label: plane.live === 1 ? "Stop" : plane.live < 0 ? "Try again" : plane.opened && plane.car === 2 ? "Back to CarPlay" : "Open CarPlay"
                        onTapped: {
                            plane.asked = plane.live !== 1
                            if (!plane.asked) { plane.comeBack = false; plane.leaving = true; plane.command(2, 0); return }
                            if (!plane.large) plane.command(1, 1)
                            plane.command(2, 1)
                        }
                    }
                    Rectangle {                   // in its place: nothing can be tapped before there is an iPhone
                        objectName: "plug"
                        visible: plane.car === 1 && plane.live < 1 && !plane.leftAlone && plane.mapping !== 1 && plane.resizing !== 1
                        width: parent.width; height: 124; radius: 18; color: "transparent"; border.width: 2; border.color: plane.c.edge
                        Words { anchors.centerIn: parent; text: "Waiting for iPhone"; color: plane.c.text2; font.pixelSize: 34 }
                    }
                    Row {
                        width: parent.width; height: 150; spacing: 16
                        visible: plane.car > 0 && (plane.mapOn || plane.sizeOn || plane.live < 1)
                        Tile {                    // in the place of the driver map, which is not possible together with the size button
                            objectName: "fills"
                            visible: plane.sizeOn && plane.car > 0
                            width: (parent.width - parent.spacing) / 2; height: parent.height; sign: "fill"
                            title: "Space below"; sub: "Nordlys, or black"; on: plane.fills === 1
                            onTapped: plane.command(24, plane.fills ? 0 : 1)
                            onHeld: plane.lead(1)
                        }
                        Tile {
                            objectName: "mapTest"
                            visible: plane.car > 0 && !plane.sizeOn && (plane.mapOn || plane.live < 1)
                            width: (parent.width - parent.spacing) / 2; height: parent.height; sign: "map"
                            title: "Driver map"; on: plane.mapOn
                            sub: plane.mapping === 4 ? (plane.mapNow > 0 ? "Now " + plane.mapNow + " a second" : "Between the gauges") : plane.mapOn ? "Waits for your iPhone" : "Between the gauges"
                            onTapped: { plane.tapped = true; plane.last = 1; plane.command(11, plane.mapOn ? 0 : 1) }
                            onHeld: plane.lead(0)
                        }
                        Tile {
                            objectName: "sizeButton"
                            visible: plane.car > 0 && (plane.sizeOn || plane.live < 1)
                            width: (parent.width - parent.spacing) / 2; height: parent.height; sign: "size"
                            title: "Size button"; on: plane.sizeOn; enabled: !plane.mapOn && (plane.sizeOn || plane.high !== 1)
                            sub: plane.mapOn ? "Turn map off first" : plane.high === 1 && !plane.sizeOn ? "Not in high resolution" : "Smaller or larger"
                            onTapped: { plane.last = 2; plane.command(6, plane.sizeOn ? 0 : 2) }
                            onHeld: plane.lead(1)
                        }
                    }
                    Row {
                        width: parent.width; height: 150; spacing: 16
                        visible: plane.car > 0
                        Tile {
                            objectName: "songTile"
                            width: (parent.width - parent.spacing) / 2; height: parent.height; sign: "song"
                            title: "Song line"; sub: "Below the driver map"; on: plane.player
                            onTapped: plane.sing()
                            onHeld: plane.lead(0)
                        }
                        Tile {
                            objectName: "nightTile"
                            width: (parent.width - parent.spacing) / 2; height: parent.height; sign: "night"
                            title: "Light or dark"; sub: "Map and CarPlay"; on: plane.night > 0; value: plane.night === 0 ? "Auto" : plane.night === 1 ? "Light" : "Dark"
                            onTapped: plane.turnNight()
                            onHeld: plane.lead(2)
                        }
                    }
                    Row {                         // the map between the gauges cannot be touched, and the iPhone has no keys for this
                        objectName: "optionKeys"
                        visible: plane.mapping === 4
                        width: parent.width; spacing: 16
                        Key { objectName: "zoomIn"; width: (parent.width - parent.spacing) / 2; height: 76; size: 28; label: "Zoom in"; onTapped: plane.command(14, 1) }
                        Key { objectName: "zoomOut"; width: (parent.width - parent.spacing) / 2; height: 76; size: 28; label: "Zoom out"; onTapped: plane.command(14, 0) }
                    }
                }
            }

            // ---- the settings: four short lists ----
            Rectangle {
                objectName: "reportPage"
                anchors.fill: parent; visible: plane.inSettings && plane.reporting; color: plane.c.surface
                MouseArea { anchors.fill: parent }
                Key { objectName: "reportBack"; x: 24; y: 18; width: 130; height: 64; size: 28; label: "Back"; onTapped: plane.reporting = false }
                Key {                             // the map that is there goes up and down for 8 seconds: what the display takes, also in a parked car. Its result is in the report then
                    objectName: "test60"
                    x: 170; y: 18; width: parent.width - 194; height: 64; size: 26; enabled: plane.tested !== -1 && plane.tested !== -5
                    label: plane.tested === -5 ? "Open CarPlay to begin" : plane.tested === -1 ? "Look at your driver map" : plane.tested > 0 ? "Your display: " + plane.tested + " a second" : plane.tested === -2 ? "No map by the video chips. Try again"
                        : plane.tested === -3 ? "Choose Smoothest first" : plane.tested === -4 ? "It failed. Take a photo" : "Test 60 pictures a second"
                    onTapped: {                   // the chips draw the map only while CarPlay is on the screen: so back to it, and the result is on the driver display
                        plane.command(44, 1)
                        if (plane.mapRate < 60 || plane.car !== 2) return
                        plane.reporting = false; plane.settings = false; plane.asked = true
                        if (!plane.large) plane.command(1, 1)
                        plane.command(2, 1)
                    }
                }
                Item {
                    x: 24; y: 94; width: parent.width - 48; height: parent.height - 104; clip: true
                    Words { objectName: "reportText"; width: parent.width; wrapMode: Text.WrapAnywhere; textFormat: Text.PlainText; maximumLineCount: Math.floor(parent.height / Math.max(1, lineHigh)); property real lineHigh: 24; text: plane.report; color: plane.c.text; font.pixelSize: 17 }
                }
            }
            Rectangle {                           // the owner's own sound
                objectName: "eqPage"
                anchors.fill: parent; visible: plane.inSettings && plane.tuning; color: plane.c.surface
                MouseArea { anchors.fill: parent }
                Key { objectName: "eqBack"; x: 36; y: 18; width: 130; height: 64; size: 28; label: "Back"; onTapped: plane.tuning = false }
                Words { x: 184; y: 34; text: "My EQ"; color: plane.c.text; font.pixelSize: 26; strong: true }
                Key { objectName: "eqFlat"; x: parent.width - 36 - width; y: 18; width: 170; height: 64; size: 24; label: "All to 0"; onTapped: { for (var b = 0; b < 5; b++) plane.eqTo(b, 0) } }
                Column {
                    x: 36; y: 116; width: parent.width - 72; spacing: 12
                    Repeater {
                        model: [["Bass", "80 Hz"], ["Low mids", "250 Hz"], ["Mids", "1 kHz"], ["Presence", "3.5 kHz"], ["Highs", "9 kHz"]]
                        Item {
                            id: band
                            property int db: plane.eqIs(index)
                            property string label: modelData[0] + ": " + (db > 0 ? "+" : "") + db + " dB"
                            objectName: "eq" + index
                            width: parent.width; height: 104
                            Words { y: 18; text: modelData[0]; color: plane.c.text; font.pixelSize: 28 }
                            Words { y: 56; text: modelData[1]; color: plane.c.text2; font.pixelSize: 20 }
                            Key { objectName: "eqLess" + index; x: 150; anchors.verticalCenter: parent.verticalCenter; width: 84; height: 76; size: 40; label: "\u2013"; enabled: band.db > -6; onTapped: plane.eqTo(index, band.db - 1) }
                            Item {                // from the middle: up to the right, down to the left
                                id: scale
                                x: 254; width: parent.width - 254 - 104; height: parent.height
                                Words { anchors.horizontalCenter: parent.horizontalCenter; y: 12; text: (band.db > 0 ? "+" : band.db < 0 ? "\u2013" : "") + Math.abs(band.db) + " dB"; color: band.db ? plane.c.good : plane.c.text2; font.pixelSize: 26; strong: true }
                                Rectangle { y: 62; width: parent.width; height: 10; radius: 5; color: plane.c.line }
                                Rectangle { y: 62; height: 10; radius: 5; color: plane.c.primary; x: parent.width / 2 + Math.min(0, band.db) * parent.width / 12; width: Math.abs(band.db) * parent.width / 12 }
                                Rectangle { y: 56; x: parent.width / 2 - 1; width: 3; height: 22; color: plane.c.text2 }
                            }
                            Key { objectName: "eqMore" + index; x: parent.width - width; anchors.verticalCenter: parent.verticalCenter; width: 84; height: 76; size: 40; label: "+"; enabled: band.db < 6; onTapped: plane.eqTo(index, band.db + 1) }
                        }
                    }
                    Words { objectName: "eqSays"; width: parent.width; wrapMode: Text.WordWrap; color: plane.c.text2; font.pixelSize: 22; text: "You hear it about a second after a tap. Small steps sound best. It stays that way." }
                }
            }
            Rectangle {                           // the driver display's line and all that can be chosen for it
                objectName: "linePage"
                anchors.fill: parent; visible: plane.inSettings && plane.lining; color: plane.c.surface
                MouseArea { anchors.fill: parent }
                Key { objectName: "lineBack"; x: 36; y: 18; width: 130; height: 64; size: 28; label: "Back"; onTapped: plane.lining = false }
                Words { x: 184; y: 34; text: "Driver display"; color: plane.c.text; font.pixelSize: 26; strong: true }
                Choice {
                    id: lineParts
                    objectName: "lineParts"; x: parent.width - 36 - width; y: 18; width: 330; height: 64; size: 24
                    words: ["Song", "Car", "Extras"]; names: ["partSong", "partCar", "partExtras"]
                    onChosen: at = which
                }
                Column {
                    x: 36; y: 100; width: parent.width - 72
                    Preview { objectName: "linePreview"; width: parent.width; height: 136 }
                    Item { width: 1; height: 10 }
                    Choice {                      // CarPlay's own picture is the way to Waze and Google Maps between the gauges
                        objectName: "mirrors"; visible: lineParts.at === 0
                        width: parent.width; height: 60; size: 22
                        words: ["Apple Maps", "CarPlay top", "Middle", "Bottom"]; names: ["mirror0", "mirror1", "mirror2", "mirror3"]; at: plane.mirror
                        onChosen: { plane.mirror = which; plane.command(52, which) }
                    }
                    Item { width: 1; height: 10; visible: lineParts.at === 0 }
                    Choice {
                        objectName: "designs"; visible: lineParts.at === 0
                        width: parent.width; height: 60; size: 24
                        words: ["Line", "Pill", "Card"]; names: ["design0", "design1", "design2"]; at: plane.design
                        onChosen: { plane.design = which; plane.command(67, which); if (!plane.player) plane.sing() }      // who chooses how it looks wants to see it
                    }
                    Item { width: 1; height: 10; visible: lineParts.at === 0 }
                    Choice {
                        objectName: "lineStyles"; visible: lineParts.at === 0
                        width: parent.width; height: 60; size: 24
                        words: ["Dark", "Light", "Color"]; names: ["line0", "line1", "line2"]; at: plane.lineStyle
                        onChosen: { plane.lineStyle = which; plane.command(49, which) }
                    }
                    Item { width: 1; height: 6 }
                    Option { objectName: "songLine"; visible: lineParts.at === 0; width: parent.width; height: 74; title: "Song line"; sub: "It needs the driver map, and CarPlay"; on: plane.player; onTapped: plane.sing() }
                    Option { objectName: "brief"; visible: lineParts.at === 0; width: parent.width; height: 78; title: "Only when it changes"; sub: "The song goes after 10 seconds"; on: plane.brief; enabled: plane.player; onTapped: { plane.brief = !plane.brief; plane.command(50, plane.brief ? 1 : 0) } }
                    Option { objectName: "bar"; visible: lineParts.at === 0; width: parent.width; height: 78; title: "Progress bar"; sub: "For songs you have played before"; on: plane.bar; enabled: plane.player; onTapped: { plane.bar = !plane.bar; plane.command(45, plane.bar ? 1 : 0) } }
                    Option { objectName: "upNext"; visible: lineParts.at === 0; width: parent.width; height: 78; title: "Up next"; sub: "In the last 10 seconds"; on: plane.upNext; enabled: plane.player; onTapped: { plane.upNext = !plane.upNext; plane.command(46, plane.upNext ? 1 : 0) } }
                    Option { objectName: "covers"; visible: lineParts.at === 0; width: parent.width; height: 74; title: "Album art"; lastOne: true; on: plane.covers; enabled: plane.player; onTapped: { plane.covers = !plane.covers; plane.command(74, plane.covers ? 1 : 0) } }
                    Option { objectName: "pops"; visible: lineParts.at === 2; width: parent.width; height: 63; title: "New song pop-up"; on: plane.pops; enabled: plane.player; onTapped: { plane.pops = !plane.pops; plane.command(43, plane.pops ? 1 : 0) } }
                    Option { objectName: "calls"; visible: lineParts.at === 2; width: parent.width; height: 63; title: "Who is calling"; on: plane.calls; onTapped: { plane.calls = !plane.calls; plane.command(42, plane.calls ? 1 : 0) } }
                    Option { objectName: "gauge"; visible: lineParts.at === 2; width: parent.width; height: 63; title: "Map speed gauge"; sub: "Pictures a second, live"; on: plane.gauge; onTapped: { plane.gauge = !plane.gauge; plane.command(47, plane.gauge ? 1 : 0) } }
                    Option { objectName: "breaks"; visible: lineParts.at === 2; width: parent.width; height: 63; title: "Break reminder"; sub: "After each 2 hours"; on: plane.breaks; onTapped: { plane.breaks = !plane.breaks; plane.command(48, plane.breaks ? 1 : 0) } }
                    Option { objectName: "trip"; visible: lineParts.at === 1; width: parent.width; height: 72; title: "Range and fuel use"; sub: "Range 312 mi    24.5 mpg"; on: plane.trip; onTapped: { plane.trip = !plane.trip; plane.command(54, plane.trip ? 1 : 0); plane.withMusic(plane.trip) } }
                    Option { objectName: "trips"; visible: lineParts.at === 1; width: parent.width; height: 72; title: "This trip"; sub: "Time, distance, average speed"; on: plane.trips; onTapped: { plane.trips = !plane.trips; plane.command(56, plane.trips ? 1 : 0); plane.withMusic(plane.trips) } }
                    Option { objectName: "road"; visible: lineParts.at === 1; width: parent.width; height: 72; title: "Road"; sub: "Compass, height, uphill or downhill"; on: plane.road; onTapped: { plane.road = !plane.road; plane.command(57, plane.road ? 1 : 0); plane.withMusic(plane.road) } }
                    Option { objectName: "force"; visible: lineParts.at === 1; width: parent.width; height: 72; title: "G-force"; sub: "In turns, braking and speeding up"; on: plane.force; onTapped: { plane.force = !plane.force; plane.command(58, plane.force ? 1 : 0); plane.withMusic(plane.force) } }
                    Option { objectName: "tires"; visible: lineParts.at === 1; width: parent.width; height: 72; title: "Tire pressure"; sub: "All four, if your car has the sensors"; on: plane.tires; onTapped: { plane.tires = !plane.tires; plane.command(59, plane.tires ? 1 : 0); plane.withMusic(plane.tires) } }
                    Option { objectName: "mix"; visible: lineParts.at === 1; width: parent.width; height: 72; title: "Also while music plays"; sub: "For 7 seconds, every 20 seconds"; on: plane.mix; onTapped: { plane.mix = !plane.mix; plane.command(62, plane.mix ? 1 : 0) } }
                    Option { objectName: "warns"; visible: lineParts.at === 1; width: parent.width; height: 72; title: "Warnings"; sub: "Open door, low tire, low fuel"; on: plane.warns; onTapped: { plane.warns = !plane.warns; plane.command(60, plane.warns ? 1 : 0) } }
                    Option {
                        objectName: "fastAt"; visible: lineParts.at === 1; width: parent.width; height: 72; title: "Speed alert"; sub: "By GPS. Your own limit, not the road's"; lastOne: true
                        value: plane.fastAt === 0 ? "Off" : (60 + 5 * plane.fastAt) + " mph, " + (90 + 10 * plane.fastAt) + " km/h"
                        onTapped: { plane.fastAt = (plane.fastAt + 1) % 9; plane.command(61, plane.fastAt) }
                    }
                    Option { objectName: "hello"; visible: lineParts.at === 2; width: parent.width; height: 63; title: "Greeting"; sub: "Good morning, and your range"; on: plane.hello; onTapped: { plane.hello = !plane.hello; plane.command(66, plane.hello ? 1 : 0) } }
                    Option { objectName: "lineTop"; visible: lineParts.at === 2; width: parent.width; height: 63; title: "Player above the map"; sub: "Else it is below the map"; on: plane.lineTop; onTapped: { plane.lineTop = !plane.lineTop; plane.command(63, plane.lineTop ? 1 : 0) } }
                    Option { objectName: "lineDims"; visible: lineParts.at === 2; width: parent.width; height: 63; title: "Darker at night"; sub: "From 7 PM to 7 AM"; on: plane.lineDims; onTapped: { plane.lineDims = !plane.lineDims; plane.command(64, plane.lineDims ? 1 : 0) } }
                    Option { objectName: "songColor"; visible: lineParts.at === 2; width: parent.width; height: 63; title: "Color by song"; sub: "Each song has its own"; on: plane.songColor; lastOne: true; onTapped: { plane.songColor = !plane.songColor; plane.command(65, plane.songColor ? 1 : 0) } }
                    Item { width: 1; height: 16 }
                    Key { objectName: "forget"; visible: lineParts.at === 2; property bool done: false; width: parent.width; height: 60; size: 24; label: done ? "Forgotten" : "Forget the songs it has learned"; onTapped: { done = true; plane.command(51, 1) } }
                }
            }
            Item {
                objectName: "settingsPage"
                anchors.fill: parent
                visible: plane.inSettings && !plane.reporting && !plane.lining && !plane.tuning
                Rectangle { anchors.fill: parent; color: plane.c.surface }      // calm: the lights are for the main page
                Key { objectName: "back"; x: 36; y: 18; width: 130; height: 64; size: 28; label: "Back"; onTapped: plane.settings = false }
                Words { x: 190; y: 30; text: "Settings"; color: plane.c.text; font.pixelSize: 34; strong: true }
                Key {                             // each choice is kept at once. This writes all of them again, reads them back, and says so
                    objectName: "save"
                    x: parent.width - 36 - width; y: 18; width: 220; height: 64; size: 26
                    label: plane.saved === 1 ? "Saved" : plane.saved === -1 ? "Not saved" : "Save settings"
                    onTapped: { plane.saved = 0; plane.command(55, 1); savedFor.restart() }
                    Timer { id: savedFor; interval: 3000; onTriggered: plane.saved = 0 }
                }
                Choice {
                    objectName: "tabs"
                    x: 36; y: 98; width: parent.width - 72; height: 64; size: 26
                    words: ["Map", "CarPlay", "Sound", "Look", "Car"]; names: ["tabMap", "tabCarPlay", "tabSound", "tabLook", "tabCar"]; at: [0, 1, 3, 4, 2][plane.tab]             // the Sound came last, so it has the last number
                    onChosen: plane.tab = [0, 1, 4, 2, 3][which]
                }
                Column {                          // the driver map
                    objectName: "tabPage0"
                    visible: plane.tab === 0
                    x: 36; y: 176; width: parent.width - 72
                    Preview { objectName: "preview"; width: parent.width; height: 136 }
                    Item { width: 1; height: 6 }
                    Option {
                        objectName: "mapKeep"
                        width: parent.width; height: 66; title: "Keep driver map on"; sub: "Starts with Nordlys, comes back by itself"; on: plane.keepMap === 1; enabled: plane.calm
                        onTapped: { plane.tapped = true; plane.last = 1; plane.command(21, plane.keepMap ? 0 : 1) }
                    }
                    Item {                        // pictures a second, view/rate.h. It goes down by itself if the unit cannot keep up: so the first one stands for 15, 20 and 25
                        objectName: "speed"
                        width: parent.width; height: 66; enabled: plane.calm; opacity: enabled ? 1 : 0.45
                        Rectangle { width: parent.width; height: 1; anchors.bottom: parent.bottom; color: plane.c.edge; opacity: 0.7 }
                        Column {
                            x: 8; anchors.verticalCenter: parent.verticalCenter
                            Words { text: "Map speed"; color: plane.c.text; font.pixelSize: 28 }
                            Words { objectName: "speedSays"; text: plane.mapRate >= 60 ? "30 and extra ones" : "Up to " + plane.mapRate + " a second"; color: plane.c.text2; font.pixelSize: 20 }
                        }
                        Choice {
                            objectName: "speeds"
                            anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; width: 440; height: 50; size: 22
                            words: ["Smooth", "Smoother", "Smoothest"]; names: ["rate25", "rate30", "rate60"]; at: plane.mapRate >= 60 ? 2 : plane.mapRate >= 30 ? 1 : 0
                            onChosen: plane.command(23, which === 2 ? 60 : which === 1 ? 30 : 25)
                        }
                    }
                    Option {                      // these four count at once
                        objectName: "view"
                        width: parent.width; height: 54; title: "Driver map shows"; value: plane.view === 0 ? "Map and turn" : plane.view === 1 ? "Map only" : "Turn only"
                        onTapped: { plane.view = (plane.view + 1) % 3; plane.command(15, plane.view) }
                    }
                    Option {
                        objectName: "cardAt"
                        width: parent.width; height: 54; title: "Turn and arrival"; value: ["Automatic", "Top", "Left", "Right"][plane.cardAt]
                        onTapped: { plane.cardAt = (plane.cardAt + 1) % 4; plane.command(36, plane.cardAt) }
                    }
                    Option {
                        objectName: "arrival"
                        width: parent.width; height: 54; title: "Arrival time"; on: plane.arrival
                        onTapped: { plane.arrival = !plane.arrival; plane.command(16, plane.arrival ? 1 : 0) }
                    }
                    Option {
                        objectName: "compass"
                        width: parent.width; height: 54; title: "Compass"; on: plane.compass
                        onTapped: { plane.compass = !plane.compass; plane.command(17, plane.compass ? 1 : 0) }
                    }
                    Option {                      // view/player.c. It counts at once; the iPhone hears at its next connection to leave the place free
                        objectName: "player"
                        width: parent.width; height: 54; title: "Song line"; on: plane.player
                        onTapped: plane.sing()
                    }
                    Option {
                        objectName: "largeMap"
                        property var order: [2, 0, 3, 1, 4]
                        width: parent.width; height: 66; title: "Directions and text"; sub: plane.largeMap === 0 ? "Counts from the next connection" : "The map is smoothest in Normal"; value: ["Normal", "Large", "Small", "Medium", "Extra large"][plane.largeMap]; enabled: plane.calm; lastOne: true
                        onTapped: { plane.largeMap = order[(order.indexOf(plane.largeMap) + 1) % order.length]; plane.command(18, plane.largeMap) }
                    }
                }
                Column {                          // CarPlay
                    objectName: "tabPage1"
                    visible: plane.tab === 1
                    x: 36; y: 182; width: parent.width - 72
                    Option {
                        objectName: "high"
                        visible: plane.high >= 0
                        width: parent.width; height: 80; title: "High resolution"; on: plane.high === 1; enabled: plane.calm
                        sub: plane.high === 3 ? "Off: your driver map did not come with it" : plane.high === 2 ? "It did not go well. Tap to try again" : plane.highApart ? "Finer. Your driver map is less smooth with it" : plane.highMiddle ? "A little less fine, so that your driver map fits too" : "Finer, with more room"
                        onTapped: plane.command(32, plane.high === 1 ? 0 : 1)
                    }
                    Option {
                        objectName: "mapFirst"
                        visible: plane.high >= 0
                        width: parent.width; height: 80; title: "Driver map first"; sub: "High resolution gives way if both are too much"; on: plane.mapFirst
                        onTapped: { plane.mapFirst = !plane.mapFirst; plane.command(53, plane.mapFirst ? 1 : 0) }
                    }
                    Option {                      // view/direct.c, which is called Solvind: the solar wind, which makes the northern lights. Mjolnir's name for it is Odinforce
                        objectName: "direct"
                        visible: plane.direct >= 0
                        width: parent.width; height: 80; title: "Smoother CarPlay"; sub: plane.direct === 2 ? "Your car went back to the usual way" : plane.stable && plane.mapRate >= 30 ? "Rests while the map is smoother" : "Up to 60 a second"
                        on: plane.direct === 1; value: plane.direct === 2 ? "Failed" : ""; enabled: plane.calm
                        onTapped: plane.command(22, plane.direct === 1 ? 0 : 1)
                    }
                    Option {
                        objectName: "pinch"
                        width: parent.width; height: 80; title: "Pinch to zoom"; on: plane.pinch; enabled: plane.live < 1
                        sub: plane.pinching < 0 ? "It did not start. Restart your head unit" : "Two fingers in Apple Maps. Needs iOS 26"
                        onTapped: plane.command(25, plane.pinch ? 0 : 1)
                    }
                    Option {
                        objectName: "tile"
                        width: parent.width; height: 80; title: "CarPlay on home screen"; on: plane.tileOn; enabled: plane.tileOn || (plane.calm && plane.high !== 1)
                        sub: plane.mapOn ? "Turn Driver map off first" : plane.sizeOn ? "Turn Size button off first" : plane.high === 1 && !plane.tileOn ? "Turn High resolution off first" : plane.tileOn && plane.resizing < 0 ? "It did not start. Restart your head unit" : "It stays on in the open tile"
                        onTapped: plane.command(26, plane.tileOn ? 0 : 1)
                    }
                    Option {
                        objectName: "dock"
                        width: parent.width; height: 80; title: "CarPlay icon bar"; value: plane.dock === 0 ? "Auto" : plane.dock === 1 ? "Bottom" : "Side"; enabled: plane.calm; lastOne: true
                        onTapped: { plane.dock = (plane.dock + 1) % 3; plane.command(20, plane.dock) }
                    }
                    Item { width: 1; height: 20; visible: readout.visible }
                    Rectangle {                   // how it went the last time that CarPlay was open
                        id: readout
                        objectName: "readout"
                        visible: plane.carBest > 0
                        width: parent.width; height: 92; radius: 16; color: plane.c.card; border.width: 1; border.color: plane.c.edge
                        Column {
                            x: 22; anchors.verticalCenter: parent.verticalCenter
                            Words { objectName: "carRate"; text: "Last time: up to " + plane.carBest + " pictures a second"; color: plane.c.text; font.pixelSize: 26 }
                            Words { objectName: "carSmooth"; text: plane.smoothSays; color: plane.c.text2; font.pixelSize: 20 }
                        }
                    }
                }
                Column {                          // how it looks
                    objectName: "tabPage2"
                    visible: plane.tab === 2
                    x: 36; y: 182; width: parent.width - 72
                    Option {
                        objectName: "night"
                        width: parent.width; height: 80; title: "Map and CarPlay"; sub: plane.night === 0 ? "Light or dark, as your car is" : "While Driver map or Size button is on"
                        value: plane.night === 0 ? "Auto" : plane.night === 1 ? "Light" : "Dark"
                        onTapped: plane.turnNight()
                    }
                    Option {
                        objectName: "menuLight"
                        width: parent.width; height: 80; title: "This menu"; value: plane.menu === 1 ? "Light" : "Dark"
                        onTapped: { plane.menu = plane.menu === 1 ? 0 : 1; plane.command(28, plane.menu) }
                    }
                    Option {
                        objectName: "accent"
                        width: parent.width; height: 80; title: "Theme"; sub: "This app and your driver map's line"; value: T.names[plane.accent]; lastOne: true
                        onTapped: { plane.accent = (plane.accent + 1) % T.names.length; plane.command(29, plane.accent) }
                    }
                    Row {                         // all of them
                        x: 8; spacing: 16
                        Repeater {
                            model: T.names.length
                            Rectangle {
                                objectName: "color" + index
                                width: 56; height: width; radius: 28; color: T.accents[index][0]
                                border.width: plane.accent === index ? 5 : 0; border.color: plane.c.text
                                MouseArea { anchors.fill: parent; onClicked: { plane.accent = index; plane.command(29, index) } }
                            }
                        }
                    }
                    Item { width: 1; height: 26 }
                    Key { objectName: "openLine"; width: parent.width; height: 84; size: 28; label: "Driver display"; onTapped: plane.lining = true }
                }
                Column {                          // the sound of CarPlay's music
                    objectName: "tabPage4"
                    visible: plane.tab === 4
                    x: 36; y: 184; width: parent.width - 72
                    Words { objectName: "toneTitle"; text: "Sound profile"; color: plane.c.text; font.pixelSize: 28 }
                    Item { width: 1; height: 10 }
                    Grid {
                        id: toneKeys
                        objectName: "tones"
                        columns: 4; spacing: 10; width: parent.width
                        Repeater {
                            model: plane.sounds
                            Rectangle {
                                property bool strong: plane.tone === modelData.tone
                                property string label: modelData.name
                                objectName: "tone" + modelData.tone
                                width: (toneKeys.width - 30) / 4; height: 58; radius: 29
                                color: strong ? plane.c.primary : plane.c.card; border.width: 1; border.color: plane.c.edge
                                Words { anchors.centerIn: parent; text: parent.label; strong: parent.strong; color: parent.strong ? plane.c.onPrimary : plane.c.text; font.pixelSize: 24 }
                                MouseArea { anchors.fill: parent; onClicked: plane.soundIs(modelData) }
                            }
                        }
                    }
                    Item { width: 1; height: 10 }
                    Words { objectName: "toneSays"; color: plane.c.text2; font.pixelSize: 20; text: { var is = ""; for (var i = 0; i < plane.sounds.length; i++) if (plane.sounds[i].tone === plane.tone) is = plane.sounds[i].says; return is } }
                    Item { width: 1; height: 14 }
                    Words { objectName: "loudTitle"; text: "Loudness"; color: plane.c.text; font.pixelSize: 28 }
                    Item { width: 1; height: 8 }
                    Choice {
                        objectName: "louds"
                        width: parent.width; height: 60; size: 24
                        words: ["Normal", "Loud", "Louder"]; names: ["loud0", "loud1", "loud2"]; at: plane.loud
                        onChosen: { plane.loud = which; plane.command(73, which) }
                    }
                    Item { width: 1; height: 14 }
                    Words { objectName: "wideTitle"; text: "Width"; color: plane.c.text; font.pixelSize: 28 }
                    Item { width: 1; height: 8 }
                    Choice {
                        objectName: "wides"
                        width: parent.width; height: 60; size: 24
                        words: ["Off", "Wide", "Extra wide"]; names: ["wide0", "wide1", "wide2"]; at: plane.wide
                        onChosen: { plane.wide = which; plane.command(38, which) }
                    }
                    Item { width: 1; height: 8 }
                    Option {
                        objectName: "even"
                        width: parent.width; height: 72; title: "Even volume"; sub: "Brings loud and quiet parts closer"; on: plane.even === 1; lastOne: true
                        onTapped: { plane.even = plane.even ? 0 : 1; plane.command(39, plane.even) }
                    }
                    Item { width: 1; height: 8 }
                    Words {
                        objectName: "soundSays"
                        width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 22; color: plane.sound === 2 ? plane.c.text : plane.c.text2
                        text: plane.sound === -2 ? "This does not work with your head unit's software." : plane.sound === -1 ? "It did not go well, so it is off. Choose something to try again."
                            : plane.sound === 1 ? "Ready. Pause your music, and play it again after 10 seconds." : plane.sound === 2 ? "On. It changes CarPlay's music only, not calls, Siri or directions."
                            : plane.sound === 3 ? "It waits for music. What plays now is left as it is." : "Off. CarPlay's music plays exactly as your iPhone sends it."
                    }
                }
                Column {                          // the car, and the logs
                    objectName: "tabPage3"
                    visible: plane.tab === 3
                    x: 36; y: 182; width: parent.width - 72
                    Option {
                        objectName: "boot"
                        width: parent.width; height: 80; title: "Open with the car"; on: plane.boot === 1; lastOne: true
                        sub: plane.boot === -1 ? "Your car did not take this setting" : plane.boot === 2 ? "It did not go well. Tap to try again" : "About 75 seconds after you start"
                        onTapped: plane.command(31, plane.boot === 1 ? 0 : 1)
                    }
                    Item { width: 1; height: 20 }
                    Row {
                        width: parent.width; spacing: 14
                        Key {                     // for changes that count from the next connection on
                            objectName: "reconnect"
                            property int asked: 0
                            width: (parent.width - 14) / 2; height: 84; size: 28; label: asked ? "Now open CarPlay" : "Reconnect iPhone"; enabled: !asked
                            onTapped: { asked = 1; plane.command(40, 1) }
                            Timer { running: parent.asked === 1; interval: 8000; onTriggered: parent.asked = 0 }
                        }
                        Key {                     // what matters of the log, for a photo
                            objectName: "showReport"
                            width: (parent.width - 14) / 2; height: 84; size: 28; label: "Show report"
                            onTapped: { plane.command(41, 1); plane.reporting = true }
                        }
                    }
                    Item { width: 1; height: 14 }
                    Row {
                        width: parent.width; spacing: 14
                        Key {
                            objectName: "saveLogs"
                            width: (parent.width - 14) / 2; height: 84; size: 28; label: plane.stick === 1 ? "Saving" : "Save logs to USB"; enabled: plane.stick !== 1
                            onTapped: plane.command(30, 1)
                        }
                        Key {
                            objectName: "clearLogs"
                            width: (parent.width - 14) / 2; height: 84; size: 28; label: "Clear old logs"; enabled: plane.logs > 0 && plane.stick !== 1
                            onTapped: plane.command(34, 1)
                        }
                    }
                    Item { width: 1; height: 14 }
                    Words { objectName: "logsSay"; visible: plane.logs >= 0; text: "They take " + Math.floor(plane.logs / 10) + "." + plane.logs % 10 + " MB in your car."; color: plane.c.text2; font.pixelSize: 24 }
                    Words {
                        objectName: "stickSays"
                        width: parent.width; wrapMode: Text.WordWrap; color: plane.c.text2; font.pixelSize: 24
                        text: plane.stick === 2 ? "Your logs are in the folder Nordlys-logs. You can remove the USB stick now." : plane.stick === -1 ? "There is no USB stick. Connect one, wait 5 seconds, and try again."
                            : plane.stick === -2 ? "The logs could not be saved. Make sure that the stick is not full or write-protected." : "The logs contain times and technical data, no pictures and no places."
                    }
                    Item { width: 1; height: 24 }
                    Key {
                        objectName: "wireless"
                        width: parent.width; height: 84; size: 30; label: plane.door === 1 || plane.door === 2 ? "Stop wireless check" : "Wireless check"
                        onTapped: plane.command(35, plane.door === 1 || plane.door === 2 ? 0 : 1)
                    }
                    Item { width: 1; height: 14 }
                    Words {
                        objectName: "doorSays"
                        width: parent.width; wrapMode: Text.WordWrap; color: plane.doorHits > 0 ? plane.c.text : plane.c.text2; font.pixelSize: 24
                        text: plane.door > 0 && plane.doorHits > 0 ? "Your iPhone reached the head unit" + (plane.doorSpeed > 0 ? " at " + Math.floor(plane.doorSpeed / 10) + "." + plane.doorSpeed % 10 + " Mbit/s." : ".") + " Now save your logs."
                            : plane.door === 2 ? "Connect your iPhone to the car's Wi-Fi hotspot. Then open each of these in Safari:" : plane.door === 1 ? "Looking for the car's network"
                            : plane.door === 4 ? "Your iPhone did not reach the head unit. Save your logs." : plane.door === -1 ? "The check could not start. Save your logs."
                            : "Can your iPhone reach the head unit without a cable? Only while parked."
                    }
                    Words { objectName: "doorList"; visible: plane.door === 2 && !plane.doorHits; text: plane.doorList(); color: plane.c.primary; font.pixelSize: 30 }
                }
                Words {
                    objectName: "note"
                    x: 36; width: parent.width - 72
                    anchors.bottom: parent.bottom; anchors.bottomMargin: 12
                    visible: plane.tab < 2
                    horizontalAlignment: Text.AlignHCenter
                    text: plane.mapOn ? "To change the pale ones, turn Driver map off first." : plane.sizeOn ? "To change the pale ones, turn Size button off first." : "After a change, connect your iPhone again."
                    color: plane.c.text2; font.pixelSize: 22
                }
            }
        }

        Words {
            objectName: "again"
            x: 40; width: parent.width - 80
            anchors.bottom: parent.bottom; anchors.bottomMargin: 36
            visible: plane.showing && !plane.sizeOn && plane.large && plane.pictureHeight > 0 && plane.pictureHeight < 600
            color: plane.c.text2; font.pixelSize: 24; wrapMode: Text.WordWrap
            text: "To get full view, disconnect your iPhone. Then connect it again."
        }
        MouseArea { objectName: "touch"; anchors.fill: parent; enabled: plane.showing && !plane.fitting; onPressed: plane.command(3, 1) }

        // Below a small CarPlay. No touch from here goes to the iPhone, and a tap anywhere makes CarPlay large again: so it does not matter if the car shows only black here
        Rectangle {
            objectName: "below"
            visible: plane.strip
            y: plane.smallHeight; width: parent.width; height: parent.height - y
            color: plane.c.surface; clip: true
            Image { width: parent.width; height: plane.height; y: -150; source: plane.c.sky; fillMode: Image.PreserveAspectCrop; smooth: true }
            MouseArea { objectName: "makeLarge"; anchors.fill: parent; onClicked: plane.command(7, 0) }
            Words {
                objectName: "stripSays"
                x: 36; y: 36; width: parent.width - 72; horizontalAlignment: Text.AlignHCenter
                text: "Tap here to make CarPlay large again."
                color: plane.c.text; font.pixelSize: 30; wrapMode: Text.WordWrap
            }
            Row {                                 // only where they can be seen
                visible: plane.fills === 1
                x: 36; width: parent.width - 72; spacing: 16
                anchors.bottom: parent.bottom; anchors.bottomMargin: 36
                Key { objectName: "larger"; width: (parent.width - parent.spacing) / 2; height: 104; label: "Large CarPlay"; strong: true; onTapped: plane.command(7, 0) }
                Key { objectName: "menu"; width: (parent.width - parent.spacing) / 2; height: 104; label: "Nordlys menu"; onTapped: plane.close() }
            }
        }

        // ---- over the iPhone's picture ----
        Rectangle {
            objectName: "testState"
            visible: plane.labelled
            x: 506; y: 12; width: 230; height: 76; radius: 10
            color: plane.c.surface
            Words {
                objectName: "testSays"
                anchors.centerIn: parent
                color: plane.c.text; font.pixelSize: 26; horizontalAlignment: Text.AlignHCenter
                text: plane.mapping === 4 ? "Display: on" : "Display: wait"
            }
        }
    }
}
