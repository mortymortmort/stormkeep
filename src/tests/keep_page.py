"""keep_page.py - what this version adds to the page: the map that begins by itself, its speed, Odinforce, and the settings page. test_page.py runs this at its end."""
place(4); tell(car=1, live=0, size=2, mapping=0, pictureHeight=0, dim=0, planeMode=0, chip=0, damaged=False, keepMap=0, direct=-1, hold=0, mapRate=15); commands.clear(); tap("settings"); did("the settings: nothing is asked for")
label_is = lambda n: part(n).property("label")
free = lambda *names: [(n, part(n).property("free")) for n in names if part(n).property("free") <= 12]      # those whose words come too near to their state
def apart(what, *names): rows = [edge(n) for n in names]; check(what + ": nothing lies over anything else", all(a.bottom() <= b.top() + .5 for a, b in zip(rows, rows[1:])) and rows[-1].bottom() < edge("box").bottom(), rows)


MAP = "mapKeep", "speed", "view", "arrival", "compass", "player", "largeMap"
check("tabs: the map comes first", root.property("tab") == 0 and seen("tabPage0") and not seen("tabPage1")); apart("tab map", "tabs", "preview", *MAP, "note")
tap("tabCar"); check("tabs: a tap leads to another one", seen("tabPage3") and not seen("tabPage0")); tap("back"); tap("settings"); check("tabs: it is there again the next time", seen("tabPage3")); tap("tabMap"); QTest.qWait(200)
check("keep: off at first", label_is("mapKeep") == "Keep driver map on: off")
tap("mapKeep"); did("keep: a tap asks for it", (21, 1)); tell(keepMap=1); check("keep: and it says so", label_is("mapKeep") == "Keep driver map on: on"); commands.clear(); tap("mapKeep"); did("keep: another tap ends it", (21, 0)); tell(keepMap=0); commands.clear()
for name, rate in (("rate25", 25), ("rate30", 30), ("rate60", 60)): commands.clear(); tap(name); did("speed: %d" % rate, (23, rate)); tell(mapRate=rate); check("speed: only that one is marked", [part(n).property("strong") for n in ("rate25", "rate30", "rate60")] == [n == name for n in ("rate25", "rate30", "rate60")]); look("tab map, %d" % rate)
for rate in (15, 20): tell(mapRate=rate); check("speed: %d, to which it went down by itself, is the first one, and said" % rate, part("rate25").property("strong") and str(rate) in part("speedSays").property("text"), part("speedSays").property("text"))
check("speed: the words end before the keys", edge("speedSays").right() + 12 < edge("speeds").left(), (edge("speedSays").right(), edge("speeds").left()))
for what in (0, 1, 2): tell(view=what); look("tab map, view %d" % what); check("map: the words end before the state, %d" % what, not free(*[n for n in MAP if n != "speed"]), free(*[n for n in MAP if n != "speed"]))
tell(view=0, compass=True, player=True); look("tab map, all of it"); tell(largeMap=1, night=1); look("tab map, large and light"); tell(compass=False, player=False, largeMap=0, night=0)
commands.clear(); tap("player"); did("song: a tap", (33, 1)); check("song: on, on both pages", label_is("player") == "Song line: on" and label_is("songTile") == "Song line: on"); tap("player"); did("song: off", (33, 0))
check("fingers: each is at least 50 high", all(edge(n).height() >= 50 for n in MAP + ("speeds", "tabs", "back")), [(n, edge(n).height()) for n in MAP + ("speeds", "tabs", "back")])

CAR = "high", "mapFirst", "direct", "pinch", "tile", "dock"
turn_to("dock"); tell(high=-1, direct=-1); check("no word of what the unit has not", not seen("direct") and not seen("high")); look("tab carplay, little"); tell(direct=0, high=0, carBest=52); look("tab carplay"); apart("tab carplay", "tabs", *CAR, "readout", "note"); tell(carBest=0)
check("solvind: off", label_is("direct") == "Smoother CarPlay: off"); commands.clear(); tap("direct"); did("solvind: a tap asks for it", (22, 1)); tell(direct=1); check("solvind: on", label_is("direct") == "Smoother CarPlay: on"); commands.clear(); tap("direct"); did("solvind: another tap ends it", (22, 0))
tell(direct=2); look("tab carplay, solvind failed"); check("solvind: it did not go well", label_is("direct") == "Smoother CarPlay: Failed" and not free("direct")); commands.clear(); tap("direct"); did("solvind: a tap tries it again", (22, 1)); tell(direct=1, mapRate=60); check("solvind: with the map as well", part("direct").property("sub") == "Up to 60 a second" and not free("direct")); tell(stable=1); check("solvind: rests in the stable version", "Rests" in part("direct").property("sub")); tell(stable=0); tell(mapRate=15)
check("high: off", label_is("high") == "High resolution: off"); commands.clear(); tap("high"); did("high: a tap", (32, 1)); tell(high=1); check("high: on, and the home tile waits for it", label_is("high") == "High resolution: on" and not part("tile").isEnabled() and not free("tile", "high"), free("tile", "high")); commands.clear(); tap("high"); did("high: off", (32, 0))
tell(high=3); check("high: off for the map", "driver map" in part("high").property("sub")); tell(high=1, highApart=1); check("high: on, and the map is less smooth", "less smooth" in part("high").property("sub")); tell(highApart=0, highMiddle=1); check("high: on, in between", "less fine" in part("high").property("sub")); tell(highMiddle=0); tell(high=2); check("high: it has failed", not free("high")); tell(high=0, mapping=2); check("high and the home tile: not while the map is on", not part("high").isEnabled() and not part("tile").isEnabled() and not free("high", "tile")); tell(mapping=0)
commands.clear(); tap("pinch"); did("pinch: a tap", (25, 1)); tell(pinch=True); check("pinch: on", label_is("pinch") == "Pinch to zoom: on"); commands.clear(); tap("pinch"); did("pinch: off", (25, 0)); tell(pinch=False); commands.clear()
tap("tile"); did("tile: a tap", (26, 1)); tell(tileOn=True, resizing=1); check("tile: on, and that is not the size button", label_is("tile") == "CarPlay on home screen: on" and not root.property("sizeOn")); look("tab carplay, tile"); commands.clear(); tap("tile"); did("tile: off", (26, 0)); tell(tileOn=False, resizing=0); commands.clear()
for dock in (0, 1, 2): tell(dock=dock); check("carplay: the words end before the state, %d" % dock, not free(*CAR), free(*CAR))
tell(dock=0)

for n, word in ((1, "Light"), (2, "Dark"), (0, "Auto")): commands.clear(); tap("night"); did("light or dark: " + word, (27, n)); check("light or dark: it says " + word, label_is("night") == "Map and CarPlay: " + word and label_is("nightTile") == "Light or dark: " + word and not free("night"), free("night"))
look("tab look"); apart("tab look", "tabs", "night", "menuLight", "accent", "color0")
for n, word in ((1, "Green"), (2, "Violet"), (3, "Ice"), (4, "Sunset"), (5, "Rose"), (6, "Gold"), (7, "Silver"), (0, "Aurora")): commands.clear(); tap("accent"); did("accent: " + word, (29, n)); check("accent: it says " + word, label_is("accent") == "Theme: " + word); look("tab look, " + word)
commands.clear(); tap("color2"); did("color: a tap on the one itself", (29, 2)); check("color: and it is so", label_is("accent") == "Theme: Violet"); tap("color0"); commands.clear()
tap("menuLight"); did("menu: light", (28, 1)); check("menu: light, all of it", root.property("menu") == 1 and label_is("menuLight") == "This menu: Light"); look("tab look, light"); tap("tabMap"); QTest.qWait(200); look("tab map, light")

turn_to("even"); look("tab sound"); apart("tab sound", "tabs", "toneTitle", "tones", "toneSays", "loudTitle", "louds", "wideTitle", "wides", "even", "soundSays"); check("sound: off", "exactly" in part("soundSays").property("text")); commands.clear()
for n, c in (("tone1", (37, 1)), ("tone4", (37, 4)), ("tone0", (37, 0)), ("loud2", (73, 2)), ("loud1", (73, 1)), ("loud0", (73, 0)), ("wide2", (38, 2)), ("wide0", (38, 0)), ("wide1", (38, 1)), ("even", (39, 1)), ("wide0", (38, 0)), ("even", (39, 0))): commands.clear(); tap(n); did("sound: " + n, c)
for n, all_ in ((5, [(37, 5)]), (8, [(37, 8), (38, 1)]), (6, [(37, 6)]), (7, [(37, 7), (38, 2)]), (9, [(37, 9), (38, 0)]), (10, [(37, 10), (39, 1)]), (2, [(37, 2), (39, 0)])):
    commands.clear(); tap("tone%d" % n); QTest.qWait(50); check("sound: profile %d, and what goes with it" % n, [tuple(c) for c in commands] == all_, commands); check("sound: and a word about it", len(part("toneSays").property("text")) > 5); look("tab sound, profile %d" % n)
commands.clear(); tap("tone11"); QTest.qWait(250); check("my eq: it is chosen, and opens", seen("eqPage") and not part("settingsPage").isVisible() and [tuple(c) for c in commands] == [(37, 11)], commands)
apart("my eq", "eqBack", "eq0", "eq1", "eq2", "eq3", "eq4", "eqSays"); check("my eq: each key is large enough", all(edge(k + str(b)).height() >= 50 and edge(k + str(b)).width() >= 50 for k in ("eqLess", "eqMore") for b in range(5)))
for b in range(5):
    commands.clear(); tap("eqMore%d" % b); did("my eq: band %d up" % b, (68 + b, 1)); commands.clear(); tap("eqLess%d" % b); did("my eq: band %d back" % b, (68 + b, 0)); commands.clear(); tap("eqLess%d" % b); did("my eq: band %d down" % b, (68 + b, 7)); check("my eq: it says so", "-1 dB" in part("eq%d" % b).property("label"), part("eq%d" % b).property("label"))
for k in range(9): tap("eqMore0")
check("my eq: 6 is the most", root.property("eq0") == 6 and not part("eqMore0").isEnabled()); tell(eq0=4, eq1=8, eq2=0, eq3=1, eq4=3); look("my eq"); tell(eq0=12); check("my eq: and 6 down the least", "-6 dB" in part("eq0").property("label") and not part("eqLess0").isEnabled()); look("my eq, least"); tap("eqFlat"); QTest.qWait(50); check("my eq: all to 0", all(root.property("eq%d" % b) == 0 for b in range(5)))
tap("eqBack"); QTest.qWait(150); check("my eq: back", part("settingsPage").isVisible() and root.property("tab") == 4); commands.clear(); tap("tone11"); QTest.qWait(150); check("my eq: a tap opens it again", seen("eqPage") and not commands, commands); tap("eqBack"); tap("tone0"); QTest.qWait(150)
for n, words in ((1, "Pause your music"), (2, "On."), (3, "waits"), (-1, "did not go well"), (-2, "does not work")): tell(sound=n); look("tab sound, %d" % n); check("sound: the page says so, %d" % n, words in part("soundSays").property("text") and edge("soundSays").bottom() < edge("box").bottom())
tell(sound=0, tone=0, wide=0, even=0)
turn_to("boot"); look("tab car"); apart("tab car", "tabs", "boot", "reconnect", "saveLogs", "stickSays"); commands.clear(); tap("reconnect"); did("reconnect: a tap", (40, 1)); check("reconnect: it says what is next", "open CarPlay" in part("reconnect").property("label")); commands.clear(); tap("boot"); did("start: a tap", (31, 1)); tell(boot=1); check("start: on", label_is("boot") == "Open with the car: on"); commands.clear(); tap("boot"); did("start: off", (31, 0))
for n in (-1, 2, 0): tell(boot=n); check("start: %d is said, and it fits" % n, part("boot").property("sub") != "" and not free("boot") and label_is("boot").endswith("off"), (part("boot").property("sub"), free("boot")))
for n in (1, 2, -1, -2): tell(stick=n); look("tab car, stick %d" % n); check("logs: %d is said" % n, part("stickSays").property("text") != "" and part("saveLogs").isEnabled() == (n != 1))
tell(stick=0, logs=32); look("tab car, logs"); check("logs: how much they take", part("logsSay").property("text") == "They take 3.2 MB in your car."); apart("tab car, logs", "saveLogs", "logsSay", "stickSays"); commands.clear(); tap("clearLogs"); did("logs: cleared by a tap", (34, 1)); tell(door=0); tap("wireless"); did("wireless: the check begins", (35, 1)); tell(door=2, doorAt0=-969710585, doorAt1=(172 << 24 | 18 << 16 | 5) - (1 << 32)); look("tab car, wireless"); apart("tab car, wireless", "saveLogs", "logsSay", "stickSays", "wireless", "doorSays", "doorList")
check("wireless: the addresses to try", part("doorList").property("text").split("\n") == ["198.51.100.7:52299", "172.18.0.5:52299"], part("doorList").property("text")); tap("wireless"); did("wireless: and ends", (35, 0))
tell(doorHits=1, doorSpeed=234); check("wireless: it was reached", "reached" in part("doorSays").property("text") and "23.4 Mbit/s" in part("doorSays").property("text") and not part("doorList").property("visible")); look("tab car, reached"); tell(door=4, doorHits=0, doorSpeed=0, doorAt0=0, doorAt1=0); check("wireless: or not", "did not reach" in part("doorSays").property("text")); tell(door=0)
tell(logs=0); tap("clearLogs"); did("logs: nothing to clear"); tap("saveLogs"); did("logs: a tap", (30, 1)); tap("tabMap"); tap("back")

# the main page
TILES = "mapTest", "sizeButton", "songTile", "nightTile"
def hold(name):
    at = part(name).mapToScene(QPoint(60, 40)).toPoint(); QTest.mousePress(view, Qt.LeftButton, Qt.NoModifier, at); QTest.qWait(1000); QTest.mouseRelease(view, Qt.LeftButton, Qt.NoModifier, at); QTest.qWait(200)


check("back on the main page", seen("main") and seen("mapTest") and not seen("mapKeep")); tell(car=2); look("main, iPhone"); check("four tiles, two and two", all(seen(n) for n in TILES) and edge("mapTest").right() < edge("sizeButton").left() and edge("mapTest").bottom() < edge("songTile").top() and edge("songTile").right() < edge("nightTile").left() and len({edge(n).width() for n in TILES}) == 1)
check("CarPlay is the widest, and the one to tap", edge("carplay").width() > 2 * edge("mapTest").width() and part("carplay").property("strong")); check("tiles: the words fit", not free(*TILES), free(*TILES))
for name, tab, what in (("mapTest", 0, 11), ("songTile", 0, 33), ("sizeButton", 1, 6), ("nightTile", 2, 27)): commands.clear(); hold(name); did("%s: held, nothing changes" % name); check("%s: and its settings are there" % name, seen("settingsPage") and root.property("tab") == tab, root.property("tab")); tap("back")
commands.clear(); tap("songTile"); did("song: a tap on its tile", (33, 1)); check("song: on", label_is("songTile") == "Song line: on"); tap("songTile"); did("song: and off", (33, 0)); tap("nightTile"); did("light or dark: a tap on its tile", (27, 1)); tap("nightTile"); tap("nightTile"); commands.clear()

# the line that says how it stands
level, dot = lambda: root.property("level"), lambda: part("status")
check("line: green", level() == 2 and said() is None, (level(), said())); tap("status"); check("line: a tap says more", said() is not None); tap("status"); check("line: and another one takes it away", said() is None)
for words, values, is_ in (("no iPhone", {"car": 1}, 1), ("it is asked", {"live": 1}, 1), ("the map waits", {"mapping": 2}, 1), ("the map is there", {"mapping": 4}, 2), ("the map has ended by itself", {"mapping": -9}, 0), ("no picture", {"live": -3}, 0), ("damaged", {"damaged": True}, 0), ("out of reach", {"car": -1}, 0), ("another program", {"car": -2}, 0), ("not found yet", {"car": 0}, 1)):
    root.setProperty("last", 1); tell(**values); check("line: %s: %s" % (words, ("red", "yellow", "green")[is_]), level() == is_, level()); tell(car=2, live=0, mapping=0, damaged=False)
commands.clear()

# the large key goes with the moment
tell(car=1); check("key: nothing to tap without an iPhone, and that is said", seen("plug") and not seen("carplay")); look("main, no iPhone"); tell(car=2); check("key: back to CarPlay, as it was there before", part("carplay").property("label") == "Back to CarPlay"); tell(opened=False); check("key: open it, the first time", part("carplay").property("label") == "Open CarPlay" and said() is not None); tell(opened=True)

root.setProperty("tapped", True); root.setProperty("last", 1); tell(mapping=4); look("main, map"); check("main: the same with the map", not free(*TILES), free(*TILES)); check("main: nothing over the keys for the map", edge("songTile").bottom() < edge("zoomIn").top() and edge("zoomIn").bottom() < edge("box").bottom() and edge("says").bottom() < edge("carplay").top())
for n, words in ((2, "when you drive"), (3, "soon"), (4, "Too much"), (5, "in a turn"), (6, "too slow"), (7, "did not look right"), (8, "on this unit")): tell(mapNow=31, mapMade=0, mapBest=31, mapTold=60, quick=True, own=n); check("map: why there are no extra ones, %d" % n, part("mapTest").property("sub") == "Now 31 a second" and words in says() and not free("mapTest"), says())
tell(own=1, mapNow=56, mapMade=31); check("map: how many are extra ones", part("mapTest").property("sub") == "Now 56 a second" and "31 of 56" in says(), says()); look("main, light, map"); tell(quick=False, mapRate=60, mapping=4, chips=1); check("map: extra ones are paused", "paused" in says(), says()); tell(own=0, mapping=0, mapNow=0, mapMade=0, mapBest=0, mapTold=0, menu=0, car=1)
tell(mapping=6, refused=1, keepMap=1, mapRate=30); look("main, adapter refuses"); check("adapter: said", "wireless adapters" in says(), says()); tell(mapping=0, refused=0, keepMap=0, mapRate=15); commands.clear()
# CarPlay in the open tile
tell(car=2, tileOn=True, resizing=2, live=2, pictureHeight=856, planeMode=1, pictureUp=1); place(4); commands.clear(); full.clear(); place(3); check("tile: the app goes into the tile, and CarPlay goes on", commands == [], commands); check("tile: nothing of ours over it", not seen("main") and not part("fits").isVisible() and not part("below").isVisible())
tell(pictureUp=0); check("tile: until its picture is there our sign is", part("fits").isVisible()); look("tile, waits"); tell(pictureUp=1); look("tile"); tell(homeTaps=root.property("homeTaps") + 1); check("tile: our icon leads to full view", len(full) == 1, full); full.clear(); tell(fullTaps=root.property("fullTaps") + 1); check("tile: and so does CarPlay's own button", len(full) == 1, full); full.clear(); commands.clear()
place(2); check("tile: another app is opened: CarPlay ends", (2, 0) in commands, commands); tell(live=0, tileOn=False, resizing=0, pictureHeight=0, planeMode=0, car=1); place(4); commands.clear(); full.clear()

# the iPhone's own button for the size
def room_for():
    """the words of the two switches on the main page end before their state"""
    check("the words end before the state: " + ", ".join(part(n).property("sub") for n in ("mapTest", "sizeButton") if seen(n)), all(part(n).property("free") > 12 for n in ("mapTest", "sizeButton") if seen(n)), [part(n).property("free") for n in ("mapTest", "sizeButton")])


tell(car=2, resizing=0, live=0, mapping=0); room_for(); look("main, off"); tell(mapping=2); room_for(); tell(mapping=4); room_for()
tell(car=1, resizing=0, live=0, mapping=0); commands.clear(); check("size: its key is on the main page, off", part("sizeButton").property("label") == "Size button: off" and seen("sizeButton")); tap("sizeButton"); did("size: a tap asks for the iPhone's button", (6, 2)); tell(resizing=1); did("size: CarPlay opens with the next iPhone", (2, 2)); look("size, connect"); room_for(); check("size: what to do is said", "button with two arrows" in says(), says())
check("size: in its place is what the space below is for", seen("fills") and not seen("mapTest") and part("fills").property("on")); tap("fills"); did("size: a tap leaves it black", (24, 0)); tell(fills=0); check("size: and says so", not part("fills").property("on")); tap("fills"); did("size: another tap", (24, 1)); tell(fills=1)
tap("sizeButton"); did("size: another tap ends it", (6, 0)); tell(resizing=0); did("size: ended before an iPhone came, so CarPlay is not wanted", (2, 0))
tell(mapping=2); check("map: not together with the size button", not part("sizeButton").isEnabled()); commands.clear(); tap("sizeButton"); did("map: a tap there does nothing"); look("size, map on"); tell(mapping=0); commands.clear()
tell(car=2, resizing=1); look("size, connect again"); check("size: this iPhone was not told, so CarPlay cannot be opened yet", not seen("carplay") and "Disconnect your iPhone. Then connect it again." in says()); tell(resizing=2); look("size, ready"); check("size: ready", seen("carplay") and "is ready" in says(), says())
tell(live=2, pictureHeight=856, planeMode=1); commands.clear(); check("size: large: nothing of ours over CarPlay", not seen("below") and not part("testState").isVisible()); tap("touch"); did("size: fingers are the iPhone's", (3, 1))
tell(resizing=4); look("size, small"); check("size: small: what is below is ours", seen("below") and edge("below").top() == 56 + 480 and not part("again").isVisible(), edge("below")); commands.clear(); tap("below"); did("size: a tap below makes it large again", (7, 0)); check("size: the two keys there", seen("larger") and seen("menu") and edge("larger").right() < edge("menu").left() and edge("stripSays").bottom() < edge("larger").top() and edge("menu").bottom() < edge("box").bottom()); tap("larger"); did("size: the large one", (7, 0))
tap("menu"); did("size: back to the page", (2, 0)); tell(fills=0); check("size: where nobody can see them there are no keys", not seen("larger") and not seen("menu")); tap("below"); did("size: a tap still makes it large", (7, 0)); tell(fills=1)
tell(resizing=3); check("size: on its way", not seen("below")); tell(resizing=2); tell(live=0, pictureHeight=0, planeMode=0); commands.clear()
tell(resizing=2, live=0, pictureHeight=0, planeMode=0); commands.clear()
for how in (5, 6, 7, *range(-7, 0), -13): tell(resizing=how); look("size, %d" % how); check("size: %d is said" % how, says() not in ("", None) and "driver display" not in says() or how in (-2, -4, -6, -7), says())
tell(resizing=0, car=1); commands.clear()
# how it goes
tell(car=2, live=0, mapping=0, resizing=0, direct=1, smooth=0, carBest=0); tap("settings"); turn_to("dock"); check("readout: nothing before CarPlay was open", not seen("readout")); text = lambda n: part(n).property("text")
for smooth, direct, words in ((0, 0, "is off"), (0, 1, "starts when you open it"), (1, 1, "the next time"), (2, 1, "did not start"), (3, 1, "was active"), (4, 1, "half speed"), (3, 2, "failed")):
    tell(carBest=52, smooth=smooth, direct=direct); look("readout, %d %d" % (smooth, direct)); check("readout: " + words, seen("readout") and text("carRate") == "Last time: up to 52 pictures a second" and words in text("carSmooth"), text("carSmooth"))
tap("tabMap"); tap("back"); tell(smooth=3, direct=1, mapping=4, mapTold=25, mapNow=0, mapBest=0); check("map: before the first seconds are over", part("mapTest").property("sub") == "Between the gauges"); tell(mapNow=19, mapBest=24); room_for(); check("map: its speed", part("mapTest").property("sub") == "Now 19 a second", part("mapTest").property("sub")); tell(mapNow=0, mapTold=0)
top = lambda: min(edge(n).top() for n in ("carplay", "plug", "mapTest", "fills") if seen(n))
for keeps in (0, 1):
    for car in (1, 2):
        for why in (*range(-13, 0), 1, 2, 3, 4, 5, 6): root.setProperty("last", 1); tell(car=car, keepMap=keeps, mapping=why); look("map %d, %d, %d" % (why, car, keeps)); check("map %d: the words end above the keys" % why, said() is None or edge("says").bottom() <= top(), (edge("says"), top()))
tell(mapping=0, keepMap=0, car=2)
for what in (1, 5, 6, 7, -5, -13): root.setProperty("last", 2); tell(resizing=what); look("size %d" % what); check("size %d: the words end above the keys" % what, said() is None or edge("says").bottom() <= top(), (edge("says"), top()))
root.setProperty("last", 0); tell(resizing=0, carBest=0, smooth=0, direct=0, car=1); commands.clear()
# a phone call takes the screen
returns = root.findChild(QObject, "returns"); returns.setProperty("interval", 100)
def in_use(): place(4); tell(car=2, size=2, live=0, call=0, hold=0, mapping=0, resizing=0); tap("carplay"); tell(live=1); tell(live=2, pictureHeight=856); commands.clear(); full.clear()
for order in ("call first", "place first"):
    for where in (3, 2):
        in_use()
        if order == "call first": tell(call=1, hold=1); tell(live=1, pictureHeight=0); place(where)
        else: place(where); tell(call=1, hold=1)
        tell(live=0, pictureHeight=0); commands.clear(); QTest.qWait(400); check("call, %s, %d: nothing while it goes on" % (order, where), full == [] and commands == [], (full, commands))
        tell(call=0, hold=0); QTest.qWait(160); check("call, %s, %d: after it full view is asked for" % (order, where), len(full) >= 1, full); place(4); did("call, %s, %d: and CarPlay opens again" % (order, where), (4, 0), (2, 1)) if (4, 0) in commands else did("call, %s, %d: and CarPlay opens again" % (order, where), (2, 1)); full.clear(); QTest.qWait(500); check("call: once", full == [], full); tell(live=2); tell(live=0)
in_use(); tell(call=1, hold=1); place(3); tell(live=0); tell(call=0); QTest.qWait(350); check("call: the camera still has the screen: not over it", full == [], full); tell(hold=0); QTest.qWait(200); check("call: then it comes", len(full) >= 1); place(4); commands.clear(); full.clear(); tell(live=2); tell(live=0)
in_use(); tell(call=1, hold=1); place(3); tell(live=0); full.clear(); tell(call=0, hold=0); QTest.qWait(1700); check("call: the unit does not want it: ten times, and then no more", len(full) == 10, full); full.clear(); QTest.qWait(300); check("call: really", full == [])
in_use(); tell(call=1); tell(call=0); QTest.qWait(300); check("call: full view was never left: nothing", full == [] and commands == [], (full, commands)); tell(live=0)
in_use(); place(3); tell(live=0); QTest.qWait(300); check("no call: after the home button the page stays away", full == []); tell(call=1); tell(call=0); QTest.qWait(300); full.clear(); place(4); tell(live=0, call=0)
# the iPhone gives the screen to the car, which ends CarPlay here, before the call is known, or in the middle of it; full view stays
for order in ("before", "during"):
    in_use()
    if order == "before": tell(live=0, pictureHeight=0); QTest.qWait(120); tell(call=1, hold=1)
    else: tell(call=1, hold=1); tell(live=0, pictureHeight=0)
    commands.clear(); QTest.qWait(300); check("call, given up %s: nothing while it goes on" % order, commands == [] and full == [], (commands, full)); tell(call=0, hold=0); QTest.qWait(160); check("call, given up %s: CarPlay is opened again" % order, (2, 1) in commands, commands)
    QTest.qWait(700); check("call, given up %s: three times at most" % order, 1 <= commands.count((2, 1)) <= 3, commands); tell(live=1); tell(live=2, pictureHeight=856); QTest.qWait(250); commands.clear(); full.clear(); QTest.qWait(300); check("call, given up %s: it is there, and all is quiet" % order, commands == [] and full == [] and not root.property("comeBack"), (commands, full)); tell(live=0)
in_use(); tell(live=0, pictureHeight=0); place(2); tell(call=1); tell(call=0); QTest.qWait(260); check("call: the page was gone before it was known: full view is asked for", len(full) >= 1, full); place(4); QTest.qWait(150); check("call: and CarPlay", (2, 1) in commands, commands); tell(live=2); QTest.qWait(200); tell(live=0)
in_use(); tell(call=1, hold=1); tell(live=0, car=1); commands.clear(); tell(call=0, hold=0); QTest.qWait(250); check("call: the iPhone went with it: CarPlay comes with its next connection", (2, 2) in commands, commands); tell(car=2, live=1); tell(live=2); QTest.qWait(200); tell(live=0)
in_use(); root.findChild(QObject, "used").setProperty("interval", 100); tell(live=0); QTest.qWait(250); commands.clear(); full.clear(); tell(call=1); tell(call=0); QTest.qWait(300); check("call: CarPlay had been closed long before: nothing", commands == [] and full == [], (commands, full)); root.findChild(QObject, "justLeft").setProperty("interval", 100); QTest.qWait(150)
tell(car=2, live=0); commands.clear(); tell(call=1); place(3); tell(call=0); QTest.qWait(300); check("call: CarPlay was not in use: the page stays away", full == [], full); returns.setProperty("interval", 1500); place(4); tell(car=1, live=0); commands.clear(); full.clear()
faces = {f.property("name") for f in root.findChildren(QObject) if f.metaObject().className() == "QQuickFontLoader"}
check("the page's own font" if not os.environ.get("NO_FONT") else "without the font: in the font of the unit", bool(faces) and all(faces) if not os.environ.get("NO_FONT") else not any(faces), faces)

if not part("settingsPage").isVisible(): tap("settings")
tell(player=True, covers=True, pops=True, calls=True, bar=True, upNext=True, gauge=True, breaks=True, trip=True, mix=True, brief=False, lineStyle=0, mirror=0); tap("tabLook"); QTest.qWait(250); look("tab look, whole"); tap("openLine"); QTest.qWait(200); check("display page: it is there, alone", seen("linePage") and not part("settingsPage").isVisible())
CARS = "trip", "trips", "road", "force", "tires", "mix", "warns", "fastAt"; EXTRAS = "pops", "calls", "gauge", "breaks", "hello", "lineTop", "lineDims", "songColor", "forget"; LINE = "mirrors", "designs", "lineStyles", "songLine", "brief", "bar", "upNext", "covers", *CARS, *EXTRAS; apart("display page", "lineBack", "linePreview", *LINE[:8]); tap("partExtras"); QTest.qWait(200); apart("display page, extras", "lineBack", "linePreview", *EXTRAS); look("display page, extras"); tap("partCar"); QTest.qWait(200); apart("display page, car", "lineBack", "linePreview", *CARS); look("display page, car"); check("display page: each is at least 50 high", all(edge(n).height() >= 50 for n in LINE), [(n, edge(n).height()) for n in LINE]); check("display page: the words end before the state", not free(*LINE[3:-1]), free(*LINE[3:-1]))
for n, c, was in (("calls", 42, "Who is calling"), ("gauge", 47, "Map speed gauge"), ("breaks", 48, "Break reminder"), ("trip", 54, "Range and fuel use"), ("pops", 43, "New song pop-up"), ("bar", 45, "Progress bar"), ("upNext", 46, "Up next"), ("covers", 74, "Album art")): tap("partExtras" if n in EXTRAS else "partCar" if n in CARS else "partSong"); QTest.qWait(200); check("display page: %s is on" % was, label_is(n) == was + ": on", label_is(n)); commands.clear(); tap(n); did("display page: %s: off" % was, (c, 0)); tap(n); did("display page: %s: on" % was, (c, 1))
for n, c, was in (("trips", 56, "This trip"), ("road", 57, "Road"), ("force", 58, "G-force"), ("tires", 59, "Tire pressure"), ("warns", 60, "Warnings"), ("mix", 62, "Also while music plays"), ("lineTop", 63, "Player above the map"), ("lineDims", 64, "Darker at night"), ("songColor", 65, "Color by song"), ("hello", 66, "Greeting")): tell(mix=(n != "mix")); tap("partExtras" if n in EXTRAS else "partCar"); QTest.qWait(200); check("display page: %s is off at first" % was, label_is(n) == was + ": off", label_is(n)); commands.clear(); tap(n); did("display page: %s: on" % was, (c, 1)); tap(n); did("display page: %s: off" % was, (c, 0))
tap("partCar"); QTest.qWait(200)
for v in (*range(1, 9), 0): commands.clear(); tap("fastAt"); did("display page: a speed of the owner's own: %d" % v, (61, v)); check("display page: and it says so: %d" % v, ("%d mph" % (60 + 5 * v) if v else "Off") in label_is("fastAt"), label_is("fastAt"))
tap("partSong"); QTest.qWait(200)
commands.clear(); tap("brief"); did("display page: only when it changes", (50, 1)); tap("brief"); commands.clear(); tap("songLine"); did("display page: the song's line", (33, 0)); tap("songLine")
for k in (1, 2, 0): commands.clear(); tap("design%d" % k); did("display page: design %d" % k, (67, k)); QTest.qWait(300); look("display page, design %d" % k); check("display page: the small display shows it", part("previewSong").property("design") == k)
tap("partCar"); QTest.qWait(200); tell(mix=False, trip=False); commands.clear(); tap("trip"); QTest.qWait(50); check("display page: what the car says is seen with music, too", [tuple(c) for c in commands] == [(54, 1), (62, 1)] and root.property("mix"), commands); tell(mix=False); tap("partSong"); QTest.qWait(200)
tell(player=False); commands.clear(); tap("design1"); QTest.qWait(50); check("display page: a design turns the song line on", [tuple(c) for c in commands] == [(67, 1), (33, 1)] and root.property("player"), commands); commands.clear(); tap("design0"); did("display page: and not off again", (67, 0))
for k in (1, 2, 0): commands.clear(); tap("line%d" % k); did("display page: style %d" % k, (49, k)); QTest.qWait(300); look("display page, style %d" % k)
for k in (1, 2, 3, 0): commands.clear(); tap("mirror%d" % k); did("display page: mirror %d" % k, (52, k)); QTest.qWait(200); look("display page, mirror %d" % k)
tap("partExtras"); QTest.qWait(200); commands.clear(); tap("forget"); did("display page: songs are forgotten", (51, 1)); check("display page: and it says so", part("forget").property("label") == "Forgotten"); tap("lineBack"); check("display page: back", part("settingsPage").isVisible()); tell(player=False, pops=False, calls=False, bar=False, upNext=False, gauge=False, breaks=False, trip=False)
tap("tabCar"); QTest.qWait(200); tap("showReport"); QTest.qWait(200); commands.clear(); tell(car=1); tap("test60"); did("the display's test, without an iPhone: it is only asked for", (44, 1))
for v, words in ((-5, "Open CarPlay to begin"), (-1, "Look at your driver map"), (58, "Your display: 58 a second"), (-2, "No map by the video chips. Try again"), (-3, "Choose Smoothest first"), (-4, "It failed. Take a photo")): commands.clear(); tell(tested=v); check("the display's test: %d" % v, part("test60").property("label") == words, part("test60").property("label")); did("and the report is new", (41, 1)); look("report, test %d" % v)
tell(tested=0); check("the display's test: not yet", part("test60").property("label") == "Test 60 pictures a second"); tap("reportBack")

if not part("settingsPage").isVisible(): tap("settings")
for tab in ("tabMap", "tabCarPlay", "tabSound", "tabLook", "tabCar"): tap(tab); check("save: it is there in %s" % tab, seen("save")); apart("save in %s" % tab, "save", "tabs"); apart("back in %s" % tab, "back", "tabs"); check("save in %s: beside the way back" % tab, edge("save").left() > edge("back").right() + 200)
commands.clear(); tap("save"); did("save: a tap", (55, 1)); tell(saved=1); check("save: it says so", part("save").property("label") == "Saved"); look("settings, saved"); QTest.qWait(3300); check("save: and is ready again", part("save").property("label") == "Save settings")
tap("save"); tell(saved=-1); check("save: it did not go well", part("save").property("label") == "Not saved"); QTest.qWait(3300); commands.clear()
# the stable version has every feature since 0.20.0; only direct drawing rests there beside the map
tell(stable=1, high=0, boot=0, door=0, direct=1, mapRate=30); QTest.qWait(250)
for n, tab, names in ((0, "tabMap", ("mapKeep", "speed", "rate60", "view", "cardAt", "arrival", "compass", "player", "largeMap")), (1, "tabCarPlay", ("high", "mapFirst", "pinch", "tile", "dock", "direct")), (4, "tabSound", ("tones",)), (2, "tabLook", ("openLine",)), (3, "tabCar", ("reconnect", "boot", "wireless", "saveLogs", "clearLogs"))):
    if not part("settingsPage").isVisible(): tap("settings")
    tap(tab); QTest.qWait(250); look("stable, " + tab); check("stable: the tab %s" % tab, root.property("tab") == n and all(part(x).isVisible() for x in names), (root.property("tab"), [x for x in names if not part(x).isVisible()]))
check("stable: it says that direct drawing rests", "Rests" in part("direct").property("sub")); tell(stable=0)

tap("tabCar"); QTest.qWait(150); commands.clear(); tap("showReport"); did("report: a tap", (41, 1)); root.setProperty("report", "Nordlys 0.12.0 | High 1, middle 1, apart 0 | CarPlay size 2, best 31\n" + "\n".join("%d [map] the iPhone is to send 880 x 1008, 30 a second, and to draw in 112,304 640x384 of it; and more words that a line may have, up to its end" % (900 - i) for i in range(14)))
QTest.qWait(200); look("report"); check("report: it lies over the settings", part("reportPage").isVisible() and "880 x 1008" in part("reportText").property("text")); tap("reportBack"); QTest.qWait(150); check("report: and back", not part("reportPage").isVisible() and part("settingsPage").isVisible()); tap("tabMap"); tap("back")
