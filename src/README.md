# Stormbreaker

> **This is a changed version, 0.22.1 (31 December 2026), of mazzarin's Stormbreaker 0.1.13.** No car has run it yet.
>
> - **An app of its own**: Nordlys (Storm Keep until 0.1.10-look5), number `0x000000EC`. It can be installed beside the original Stormbreaker and has its own folder and log (`logs\Nordlys`). Only one of them can run at a time. The text below still calls it Stormbreaker.
> - **A new page**: one large key for CarPlay, one switch for the driver map, and all the rest behind **Settings**. The text below still uses the old names of the keys.
> - **Keep driver map on** (in **Settings**) starts the driver display with the app. If the display fails, only the driver display pauses, for 5 to 60 seconds, and then it comes back. CarPlay stays. It ends after five failures in a row or 30 in all.
> - **Map speed** (pictures of the map a second): 15, 20 or 25, from the next time that you turn the driver display on. If the unit cannot keep up, the next lower number is used the next time. With **Large text** on, there are about half as many pixels to decode. **Large text** is now kept over a restart. No car has tried 20 or 25 yet (`view/rate.c`).
> - **Map speed 30 and 60** use the original's **Smooth display**: the unit's video chips decode and draw the driver map. 60 is a trial: `view/between.c` measures how the map moves, `view/second.c` has the scaler draw the newest picture again, moved, and `fast()` in `view/dim.c` uses a third picture (`tests/made_test.c`, `tests/third_test.c`). There is no switch with the name Smooth display. **Smoother CarPlay** rests with these two.
> - **Wireless adapters**: if the connection breaks off three times in a row soon after the map was offered, the map is not offered any more (`dropped()` in `view/resize.c`).
> - **Light or dark** (`say_night()` in `view/resize.c`, `tell_night()` in `resize/inside30.c`): CarPlay and the driver map are always light, always dark, or as the car says.
> - `view/choices.c` keeps the view, the arrival time, the compass and the icon bar. The original's `view/keep.c` for this is not there: this app has a file of that name with another function.
> - **More** (`qml/main.qml`): pinch to zoom, CarPlay on the home screen, the look of the page, and `view/stick.c`, which saves the logs on a USB stick.
> - **Open with the car** (`start/`, `view/boot.c`): the way is from klusekP's SensusCarPlay (GPL-3.0) and aaayd's SPAppstore; the code is this app's own. **High resolution** as in Mjolnir 0.1.30. The camera correction in `view/carplay.c` and `tests/stay_stories.py` are from Stormbreaker 0.1.14.
> - **Song on driver map**: `view/song.c` reads the song in DiPO.exe, `view/player.c` draws the line, `add_player()` in `view/dim.c` puts it over each picture. `view/letters.bin` is made from DM Sans by `tests/make_letters.py`.
> - An iPhone that connects through a wireless adapter (`phone_took_it()` in `view/carplay.c`, and the `dongle` stories in `tests/test_unit.py`) is from Mjolnir 0.1.33.
> - That the display passes over the fourth bytes (`pass_over()` to `solid_begins()` in `view/dim.c`), and how the car's range and fuel use are read (`view/car.c`), are from Stormbreaker 0.3.1 by mazzarin (GPL-3.0).
> - `view/wireless.c` writes what the unit has that CarPlay without a cable would need into the log. Nothing is opened or sent.
> - **Not here**: sending logs (`report.c`, `net.c`, `gate.c`, `pack.c`, `permit.cpp`, `open.c`, BearSSL).
> - **Size button** is on the page again (`resize_turn`). While CarPlay is large, every finger is the iPhone's; below a small one, a tap makes it large.
> - **Smoother CarPlay** (Odinforce) and the newer picture code come from Mjolnir 0.1.25. Odinforce is off until the driver turns it on.
> - New: `view/keep.c`, `view/keep.h`, `tests/keep*`; `view/direct.c`, `view/trace.c`, `view/ways.c` and their tests, from Mjolnir. Changed: `view/resize.c`, `view/carplay.c`, `view/graph30.c`, `view/shell.cpp`, `view/unit.h`, `qml/main.qml`, other files that Mjolnir 0.1.25 changed, `app.conf`, this file.

> [!NOTE]
> AI wrote most of the code in this folder.

Stormbreaker is a **test app** for the Volvo Sensus head unit **IHU 3.0**. It shows Maps from your iPhone on the **driver display** (DIM), between the gauges.
When you turn this off, the map of your car comes back. It can also show CarPlay in its tile on the home screen.

| Part | Function | Result in one car, on 28 December 2026 |
|---|---|---|
| **Driver display** | Shows Maps from your iPhone between the gauges. | Version 0.1.8: visible for 64 seconds, with 14 to 15 pictures each second. The app asked for 15. It was never late. |
| **Smooth display** | The video chips of your head unit draw the driver display, not the processor. The app then asks your iPhone for 30 pictures each second. | Version 0.1.12, on 29 December: the video chips did not start, because the app did not accept the video of CarPlay. The processor drew approximately 10 pictures each second. Version 0.1.13 accepts this video. This is not tested in a car yet. |
| **Zoom in**, **Zoom out**, **View**, **Arrival time**, **Compass** | Change the driver display while it is on. | Not tested in a car yet. |
| **Home tile** | Shows CarPlay in the tile on the home screen. You can use CarPlay there. | Version 0.1.12, on 29 December: CarPlay came into the tile, but it did not stay there. Version 0.1.13 corrects this. This is not tested in a car yet. |
| **Pinch to zoom** | Tells your iPhone about two fingers. Thus you can zoom with two fingers in Maps. | Not tested in a car yet. |
| **Large text** | Makes streets and letters larger. You see a smaller area. | Not tested in a car yet. |
| **Icon bar** | Sets the position of the bar with the app icons in CarPlay (the dock): automatic, at the bottom, or at the side of the driver. | Not tested in a car yet. |
| **Stormbreaker icon in CarPlay** | Goes back to the page of Stormbreaker. The driver display stays on. | Not tested in a car yet. |

Until version 0.1.9, the page also had four other tests. They gave their results in one car, on 28 December 2026. Thus version 0.1.10 does not show them. Their code is still in the app.

| Earlier test | Result |
|---|---|
| The test picture on the driver display | The picture was visible. |
| The resize test | CarPlay became smaller and larger two times. A complete picture came after 0.2 to 0.5 seconds. |
| The size button | The iPhone showed its own button with two arrows. Five taps out of five changed the size. |
| The video test | The video decoder decoded two videos in turns. All 80 pictures were correct, and one picture took approximately 6 milliseconds. Since version 0.1.12, the driver display uses this method. |

All other functions come from **Mjolnir** (the name was Nemoplay up to version 0.1.13). Mjolnir shows CarPlay in full view, 748 × 856 pixels. Stormbreaker has its own number,
name and folders. Thus you can install the two apps. **Only one of them can operate at a time.**

> [!CAUTION]
> **Use this app only while the car is parked.** You use it at your own risk. Unofficial software can cause permanent damage to the head unit.
>
> The table above shows which parts did not operate in a car yet. Their results come from tests on a computer, with the CarPlay library of the car and a simulated iPhone.
> For the driver display, the app writes into the memory of the CarPlay program of the car. It also writes two values into the display chip.
>
> This project has no relation to Volvo or Apple. It does not include their firmware.

## Before you start

> [!IMPORTANT]
> If a problem occurs, close the app. Then disconnect your iPhone and restart your head unit. The app changes only the memory, and a restart removes all changes.

> [!IMPORTANT]
> The log does not contain pictures of a map. But it contains times and technical data of your car. Do not give the log to persons that you do not know. To send it to the developer, refer to [Share your logs](#share-your-logs).

- Park the car.
- If a different version of Stormbreaker was open since the last start of your head unit, restart your head unit first.
- Make sure that Mjolnir and Nemoplay are closed.
- Open Stormbreaker. The full view opens automatically. If it does not open, tap **Open full view**.

CarPlay opens when you tap **Open CarPlay**, or when you connect your iPhone while **Driver display**, **Home tile** or **Pinch to zoom** is on. **Driver display** and **Home tile** cannot be on at the same time. **Pinch to zoom** operates alone or with one of them.
To go back from CarPlay, tap the **Stormbreaker** icon in CarPlay. It is possibly not on the first page of icons. If you do not find it, push the button for the home screen. Then open the full view again.
The icon stays until you disconnect your iPhone. It goes to Stormbreaker only while **Driver display**, **Home tile** or **Pinch to zoom** is on.

The log is in `\HDD3\homebrew\logs\Stormbreaker`.

## How to use the driver display

1. Make the map of your car visible between the gauges.
2. If you want larger streets and letters, tap **Large text: off**. The text changes to **Large text: on**.
3. If you want a different position for the icons, tap **Icon bar: auto**. The text changes to **Icon bar: bottom** and then to **Icon bar: side**.
4. Tap **Driver display: off**. The text changes to **Driver display: on**. **Smooth display** is on at the start. If you want the earlier method, set it to off before this step.
5. Disconnect your iPhone, if it is connected. Then connect it. CarPlay opens automatically. Your iPhone gets the settings from steps 2 and 3 only when it connects.
6. Open Apple Maps in CarPlay. Start a route, if possible.
7. Look between the gauges.
8. Tap the **Stormbreaker** icon in CarPlay. The page of Stormbreaker has these buttons:
   - **Zoom in** and **Zoom out**: the map changes its scale.
   - **View**: the map with the next turn, only the map, or only the next turn.
   - **Arrival time**: on or off. Apple Maps can ignore this in the view with the map and the next turn. This is known from an Audi.
   - **Compass**: on or off.
9. To stop, tap **Driver display: on** on the same page. The map of your car must come back.

The app keeps your settings. If the driver display is on when you close the app, it is on again at the next start. Then only steps 1, 5 and 6 are necessary.
Open Stormbreaker first, and connect your iPhone after that.
**Home tile** and **Pinch to zoom** are off at each start.
If the driver display stops because of a problem, the app tries again at the next start.
If the app, your head unit or CarPlay stops suddenly two times while the driver display starts, the driver display is off at the next start. Tap **Driver display: off** to try again.

If the driver display shows the full route, change the view of Apple Maps on the center screen. Apple Maps can show the full route on one screen and the next turn on the other one. This is known from an Audi. We did not see it in this car yet.

| Result | Conclusion |
|---|---|
| The map of your car comes back for some seconds, and then the map from your iPhone is there again. | The processor was too slow for a short time. The log has the times. |
| The map from your iPhone is late or does not move smoothly. | Disconnect your iPhone and connect it again. If this does not help, set **Smooth display** to off and do steps 4 and 5 again. |
| "Your iPhone did not send a picture for the driver display." | Your iPhone knows about the second screen, but it did not send a map. If **Large text** was on, set it to off. Then turn on the driver display again. The log has more data. |
| "The app did not find the map of your car on the driver display." | The map is off, or your car shows it in a different way. |
| "The app cannot show the map of your car again." | Restart your head unit. |
| "Restart your head unit before you use CarPlay again." | The memory of the CarPlay program was damaged. A restart corrects this. |
| CarPlay does not connect, or there is no picture. | The method is not correct. The app stops this automatically after one minute. |

The log also shows when your iPhone or your car gets the sound. This can help if the music stops.
The lines about the driver display start with `[map]`, `[gauge]`, `[icon]`, `[dim]`, `[second]` and `[two]` in the log.
If the video chips draw the driver display, the log contains the line `THE UNIT'S CHIPS DRAW THE DRIVER DISPLAY`.

## How to use the home tile

1. Tap **Home tile: off**. The text changes to **Home tile: on**.
2. Disconnect your iPhone, if it is connected. Then connect it. CarPlay opens automatically in full view.
3. Push the button for the home screen. CarPlay continues in the tile. Its picture has 748 × 396 pixels.
4. To go to full view, tap the resize button of your iPhone in CarPlay. You can also tap the **Stormbreaker** icon in CarPlay. To go back to the tile, push the button for the home screen.
5. To stop, go to full view and tap the **Stormbreaker** icon in CarPlay. Then tap **Home tile: on** on the page of Stormbreaker.

While the size changes, the tile shows the picture of Stormbreaker. It is not black. If this takes more than 3 seconds, you see the key **Open full view**.
CarPlay stops when you open a different app or a different tile.

| Result | Conclusion |
|---|---|
| CarPlay is not in the correct position, or a part of it is not visible. | The video layer is in a different position than we think. Send the log. |
| A swipe in the tile moves the home screen. | The head unit takes the swipe before CarPlay gets it. |
| There is no resize button in the tile. | Your iPhone possibly wants the button in the two areas. Tap the **Stormbreaker** icon in CarPlay. Send the log. |
| The page tells you that your iPhone did not accept the size. | The home tile cannot operate with this iPhone. Full view operates as before. |

## How to use two fingers

1. Set **Pinch to zoom** to on. You can also turn on **Driver display** or **Home tile**, but this is not necessary.
2. Disconnect your iPhone, if it is connected. Then connect it. Your iPhone gets the data about two fingers only when it connects.
3. Open Apple Maps in CarPlay, and move two fingers apart. This needs iOS 26 or a later version. Other map apps must have this function too.

If CarPlay ignores your fingers, turn off **Driver display** or **Home tile**, if one of them is on. Then set **Pinch to zoom** to off. Then disconnect your iPhone and connect it again.

The lines about this start with `[touch]` in the log.

## How the test picture operates

This test is not on the page since version 0.1.10.

The display chip of the head unit has two outputs. Each output shows layers. A layer has a size, a position and two addresses in the memory, one for each of its two pictures.
In a car with the IHU 3.0, the second output showed one layer of 640 × 480 on 28 December 2026. [view/dim.c](view/dim.c) does the test.

- The app asks the display driver for its version and for the data of all layers. If this data is not the same as in that car, the app makes no changes.
- **Method 1:** the app puts its picture into the memory of a layer that no output shows. Then it changes the two addresses of the 640 × 480 layer to this memory.
- **Method 2:** the app puts its picture over the two pictures of the 640 × 480 layer. It does not change addresses.
- After 10 seconds, the app puts back all that was there before. It also does this when you stop the test or close the app.
- During method 1, a small file contains the initial addresses. If the app stops suddenly, the next start puts them back. A restart of the head unit also does this.
- If the car uses the layer or changes the addresses during the test, the car has priority.
- The layer has two pictures, and the car shows them in turns when its own map moves. This is not a reason to stop, because the two addresses go to the picture of the app.

## How the map from the iPhone gets between the gauges

The app uses the same method as in the resize test. But it tells your iPhone about a second screen. With **Smooth display: off**, this screen has 640 × 384 pixels. Then the iPhone sends its map as a second video.
A project for the IHU 3.2, [Sensus-CarPlay-Core](https://github.com/nis057489/Sensus-CarPlay-Core), gets the map of the iPhone in this way.

- [view/resize.c](view/resize.c) gets the video from the program `DiPO.exe`.
- [view/gauge.c](view/gauge.c) decodes each picture on the processor, until the video chips can do this. It uses the H.264 decoder of
  [FFmpeg](https://ffmpeg.org) in [third_party/ffmpeg](third_party/ffmpeg). CarPlay has priority. With **Smooth display: off**, the app asks your iPhone for a maximum of 15 pictures each second.
  If the map is more than 1 second late, the app asks your iPhone for a complete new picture, at most one time in 10 seconds. The map continues, and when the new picture is there, the app goes to it immediately.
  If the map is more than 4 seconds late, the app discards the old pictures. If no complete picture comes in 3 seconds, the map of your car comes back until there is one. The projects mib2q-carplay-rgi and DiPlay use similar rules.
  Your iPhone tells the app how its colors are made. Until version 0.1.7, the app did not read this, and the colors of the map were too strong and too dark.
- [view/load.c](view/load.c) writes into the log which programs use the processor, with and without the map from your iPhone. It does not change these programs. In one car, the program for the map of the car (`Navi.exe`) used only 2 to 6 percent of the processor. Thus there is no reason to stop it.
  The program `NEventWatcher.exe` used the most time. Possibly it only measures how much time is free. The log of version 0.1.9 shows the priority of its threads, and this gives the answer.
- **Zoom in** and **Zoom out** send the command `changeMapZoomLevel` to your iPhone. This comes from a different project, [DiPlay](https://github.com/shihabal3amri/DiPlay). We did not see its effect in this car yet.
- [view/look.c](view/look.c) makes the address that tells your iPhone what to show. **View**, **Arrival time** and **Compass** change this address, and the app sends the command `showUI` again. The iPhone stays connected.
- [view/keep.c](view/keep.c) writes your settings to a file, and reads them at the next start. The driver display can go on without a tap. For this reason, the app leaves a mark when it does something new: at its start, when your iPhone connects, and when the map comes. The app removes the mark after 20 to 60 seconds without a problem. If a mark is there after two starts, the driver display is off at the next start.
  The addresses come from DiPlay and from [mib2q-carplay-rgi](https://github.com/luka-dev/mib2q-carplay-rgi).
- **Large text** asks your iPhone for a picture of 480 × 288 pixels, and [view/smooth.c](view/smooth.c) makes it larger. Streets and letters are larger, but less sharp. The processor has fewer pixels to decode.
  Your iPhone gets the size when it connects. Thus the button is available only while the driver display is off.
- If your car does not show its map for 3 seconds, the app sends the command `stopUI`. Then your iPhone draws no map, and the processor has less work. When the map of the car is visible again, the app sends `showUI`.
- If a new picture is much lighter or darker than the last one, the app mixes the two pictures for 0.6 seconds. It does not do this if the map is late.
- [view/dim.c](view/dim.c) draws the picture into the memory of a layer that no output shows. If there is no such layer, it uses memory from the library of the car. Then it changes the two addresses of the 640 × 480 layer to this memory, as in method 1 of the test picture.
  The app has two pictures: the display shows one of them while the app draws the other one.
- The app compares each picture with the last one, and draws only the parts that are different. If the map is late, its part of the app gets the same priority as CarPlay.
- If a picture is missing or your iPhone is disconnected, the map of your car comes back. Thus an old map does not stay between the gauges.

[Android Auto+](https://github.com/aaayd/SensusAndroidAutoPlus) shows a live map on an IHU 3.0 with a similar method.

## How the smooth display operates

The head unit has one video decoder and one scaler. The decoder makes pictures from a video. The scaler changes their size and their colors. Until version 0.1.11, only CarPlay used them.
The decoder accepts only one video at a time. Thus the app makes one video from two.

- Your iPhone gets a second screen that is as large as CarPlay, 748 × 856 pixels. But the iPhone can draw only in a part of it: 640 × 384 pixels, or 480 × 288 pixels with **Large text**.
- [view/turns.c](view/turns.c) puts the pictures of the two videos into one video, in turns. It writes only the start of each picture again. It does not encode the video again.
  An iPhone marks some pictures of its video as "long-term". The decoder must keep these pictures until the iPhone replaces them. The app keeps this function for each of the two videos.
- [view/graph30.c](view/graph30.c) gives a number to each picture. The decoder returns the number with the decoded picture. Thus the app knows which video the picture belongs to.
- [view/scaler.c](view/scaler.c) tells the scaler to draw the part with the map into the memory of the driver display. The method comes from Mjolnir, where it draws CarPlay. The function is called Odinforce there.
- [view/second.c](view/second.c) makes sure that the result is correct. At first, the processor draws the map as before. The app compares each eighth picture from the chips with the picture from the processor. You cannot see this.
  After five correct pictures, the chips draw the map, and the processor stops this work.

If the chips are not available, the processor continues. For example, this occurs when the reversing camera is on. The app then asks your iPhone for a complete picture immediately. In all other conditions, the app asks at most one time in 10 seconds.
If the pictures are not correct, or if the scaler refuses them, the app writes this into a small file. Then this version of the app does not use the chips again.
If the app stops two times during the first 20 seconds of this method, the result is the same.

If the map changes from light to dark, or from dark to light, the processor makes a soft change in 0.6 seconds. The map does not move during this time. After that, the chips continue. If the memory of the display is too slow for this, the map changes immediately. The log then shows this.

## How the resize test operates

This test is not on the page since version 0.1.10.

The iPhone must get the two areas when it connects. Later, the car must tell the iPhone which area to use. The library `DipoClient.dll` of the car cannot do this.

After a change of the size, the iPhone describes its video again. Then the library discards all pictures until a complete one comes. It asks the iPhone for a complete picture only one time.
Thus the app reads the data of the library, and asks again if the library waits. During this time, the app does not ask for a different size. If it did, the library could release the same memory two times.
Without an animation, one change brings two descriptions. With an animation, it can bring four. Thus the app removes one of the two pointers to the settings while the library waits, and puts it back after that.
If eight requests do not help, the app closes the video of CarPlay and opens it again.

[view/resize.c](view/resize.c) controls the test. [resize/install30.c](resize/install30.c) puts a small quantity of code, [resize/inside30.c](resize/inside30.c), into the
memory of the program `DiPO.exe`. Then two pointers of the library point to this code. The app does not change the code of the library or the files of the car.

The software of the car does the login of the iPhone. The app does not touch the login. If you do not turn on the driver display, the app does not put code into `DiPO.exe`.

## How the size button operates

This test is not on the page since version 0.1.10.

The iPhone gets the same two areas as in the resize test. In addition, each area says that the iPhone can show its button there. An iPhone looks for this data in each area.
This comes from the analysis of iOS 27 by a different project, [mib2q-carplay-rgi](https://github.com/luka-dev/mib2q-carplay-rgi). In this car, the button came with version 0.1.7.

When you tap the button, the iPhone sends the command `requestViewArea`. We learned this from a different project, [xcertplay](https://github.com/shilapi/xcertplay). In this car, the command contains the number of the area as `viewAreaIndex`. The library of the car does not know this command. It only writes the name into its log.
The code in `DiPO.exe` sees the command before the library does, and writes down which area the iPhone wants. It changes nothing. Then the app tells the iPhone to use this area, in the same way as in the resize test.
If the app cannot read which area the iPhone wants, it uses the other one, because there are only two. The log contains the first 192 bytes of the command.

## How the home tile operates

When your iPhone connects, it gets two areas: the full one and one of 748 × 396 pixels. The app tells your iPhone which area to use, as in the resize test.
The iPhone gets the request for its resize button only for the small area. In full view, a tap could do nothing: the head unit has no function that lets an app go to the home screen.
The picture keeps its size of 748 × 856 pixels. The iPhone draws only in its upper left part. The app shows only this part, pixel by pixel.
The picture is visible only when the iPhone draws for the current position. If the iPhone does not answer, full view shows the available picture after 5 seconds.

## How two fingers operate

The library of the car tells the iPhone about a touch screen for one finger. The head unit itself can see two fingers.
The code in `DiPO.exe` replaces the description of the touch screen with one for two fingers. At the same moment, it changes one pointer in the memory of the library. Thus each touch goes through this code.
The code adds the second finger to the data of the first one. The app gets its position from the memory of `DiPO.exe`.
If the library is different from the one we know, the code changes nothing, and CarPlay operates with one finger.
The library sets its own pointer again when an iPhone connects. If the function is off then, the pointer does not change.

## How the icon and the icon bar operate

When your iPhone connects, the car can tell it about an icon with a name and a picture. CarPlay shows this icon between the other icons. When you tap it, the iPhone sends the command `requestUI`.
The library of the car can do this, but the car does not use it. The library knows only the older form with one picture. Thus the code in `DiPO.exe` adds the newer form with three pictures: 120, 180 and 256 pixels.
This comes from the projects [LIVI](https://github.com/f-io/LIVI) and [DiPlay](https://github.com/shihabal3amri/DiPlay). The code writes down each tap. Then the app closes CarPlay and shows its page.
After you turn off the driver display, the icon stays until you disconnect your iPhone. A tap then goes to the software of the car. We do not know what the car does with it.

The iPhone gets the position of the icon bar with two areas for CarPlay, as in the resize test. Each area contains the value `viewAreaStatusBarEdge`: 1 is the bottom, and 2 is the side of the driver. This comes from DiPlay, which used it in a BYD with iOS 27.
CarPlay stays in the full area. With **Icon bar: auto**, the iPhone gets no areas and no value, as in version 0.1.9.

## How the video test operates

This test is not on the page since version 0.1.10.

The app has three short videos: one with the size of CarPlay, one with the size of the map, and one common video. The common video contains the pictures of two videos in turns. [tests/data/turns.py](tests/data/turns.py) makes it: it writes only the start of each picture again, and does not encode the video again.
The app knows the checksum of each picture.
The decoder writes a picture in blocks of 32 bytes and 16 rows, not row by row. In one car, all pictures were correct with this method. If they are not, the app tries other heights. [view/chip.c](view/chip.c) sends the videos to the decoder
with the same messages as the software of the car. [view/chip_test.c](view/chip_test.c) does these steps:

1. It decodes the first video alone.
2. It decodes the common video, and examines which parts of its memory the decoder uses. If all pictures are correct, the app goes to step 8.
3. It decodes each video alone, and measures how much memory the decoder uses. If the two videos do not fit into the memory together, or if the decoder does not accept its part, the app gives the decoder a larger width for each video.
   In one car, the decoder kept fewer pictures when the size was larger. Thus it possibly uses less memory with a larger width.
4. It decodes the map alone, with only a part of the video memory.
5. It opens the two videos at the same time, and decodes one picture of each in turns.
6. If the memory is not sufficient for this, it finds the minimum memory for one video.
7. It examines if a second program can open the two drivers of the decoder.
8. It decodes the first video alone again, and measures the time to copy one picture.

The test stops if an answer takes more than one second, if you connect your iPhone, or if the camera or a call uses the screen.
The app writes two small files during the test. If the app stops suddenly, the next start tells you to restart the head unit. Version 0.1.10 also does this, if an earlier version stopped.

## Share your logs

You can send the logs of Stormbreaker to its developer.

1. Open Stormbreaker in full view. If CarPlay is open, tap the **Stormbreaker** icon in CarPlay.
2. Tap **Share your logs**.
3. Tap **Share**. The head unit must have an internet connection.
4. The screen shows the name of your car, for example FALCON. Make a note of this name.
5. When you write to us about the problem, tell us this name.

If you do not have an internet connection, connect a USB stick. Then tap **Save to USB**. Stormbreaker writes one text file into the folder
`Stormbreaker-logs` on the stick.

Stormbreaker sends this data:

* The logs of the last three runs, and the record of the last steps of Stormbreaker. They show what Stormbreaker did, when it did this, and where
  you touched the screen.
* Technical data of the driver display and of the home tile. For example, it shows how many pictures came, and what your iPhone answered about their size.
  Stormbreaker removes the hardware address of your iPhone.
* The names of the files in the data folder of Stormbreaker.
* A code that Stormbreaker calculates from the VIN of your car (SHA-256). The code of your car is always the same. Mjolnir uses the same code, thus your car has
  one name for the two apps. Stormbreaker does not send the VIN. But a person who has the code and tries many VINs can find the VIN of your car. If Stormbreaker cannot read the VIN, it uses a random number.
* The versions of Stormbreaker and of the head unit, the settings of Stormbreaker, and the type of the last problem.

The logs do not contain pictures, text or places from your iPhone. They contain the colors of a small number of points, to find problems with the
picture. If you typed in CarPlay, the touches can show what you typed.

Stormbreaker sends logs only when you tap **Share**. If you sent logs before, Stormbreaker asks the server for a message one time each day. It
then sends the code, the version of Stormbreaker and the type of the last problem, but no logs.

The message shows on the page of Stormbreaker. For example, it can tell you about a new version. To open Homebrew (SPAppstore) and update
Stormbreaker, tap **Update**. To see the message again on a different day, tap **Later**. If there is a message when you open Stormbreaker, CarPlay
opens after you tap **Later** or **OK**.

Only the developer of Stormbreaker can read the data. The server is from Cloudflare. It does not keep your internet address. If you want us to
remove your data, tell us the name of your car.

The server keeps the logs for a maximum of 90 days, and one line about each report for one year. It keeps the code and the name of your
car for one year after your last report. After that, the data stays in the backup of Cloudflare for 30 days.

To send logs or to ask for a message, Stormbreaker opens the firewall of the head unit. It opens TCP port 443 for secure connections and
UDP port 53 to find the address of its server. After that, it closes the firewall again.

## How to build and test the app

Install the tools:

```sh
pip install ziglang pillow "unicorn>=2" PySide6
```

| Command | Function |
|---|---|
| `python build.py` | Makes the package folder, `build/pkg`. |
| `python tests/test_package.py` | Examines the package. Run `tests/desk/build.sh` first. |
| `python tests/test_unit.py` | Runs the app in an ARM emulator. Run `tests/desk/build.sh` and `NEMFAKEGRAPH=1 python build.py` first. The tests that start with `resize` and `gauge`, and `dimresize`, also use the library of the car. The tests that start with `chip` use a simulated decoder. The tests that start with `second` use a simulated decoder and a simulated scaler, and FFmpeg is necessary. |
| `python tests/test_page.py` | Tests the page. |
| `python tests/walk_page.py` | Does random steps on the page and compares each state with the rules. |
| `python tests/pack_test.py` | Tests the code that makes the logs smaller. |
| `python tests/graph30.py` | Tests the code for the decoder and the video plane. |
| `python tests/turns_test.py` | Compares each picture of the common video with the same picture of its own video. FFmpeg is necessary. |
| `python tests/desk/test_desk.py` | Tests the code for `DiPO.exe` with the library of the car and a simulated iPhone. Run `tests/desk/build.sh` first. |
| `python tests/desk/mutate.py` | Puts errors into the code for `DiPO.exe`, one at a time. The tests must find them. |
| `python tests/break_resize.py` | Does the same with `view/resize.c`. |
| `python tests/break_dim.py` | Does the same with `view/dim.c`. |
| `python tests/break_gauge.py` | Does the same with the map between the gauges and with `view/keep.c`. |
| `python tests/break_chip.py` | Does the same with the video test. |
| `python tests/break_second.py` | Does the same with the smooth display. |
| `python tests/break_stay.py` | Does the same with the functions that keep the CarPlay page of the car closed after the reversing camera or a call. |
| `python tests/break_turns.py` | Does the same with the common video. |
| `python tests/break_report.py` | Does the same with the logs that you send, the messages and the page. |
| `python tests/data/make_map.py` | Makes the videos for the tests of the map. FFmpeg is necessary. |
| `python tests/data/make_chip.py` | Makes the three videos for the video test. FFmpeg is necessary. |

The `resize` tests and the tests in `tests/desk` use the file `DipoClient.dll` of the car. This repository does not include that file.

To use a new version of Mjolnir, run `python from_mjolnir.py <source of Mjolnir> <new folder>`. Then do all tests again.

[PORT-IHU30.md](PORT-IHU30.md) gives the results of Nemoplay in a car. [NOTICE.txt](NOTICE.txt) gives the licences and the credits. The licence of the app is the
[GPL 2.0](LICENSE). The licence of the build tools in `ihu/` is the [PolyForm Noncommercial License](ihu/LICENSE.md).
