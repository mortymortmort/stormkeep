# Nordlys

Full-screen CarPlay **and your iPhone's map between the gauges**, on a Volvo with the older Sensus head unit (**IHU 3.0**). Tested on a 2017 XC90.

Nordlys (Norwegian for *northern lights*, called Storm Keep before 0.2.0) is a changed version of [mazzarin's Stormbreaker](https://github.com/mazzarin/sensus-apps) 0.1.10. It has its own app number, so **it installs next to the original** and does not replace it.

> [!CAUTION]
> This is unofficial test software, and you use it at your own risk. Try each new version while parked. Before you drive, check that the reversing camera still comes up. If it does not, close the app, restart the head unit, and do not drive with it.

## What it does

| Feature | What it does | Seen in a car |
|---|---|---|
| CarPlay in full view | 748 × 856 pixels, not the car's 748 × 480 | Yes |
| Driver map | Maps from your iPhone between the gauges | Yes |
| Keep driver map on | The map starts with the app, and comes back by itself if it stops. Called "Start map with the car" before 0.6.0 | Not confirmed |
| Open with the car | Since 0.6.0. The head unit opens Nordlys about 75 seconds after you start the car, with CarPlay and the driver map. Off at first | Not yet on a 3.0. The same way works in another app on a 3.2 |
| Sound | Since 0.10.0. Tone, width and even volume for CarPlay's music | Not yet |
| Page | Since 0.8.0. Four large tiles, one button for CarPlay, one status line, and settings in four tabs | Not yet |
| Song on driver map | Since 0.7.0. Song, artist and time below the driver map | Yes |
| Settings are kept | View, arrival time, compass, icon bar and light or dark stay as you left them after a restart. Since 0.4.0 | Not confirmed |
| High resolution | Since 0.6.0. CarPlay sends 940 × 1080 pixels, with smaller writing and more room, as in Mjolnir. Together with the driver map since 0.8.0 | Not here with the driver map. CarPlay alone: yes in the Mjolnir author's car |
| Map speed | 15 to 25 by the processor, 30 and 60 by the video chip | **31 a second seen** with 0.4.0 at 60: all that the iPhone sent |
| Smoother CarPlay | Called Solvind here: the "Odinforce" drawing of Mjolnir. It is off at first | Not confirmed here. In the Mjolnir author's car: about 55 pictures a second while scrolling, not 30 |
| Size button | Your iPhone's own two-arrow button for a smaller or larger CarPlay. It cannot be on together with the driver map | Yes |
| Live numbers | The page shows how many pictures a second the map and CarPlay really get | Not yet |
| Back after a phone call | Full view and CarPlay come back by themselves after a call | Not yet |

## Install

1. In Homebrew on the car's screen, open **Repositories**, tap **Add repository**, and enter `mortymortmort/Nordlys`.
2. Install **Nordlys** (northern lights). If Storm Keep is installed, Homebrew warns that both have the same ID. Tap **Replace**: only Storm Keep goes, with its settings.
3. Restart the head unit.

Leave **Stormbreaker Keep** (blue axe) alone. It is an old version that takes the place of the original Stormbreaker.

Only one of these apps can run at a time: Nordlys, Stormbreaker, Mjolnir or Nemoplay. Close the others first.

## First start

1. Show the car's own map between the gauges.
2. Open Nordlys and turn on **Driver map**.
3. Connect your iPhone. If it is connected already, unplug it and plug it in again. CarPlay opens by itself.

**Map speed** and **Large text** count from the next time that you turn the driver map on *and* connect the iPhone again. **Smoother CarPlay** counts from the next time that you open CarPlay.

## What was changed

**0.23.0, the beta** (on the branches `beta` and `more-fps`. No car has run it)
- **Skipped songs.** A driver skipped songs, and the player went on with the one before (2 January 2027). If a song is skipped while its cover is still on the way, the car's CarPlay program empties the place of the *new* song. The app looked four times a second and could miss its name. Now it looks about 60 times a second while a song changes. If a name is gone all the same, the player says "Music" and not the song before.
- **Album art.** The player shows the song's cover, in Line, Pill and Card. The car already gets it from the iPhone for its own media page; the app only reads it there, and nothing of it is kept or written into the log. JPEG only. Until it comes, and for a song without one, all is as before. It is in Settings, Display, Song line, and on at first. **Whether this iPhone sends covers to the car is not known yet**: the line "PLAYER" in Show report says what became of it.
- **The player stays.** It could go after some songs, or after the iPhone was connected again, as the car does not know then whether something plays. Now it stays for 10 minutes, unless the sound is the car's.
- **What the car says** (range, trip, road, G-force, tires) was seen only while no music played. Now it also comes for 7 seconds every 20 seconds during music, if one of them is on. "Also while music plays" turns that off. Show report has a line "CAR".
- New song pop-up is under Extras now.

**0.22.2**
- **Line, Pill or Card turns the song line on**, if it was off. Until now a design could be chosen and nothing was seen of it (2 January 2027).
- **Smoothest stays chosen.** If the video chips turned the map down, the processor drew the large picture that was meant for them, at 12 to 19 a second, and the app took the choice from 60 back to 30 for good. In the car where this was seen (2 January 2027) the map came in 720 x 432, so Directions and text was on Small. Whether the chips do not take that size is not known yet. With Normal the chance is best.
- **Test 60** ends at once if the chips are off, and says what to do, instead of "it did not work" after 90 seconds.
- **Show report** has a line "CHIPS" now: whether they draw the map, and if not, why. It is kept over a restart.
- **Show report** has a line "PLAYER": whether the song line is on, which design is in use, whether the iPhone plays and the car has a song, and whether the player is drawn. It does not say what is played.

**0.22.1**
- **The sound is as loud as the original now.** A driver heard that his music was better with a tone, but not as loud (2 January 2027). Until now all of the music was turned down to make room for what a tone raises: by 1 to 4 dB, and by 7 dB with Even volume. Each profile is matched to the music as it came, by the measure that broadcasters use (ITU-R BS.1770). Songs that are mastered as loud as can be may still come out 1 to 3 dB softer with much bass, as the limiter keeps them clean.
- **Loudness:** Normal, Loud (3 dB more) and Louder (5 dB more). It works with every profile, also with Flat.
- Bass and Deep bass raise a little less than before, so that the limiter has less to do.

**0.22.0**
- **Sound profiles** for CarPlay's music (Settings, Sound): Studio, Signature, Stage, Concert, Deep bass and Night, beside the five there were. Width and even volume go with a profile, and can be changed after it.
- **My EQ:** five bands of your own, 80 Hz to 9 kHz, 6 dB up or down. The limiter keeps the loudest from being cut off.
- They are made by taste and by what is known of sound in a car, and were not measured in one. They are not the sound of Bowers & Wilkins or of any other maker, and nothing in the car's amplifier or its configuration is changed. Radio and Bluetooth are not touched.

**0.21.0**
- **Three designs for the player on the driver display** (Settings, Look, Driver display, Song): **Line**, as before; **Pill**, narrower and round, with a ring that fills up as the song goes on; **Card**, with the song in one row, who it is by in the next, and a square with the song's first letter, as the car has no cover. All colours and styles, calls, warnings and the car's information work with each.
  - The map can be seen beside the round ends.
  - iOS shows an arrival time only if 327 rows of the map are free. So the card is 44 rows high and not more, and the iPhone may use 8 more rows at the top. It hears of that when it connects, so connect it again after choosing Card.
- "Line above the map" is called "Player above the map" now.
- This beta also has all of stable 0.20.0.

**0.19.1** (on the branches `beta` and `more-fps`. No car has run it)
- **For a head unit that froze after the iPhone was disconnected** (one car, 31 December 2026, with a beta; the cause is not proven).
  - A mistake in closing is gone: if the driver map was just being drawn when the iPhone went, and the drawing took long, the video decoder could be given back while it was still running. This correction is from Stormbreaker 0.3.1.
  - If a run ends badly while the display passes over the fourth bytes (the faster map, since 0.16.0), this version does without that from then on. A driver's head unit restarted twice with the same method in Stormbreaker, and nobody knows yet whether it was the reason.
  - The same for Smoother CarPlay together with the driver map (since 0.18.0): after one bad end this version has only the map.
- **Show report** says "LAST RUN ENDED BADLY", with what Nordlys did last.

**0.19.0** (on the branches `beta` and `more-fps`. No car has run it)
- **Wireless adapters and the driver map.** The car now says of what type its second screen is. Without that, an Ottocast U2-Air on an IHU 3.0 did not get past its own page while a map was offered; with it CarPlay and the map came, in a 2018 S90 (BlazingUFO, proposal 12 for CarPlay Core; ppftt found the same with a Carlinkit Mini Ultra 3 on a 3.2, proposal 11). In Nordlys no car has tried it.
- **Directions and text** in five sizes, in Settings, Map: Small, Normal, Medium, Large, Extra large. It counts from the next connection. The iPhone gets more or fewer dots for the same place, so the turn, the street names and the arrival time are all of that size. The extra pictures for 60 a second come only with Normal. If the video chips do not take a size, Normal comes back by itself.
- **What the car says**, on the line (Settings, Look, Driver display, Car), all off at first: this trip; compass, height and slope; G-force; tire pressures; and warnings for an open door, a low tire and low fuel. A **speed alert** at a speed of your own, by GPS. It does not know the road's limit. All of it also while music plays, if you like.
  - It is read from the unit as Stormbreaker 0.3.1 does it. Of the GPS receiver only speed, direction and height are used. The place is not kept and not written down, and a crash is noted without memory while it runs.
  - The tire warning is a guess from the four values: 20 % below the fullest one, or below 26 psi. Your car's own warning is the one that counts.
- **The line**: above the map, darker from 7 PM to 7 AM, another colour for each song, and a greeting with your range.
- With Large text the speed gauge counted a picture that was shown twice as an extra one. Not any more.

**0.18.0, the beta** (on the branches `beta` and `more-fps`. No car has run it)
- **Smoother CarPlay works together with the driver map.** Until 0.17.0 it rested while the video chips drew the map, so the middle screen stayed at 30 or less (29 in a car). Now the map comes first, and some 20 seconds later Smoother CarPlay begins. It is off until you turn it on, in Settings, CarPlay. If the pictures pile up it goes off again. That both work together is as in Stormbreaker 0.3.1, and is not confirmed in a car.
- **High resolution together with the driver map: a mistake is gone.** While it is turned on, CarPlay's picture has the new size for a moment and the map still the old one. Nordlys took that for a decoder that cannot do both, and gave one of them up for good. Now it waits until the iPhone has connected again. In Stormbreaker both have worked together in one car. In Nordlys this is not confirmed.
- **Test 60 can work now.** The chips draw the map only while CarPlay is on the middle screen, and the button is on a page of Nordlys, so it always said "Show the map first". Now a tap goes back to CarPlay, the test begins by itself after some seconds, and the result is on the driver display.
- **Show report** begins with how it went the last time that CarPlay was on the screen, and not only with what is so while you read it.

**0.17.0** (in a car on 31 December 2026: the map with 31 pictures a second from the iPhone, 19 shown while a page of Nordlys was open)
- **The song line comes back after you connect the iPhone again.** Sometimes it was gone until the next song. The car empties the name when the iPhone goes, and its own CarPlay program passes over the first song that it is told after each new connection. Now the song from before stays on the line, without a time, or the line says "Music". The next song is right again.
- **Save settings**, at the top of Settings. Each choice was always kept at once. This writes all of them again, reads them back, and says "Saved" or "Not saved". They are also safe now if the car goes off in the middle of the writing.
- The map speed gauge can be seen on each colour.

**0.16.0** (never published: 0.17.0 has all of it)
- **The most likely reason for 30 on the driver map is out of the way.** The video chip leaves one of the four bytes of each dot empty, in each of six cars whose logs mazzarin has read, and to set it for each picture took the processor 35 to 40 ms. Now the display is told not to look at that byte. This is his "Faster DIM" from Stormbreaker 0.3.1, which ran in a car on 30 December. It is watched for five seconds first. If the car wants it back, it is given back, and it is never tried again with this version. The car's setting is put back when the map ends, when the app breaks, or at its next start.
- **Mirror CarPlay** (Settings, Look, Driver display). The driver display shows the upper, middle or lower part of CarPlay itself, so also Waze or Google Maps, at CarPlay's own speed. On a PC: 58 a second.
- **Driver map first** (Settings, CarPlay), on at first. If High resolution and the map are too much together, High resolution goes. Before, the map went down to 15 to 25 a second.
- **Song line**: a progress bar, and what comes next in the last 10 seconds. The car is told neither how long a song is nor which one follows. So Nordlys learns both by listening, and shows them **from the second time** that you hear a song. The next song has a name only while a list plays in the order that it knows; otherwise it says "Next song in 0:08". What it has learned stays in the car, and one tap forgets it. Changes fade over softly.
- **Themes**: eight colours for the app and the line, and three styles for the line: dark, light, or the colour itself.
- **Also for the driver display**: a gauge for the map's pictures a second, range and fuel use while no music plays, a word after each two hours, and the song only when it changes. All of it can be turned off.
- Nothing of this changes Volvo's own screens or the gauges. Your car has four themes of its own for those: Settings, My Car, Displays, Display Themes.

**0.15.0** (on the branch `more-fps` only. 0.14.0 still showed 30 a second in a car)
- **More that could hold the driver map at 30, without a word about it:**
  - If the video chip leaves the fourth byte of each dot empty (the car's own map would show through), Nordlys made no pictures of its own at all. Now it sets those bytes itself, in the quicker of two ways, which it measures in your car.
  - **Smoothest** counts at once, and not from the next connection, as long as the map was already at 30 or 60.
  - If the unit is too slow for a moment, or the map fails twice, the extra pictures pause and come back. Before, they stayed off, or the map speed went back to 30 for good.
  - The page says why there are no extra ones also with High resolution.
- **Test 60 pictures a second**, in Settings, Car, Show report. For 8 seconds the map moves up and down by itself, in a parked car too. It shows how many pictures a second your display gets, whatever the iPhone sends. The report below it is for a photo.

**0.14.0** (on the branch `more-fps` only, no car has run it)
- **Why the driver map stayed at 30, and what is different.** Nordlys draws pictures of its own between the 30 a second that the iPhone sends. On a tilted (3D) map that came through video compression it could not tell how the map moves, and drew few or none. The way it looks for the movement is new: it keeps the horizon it has found, remembers the car's speed, and goes on where there is little to see.
  - On a PC, with drives that were drawn for this and compressed as an iPhone does it: 60 a second on a fast road, 59 on a winding one, 57 with a poor picture, 54 around a corner, 47 with a stop at a light. 0.13.0 had 57, 49, 43, 35 and 43. It is still less in very slow driving, about 38, as the map moves by less than a dot for each refresh.
  - One comparison that goes wrong does not turn these pictures off for this version any more. It takes three in one run, and the next start tries again.
- **Wireless adapters**: Nordlys stays open when an iPhone connects through one. It first gives the screen back and takes it again a second later, and then the car's own page came. This is mazzarin's work in Mjolnir 0.1.33 (GPL-3.0), with its tests. CarPlay *without* an adapter or a cable does not work yet.
- **Who is calling**, on the driver map, in the place of the song line: the name from your contacts or the number, and how long the call takes. In Settings, Look. Everybody in the car can read it, so you can turn it off. Names and numbers are never written into the logs.
- **New song pop-up**: the song line lights up for a moment when a new song begins. In Settings, Look.

**0.13.0** (on the branch `more-fps` only, no car has run it)
- **CarPlay comes back after a phone call in more cases.** Drivers had to open it by hand. Nordlys forgot that CarPlay was in use when the iPhone gave the screen to the car a moment before the call was known, opened nothing if the car stayed in full view, and gave up after 5 seconds if the car was slow. Now it remembers for 8 seconds, looks after both full view and CarPlay for 15 seconds after the call, and opens CarPlay with the next connection if the iPhone went with the call. If you closed CarPlay yourself, it stays closed.

**0.12.0** (on the branch `more-fps` only, no car has run it)
- **The driver map gets nearer to 60 pictures a second** with the map speed **Smoothest**. The iPhone's Maps still sends about 30; Nordlys makes the others. On a PC, with a drawn map: 58 to 60 on a straight road and in curves (0.11.1: 45 to 58), 48 to 58 in sharp turns. In town, where the map moves by less than a dot for each refresh, about 50.
  - One picture that cannot be told does not make Nordlys forget how the map moves.
  - Pictures are placed for the moment when they are shown, not when they are drawn, so the map moves evenly.
  - A flat map is not taken for a tilted one any more, and the edge of the card with the next turn is not carried off with the map.
  - The moments are counted in steps of 16 2/3 ms, as the display has them, and not of 17.
- **The song's line stays right.** The car keeps the last five songs, and uses each place again after some 20 minutes. Nordlys could read a name while it was written over. Now a song counts when it was read twice the same.
- **Show report**, in Settings, Car: what matters of the log on one page, for a photo. No USB stick, and nothing leaves the car.

**0.11.1** (on the branch `top-speed` only, no car has run it)
- **High resolution finds its way by itself.** In 0.9.2 to 0.11.0 the iPhone was not connected again for the next step, as its size was thought to be right: nothing happened until you took the cable out.
- **Reconnect iPhone**, a new key in Settings, Car: what you changed counts the next time that CarPlay opens, without the cable, if your car can do that.

**0.11.0** (on the branch `top-speed` only, no car has run it)
- **High resolution with the driver map has one more step.** First both videos have 940 × 1080. If no map comes within 25 seconds, or the chip cannot keep up, both get **880 × 1008**: whole blocks for the chip, and 15 % less memory for each picture. After that the processor draws the map beside the full High resolution, and only then High resolution goes off. What works is remembered. Choose a **Map speed** to try all of it again.
- **CarPlay's pictures are timed right while the map is on.** The map's pictures were counted as CarPlay's. The correction is mazzarin's, from Stormbreaker 0.1.14.
- **No smeared map.** On a fast road, when the iPhone sends few pictures, Nordlys makes none in between.
- If the chip uses the place of a picture that still waits, the newest one is shown (Stormbreaker 0.1.14). A log line that is full does not stop the app any more (found by alew3, CarPlay Core). After two crashes in a row with CarPlay up, Smoother CarPlay goes off (Stormbreaker 0.1.14). Head units with the CarPlay program of July 2018 are known, too (Stormbreaker 0.1.16).
- **Sound** needs less of the processor: next to nothing while it is off.
- Measured on a PC: with the iPhone's 31 pictures a second, 51 to 58 are shown, with all settings on. The iPhone's Maps draws 30 a second at most, and the display shows 60 at most.

**0.10.0** (on the branch `sound` only, no car has run it)
- **Sound**, a new tab in the settings, for CarPlay's music only. **Tone**: Flat, Bass, Warm, Voice or Bright. **Width**: Off, Wide or Extra wide, which spreads what differs between left and right and adds a little room; voices in the middle and mono stay as they are. It is not real surround sound: CarPlay hands over two channels. **Even volume** brings loud and quiet parts closer.
- All of it is off at first, and then nothing is changed. A limiter keeps it from clipping. Measured on a PC: noise and distortion at -93 dB, which is what 16 bits with dither can have.
- Calls, Siri and the voice of the directions are not touched. If CarPlay ends soon after music has begun with it the first time, it goes off by itself.
- **The driver map is faster with High resolution**: with both videos in the chip there are pictures in between again, and by the processor it begins with 25 a second, not 15. It goes down by itself if that is too much.

**0.9.2** (on the branch `high-res` only, no car has run it)
- **High resolution with the driver map, another way.** Until now the unit's video chip had to take both large videos, and in a car that brought no map. If it fails again, Nordlys leaves the chip to CarPlay alone and lets the processor draw the driver map, in the small picture with 15 a second, as it was before 0.4.0. High resolution stays on. Nordlys remembers that, until you choose a **Map speed** again.
- Only if that brings no map either, High resolution goes off by itself.

**0.9.1** (on the branch `arrival-time` only, no car has run it)
- **Arrival time and miles**: they were not there in a car, with the song line at the very bottom either, so it did not cover them. Until now the iPhone was told to put the turn at the top. Now iOS finds the place, as in klusekP's SensusCarPlay, and a little more room is free for it. **Turn and arrival** in the tab **Map** changes that at once: Automatic, Top, Left or Right.
- **High resolution and the driver map**: in a car the map did not come with it, with 0.9.0 either. Now the map gets 30 pictures a second with it, not 60, which is less work for the video chip. If the map does not come within 25 seconds after CarPlay, High resolution goes off by itself, and the map comes in the usual size.

**0.9.0** (on the branch `wireless` only. In a car the song line is at its new place)
- **Wireless check**, in the tab **Car**. CarPlay without a cable does not work yet. This finds out whether it can: for ten minutes Nordlys has a small page that you open in Safari on the iPhone, over the car's own Wi-Fi hotspot. If the page opens, the hotspot lets the iPhone through to the head unit, and the page measures how fast.
- It tries the addresses that the unit has, and one of its own. On a 3.2 a computer got through while the car had its internet over Bluetooth, and an iPhone did not (klusekP). That was the iPhone that gave the internet, and the address was one of its own network. The extra address is in nobody's network.
- Afterwards the firewall's rule, the address and the page are gone. The firewall's structures are from klusekP's SensusCarPlay (GPL-3.0).
- Everything in 0.8.1.

**0.8.1** (on the branch `clean-look` only, no car has run it)
- **Correction: the song line went away after some minutes.** The car's own program sometimes empties a song's place while it plays, for example when its cover does not arrive whole. The line now stays for as long as the iPhone plays.
- **Correction: the time was 3 to 4 seconds behind.** The car hears of a new song late, so the count begins at 3 seconds. That is an estimate from one car.

**0.8.0** (on the branch `clean-look` only, no car has run it)
- **Correction: the driver map was lost with High resolution.** The video chip takes CarPlay and the map in one size only. When High resolution was turned on while the map was on, the map kept the smaller size, and the chip refused both. Now the map begins anew in the new size.
- **Correction: the driver map did not come back after a short drive.** Turning the car off within a minute of the map's start was taken for a crash, so the next start left it off and went back to 15 pictures a second. Now that takes two in a row.
- **Correction: the song line lay over the arrival time and the miles.** It is slimmer and at the very bottom now, and the map begins anew when the line is turned on or off, so that the iPhone hears at its next connection which room is free.
- If the map at 60 fails again and again, it goes on without the extra pictures of Nordlys.
- **New page**: four tiles, which open their settings when you hold them, one button that says what comes next, and a status line that you can tap for the reason. The settings are in four tabs: Map, CarPlay, Look and Car. The Map tab shows a drawing of the driver display. The speeds are called Smooth, Smoother and Smoothest.
- **Less storage**: the installed app is 2.4 MB, not 3.8 MB. Logs take 6 MB at most in the app's own folder, not 36 MB. **Clear old logs** in the tab **Car** deletes all but those of this run.

**0.7.0** (on the branch `mini-player` only. Seen in a car: the driver map, the turn and the song line work. Not with High resolution, see 0.8.0)
- **Song on driver map**, on the page **More**, off at first. A line below the driver map shows the song, the artist and how long it has played. The title and artist are read where the car's own CarPlay program keeps them for the car's media page, and nothing is written there. That program is not told the time, so Nordlys counts it: it shows from the first song that begins while Nordlys is open, and does not notice a jump within a song. Letters of European languages only.
- **High resolution and Map speed 30 or 60 together.** The video chip now takes both pictures in the finer size. CarPlay itself is then asked for 30 pictures a second, so that the chip can keep up. If it cannot, the processor draws the map with 15, as in 0.6.0.
- Everything in 0.6.0.

**0.6.0** (on the branch `auto-start` only, no car has run it)
- **Open with the car**, on the page **More**. The head unit starts a small program, `NordlysStart.exe`, which asks it to open Nordlys once the home screen is up, never over the reversing camera or a call. The way is klusekP's (SensusCarPlay) and aaayd's (SPAppstore). It is careful: that program first takes itself off the list and comes back on it only when Nordlys has really opened. After two bad starts it turns itself off. A file on a USB stick with a name that begins with `Nordlys-off` turns it off as well.
- An iPhone that was connected before Nordlys opened gets the driver map without its cable being pulled, if it takes the reconnection.
- The driver map goes on after the car's own CarPlay program has restarted.
- **High resolution**, as in Mjolnir 0.1.26 and newer.
- **Extra pictures at 60**: looking at each picture takes much less time, a slow unit looks at half of it instead of giving up, and the page says why there are no extra ones just now.
- The reversing camera correction of Stormbreaker 0.1.14.
- **Wireless CarPlay does not work yet**, and this version does not have it. On a 3.2, klusekP's app gets as far as the iPhone joining the car's hotspot, from where it does not reach the head unit. **Save logs to USB** now also notes what your 3.0 has for it, without addresses, names or passwords. A wireless adapter is the way for now.

**0.5.0** (on the branch `more-features` only, no car has run it)
- **Map speed 60** makes pictures of its own between those of the iPhone. An iPhone sends about 26 of its map in a second. The app measures how the map moves, flat or tilted, and has the head unit's scaler draw the newest picture again, moved on to where the map is by then. The card with the next turn and the arrow stay where they are. On the computer: 48 to 56 a second on straight roads and in bends that are wide, and only the iPhone's own in turns. Before it goes on with that, the app compares its first pictures with the iPhone's, dot by dot. If they are not right, or if it takes too long, it stops by itself.
- A third picture in the memory that the app borrows for the driver display, so that up to 58 a second fit in.
- New page **More**: **Pinch to zoom** and **CarPlay on home screen** (both by mazzarin, Stormbreaker 0.1.11 to 0.1.13), a light menu, four accent colors, and **Save logs to USB**.

**0.4.0** (on the branch `smooth-map` only, no car has run it)
- **Map speed** has two new choices. **30** has the head unit's video chip decode and draw the driver map, by the method of mazzarin's Stormbreaker 0.1.13. If the chip refuses, the processor goes on with 15. **60** asks the iPhone for 60 as a trial, and has room for about 45 on the driver display. Apple Maps is not known to draw more than about 30 for a driver display.
- The log has a line with `SPEED`: how many pictures came, how many were shown, and how evenly.
- **Wireless adapters**: if one ends the connection each time that the map is offered, CarPlay goes on without the map, and the page says so.
- **Light or dark**: Auto, Light or Dark for CarPlay and the driver map together, by the command that the car itself uses. Auto follows the car. It works while Driver map or Size button is on.
- The view, the arrival time, the compass, the icon bar and light or dark are kept over a restart.
- The corrections of Stormbreaker 0.1.11 to 0.1.13 for the reversing camera and calls.

**0.3.1**
- The smoother way of drawing CarPlay is called **Solvind** here, the solar wind that makes the northern lights. It is Mjolnir's Odinforce, by mazzarin.

**0.3.0**
- A new look: the northern lights behind the page, and in the buttons.
- The space below a small CarPlay belongs to Nordlys now, with a key for the large size and one for the menu. It was black before. No car has confirmed this yet. It can be turned off (**Fill the space below**).

**0.2.0**
- A new name and a new icon. Nothing else is different from 0.1.10-look5.

**0.1.10-look5**
- After a phone call, full view and CarPlay should come back by themselves. No car has confirmed it yet.
- **Driver map shows**: "Map and turn" should work again after "Turn only". No car has confirmed it yet.

**0.1.10-look4**
- The page shows the real pictures a second, and whether Smoother CarPlay was active.

**0.1.10-look3**
- An app of its own: a new number, name, icon, folder and log.
- This is the first version that ran in a car.

**0.1.10-look1 and look2**
- A simpler page with one large CarPlay button and a settings page, in a modern font (DM Sans).
- The iPhone's size button is back.

**0.1.10-keep2 and keep3**
- The driver map can stay on: after a failure it comes back in 5 to 60 seconds, and CarPlay stays open.
- The newer picture code and Odinforce came over from Mjolnir 0.1.25.
- Map speed: 15, 20 or 25.

## How it is tested

GitHub builds each version and publishes it only if these tests pass:

- the app itself in an ARM emulator: 370 scenarios, with the reversing camera and phone calls;
- 999 checks of the page and its buttons;
- 93 checks of the rules for the map, its speed and the size button;
- the video and drawing code, as x86 and as ARM code.

157 more scenarios need a file of Volvo's that cannot be published, so they do not run. They are about the driver map and the size button. A computer also cannot show how the car itself reacts.

## If something goes wrong

Close the app, unplug the iPhone and restart the head unit. The log is in `\HDD3\homebrew\logs\Nordlys`. In Homebrew, tap the **ⓘ** and then **Save to USB**. The log has technical data of your car, so do not post it in public.

## Branches

- `main`: the list that Homebrew reads. Its `src/` is the older 0.1.10-keep3.
- `new-look`: the source of Nordlys, in `src/`.
- `ci-logs-…`: the logs of the tests.

## Licence and credits

GPL-2.0, see `LICENSE`, and `NOTICE.txt` and `licenses` in `src/`.

Stormbreaker and Mjolnir are by **mazzarin**, with work by kaamo5, Nemoview, Lystic317, aaayd, Salru13, nis057489, sls13n, OpenIHU and FFmpeg. The way back to the map with the turn uses what [mib2q-carplay-rgi](https://github.com/luka-dev/mib2q-carplay-rgi) and [DiPlay](https://github.com/shihabal3amri/DiPlay) found out. The font is DM Sans (SIL Open Font License).

An AI (Claude) wrote the changes in this version, and most of the original code was written by AI as well. No relation to Volvo or Apple.
