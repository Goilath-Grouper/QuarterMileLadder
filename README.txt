QUARTER MILE LADDER for Unreal Engine 5.8 (Windows)

UPDATES
   When a new version is out, the game says so at the top of the menu. Press Update: a window downloads it, closes Unreal,
   puts the new files in, rebuilds the game (a few minutes) and opens it again. Your career, pictures and Saved\Plugins are kept.
   If the new version doesn't build, your old one is put back.
   Settings > Game > Updates checks by hand or turns the check at the start off.
   If the game won't start at all, close Unreal and double-click Update Game.bat in this folder.

UPDATING BY HAND (only from a version without the Updates setting)
   1. Close Unreal.
   2. RTX card? If DLSS and StreamlineNGXCommon are still in the project's Plugins folder, move them into Saved\Plugins.
   3. Delete the Source, Binaries and Plugins folders in your project. Leave the Saved folder alone.
   4. Copy everything from this zip into your project folder and let it merge and replace files.
   5. Double-click QuarterMileLadder.uproject and choose Yes when it asks to rebuild.

PLAYING WITHOUT OPENING UNREAL
   Double-click Play Game.bat. If the finished game is missing or older than the project, it offers to build it first.
   It can put a shortcut on your desktop, and it says when a new version is out. Unreal has to stay installed for building.
   It uses the same career as before.

SHARING THE GAME WITH OTHERS
   1. Open the project, press Play once to check that it works, then close Unreal.
   2. Double-click Share Game.bat. It builds a finished game without the source code: 20 minutes or more the first time.
   3. Try it from Saved\Share\Build\Quarter Mile Ladder.
   4. Post QuarterMileLadder-Windows.zip and latest.json (both in Saved\Share) as a release on the players' GitHub page.
      Share Game can open that page for you. Players' copies then offer the new version by themselves.
   The page is set in Updater\Share\repo.txt. It has to be public. The page with the source code does not.

NEW IN VERSION 1.4.0
   Play Game.bat plays the finished game without opening Unreal.
   New smoke: burnouts, engine smoke, and tire smoke and dust in the open world.
   Settings > Graphics: Effects (smoke, dust and sparks), Draw distance (open world) and a fourth shadow level, Ultra.
   Sharper shadows. The old "Effects" setting is now called Light effects.

NEW IN VERSION 1.3.0
   Cars, engines, parts, sponsors and shop signs that echoed real makes or products have invented names now. Your career
   keeps everything you own: only the names change. The Cloudcutter lost its long nose and tall wing.
   The town draws much less at once, so it should run faster.
   Three roads lead to the airport: two from town and one from the end of the drag strip, with a street joining them.
   Share Game checks that both files really are on the release page.

NEW IN VERSION 1.2.0
   Share Game makes a version that other people can play without Unreal.

NEW IN VERSION 1.1.0
   The game can update itself (see UPDATES).
   Sponsor races (Racing tab, fame 70 and up): eight timed events on the sponsors' own drag strip and three circuits.
   A medal in one opens the next.
   Career games: every career has its own small game at every rank. Doing well pays more and lowers the risk on illegal jobs.
   A poor shift does not count toward a promotion.
   Engine room (Garage > Parts and swaps > Engines): the engine you take out keeps its upgrades, materials and tuning, and waits
   on a stand. Fit it to any car, or sell it. The car it came from needs its engine upgrades again.
   Bikes and quads (Dealer > New cars > Bikes and Quads): the Grasshopper 450, the Shrike 1000, the Drover V-Twin 1900,
   and two four wheelers, the Hornwasp 250 Two-Stroke and the Mudlark 700 Four-Stroke.
   The island: a banked speedway, a large airport on the south side and Central Park, all open to drive around.
   Dancers in swimwear along the drag strips.
   Plugins can now live in Saved\Plugins.

YOUR SAVE
   Documents\Quarter Mile Ladder\Career.sav holds your career and settings. Copy that file to back it up.
   The old copy in Saved\SaveGames is renamed to .sav.backup. If Windows blocks the game from writing to Documents,
   it keeps saving in Saved\SaveGames instead.

1. INSTALL UNREAL
   Get the Epic Games Launcher from unrealengine.com. Under Unreal Engine, use the version menu to pick 5.8, then Install.

2. INSTALL VISUAL STUDIO (Community is the free edition)
   Use Visual Studio 2026, or 2022 version 17.14 or later. In its installer tick these workloads:
     - .NET desktop development
     - Desktop development with C++
     - .NET Multi-platform App UI development
     - Game development with C++
   On the right, under "Game development with C++", also tick:
     - C++ profiling tools
     - C++ AddressSanitizer
     - a Windows 10 or 11 SDK (10.0.22621 or newer)
     - Unreal Engine installer
   Restart the computer when it finishes.

3. OPEN THE GAME
   Unzip the folder somewhere short, such as C:\Games. Double-click QuarterMileLadder.uproject.
   Unreal says the game's modules are missing and asks to rebuild them. Choose Yes and wait.
   The first start is slow while Unreal prepares its shaders.

4. PLAY
   The level looks empty until you press Play. That is normal: the game builds everything itself.

CONTROLS (change any of them under Settings > Keys; controller buttons work too)
   Drag race: hold Space in the countdown and keep the needle in the green. Up arrow or left Shift shifts in the green.
   Down arrow or left Ctrl shifts down. P opens the parachute, if the car has one.
   N is nitrous. Left and right arrows (or A and D) steer. Crossing the center line is a DNF.
   Before each drag race, hold gas to heat the tires and let go in the green. You can turn this off under Settings > Game.
   Underground and town: arrows or W A S D drive, Space or N is nitrous. In town, E goes into the shop you stopped at.
   C changes the camera. Enter skips the intro.
   The on-screen pedals and shifter can be moved or turned off under Settings > Game. Brightness is under Settings > Graphics.

DRIVING AROUND TOWN
   World > pick a place > Drive there. Follow the tall blue light and stop in the ring outside the shop.
   Every car in town can be wrecked, yours included. Hard hits dent it and tear parts off, and a wreck means a tow bill.
   Police patrol the streets. Speeding past them or hitting things in front of them gets you chased. Get out of sight for a while
   to lose them. If they box you in and you stop, you are fined, and serious chases end in jail.
   Quick travel skips the drive and costs half an hour. Driving yourself takes no time off the day.

UNDERGROUND RACES
   Circuits: first across the line after the last lap. Elimination: whoever is last at the end of each lap is out.
   Takedown: wreck every rival within two and a half minutes. More of them open up as you level up.

LOOKS, SOUND AND PHOTOS
   Garage: Body parts, Paint, Wheels and Vinyls. Blowers need a supercharged engine. Each car takes up to 10 vinyls.
   Hold "Rev it" on the car card to hear the engine. Exhaust, camshaft, engine size and boost all change the sound.
   Settings > Sound has separate volumes for engines, music and effects.
   Photo: drag to look around, right-drag to slide, wheel to zoom. Pictures are saved without the menus.

LIFE OFF THE TRACK
   Races, trips, dates and jobs use up the hours in your day. "Go to bed" at the top starts the next one.
   Eat and drink in town (World), buy a home and furniture (Life) for longer days and better sleep, and watch your mood.
   Mood under 10 for ten days in a row ends the game.
   Career shifts: use the mouse or touch, or the arrow keys, Space and the number keys. Leaving early pays for what you did.
   Picking a lock: press Space, Enter or SET PIN while the marker is in the green.
   Quitting in the middle of a wager or tournament race counts as a loss.
   Hard crashes can tear off doors, the hood, the trunk lid and wheels. Repair the car to put them back.
   You can't race with a wheel missing.

SLOW COMPUTER?
   Settings > Graphics > Low. Turn on the frame rate counter to see what each option gains you.

NVIDIA DLSS (RTX graphics cards only)
   The game loads plugins from Saved\Plugins in the project folder. Put two folders from NVIDIA's DLSS plugin for Unreal 5.8 there:
   DLSS and StreamlineNGXCommon. Restart Unreal, then pick Settings > Graphics > Upscaler > NVIDIA DLSS and a render resolution.
   The plugin has to be made for the Unreal version you use. Keep one copy only: two copies of the same plugin clash.
   On other graphics cards the button stays grey and the game works as before. Frame generation is not used.
   NVIDIA's license lets you share a finished, packaged game with DLSS in it, but not the plugin files themselves.

IF THE REBUILD FAILS
   Open Saved\Logs\QuarterMileLadder.log if it exists. Otherwise right-click QuarterMileLadder.uproject,
   choose "Generate Visual Studio project files", open QuarterMileLadder.sln and choose Build > Build Solution.
   Copy the first line that contains the word "error" and send it to Claude.

IF EVERYTHING LOOKS FLAT
   The materials are made the first time the project opens. Close Unreal, open the project again, then press Play.

THE DRAG STRIP ANNOUNCER
   He talks over the loudspeakers with a recorded voice that comes with the game, and his words are shown on screen.
   Settings, Sound, Track announcer sets how loud he is; 0 turns off the voice and the captions.

THE MAHOGANY CAR
   Mahogany Duchess '62: every panel, wheel and fitting is wood. Buy it from the Original dealer lot
   (level 6, after the first boss). Paint choices do not change it; your vinyls keep their colours.

CREDITS
   The people start from a free model made by others. See Credits.txt.
