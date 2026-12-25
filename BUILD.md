# Build Snazzikopia

This is an Unreal Engine 5.5 C++ source project. The game needs a native build on each target platform. The local launchers use your installed engine and toolchain. See [CI.md](CI.md) for automated checks and the separate GitHub workflow that uploads packaged games. New contributors can start with [AGENTS.md](AGENTS.md).

[Date Night](Previews/Date-Night.mp4) shows scripted play captured in Unreal at 1280 × 720 and 15 frames per second. Its soundtrack and effects were synced separately using local game audio. The [opening ticket](Previews/title.png) is a still from the Unreal viewport. For Jessica ends with the same Unreal sequence after an offline tour. The Ada and Cyclone clips are offline renders.

## Play on an Apple silicon Mac

1. Install **Unreal Engine 5.5** through Epic Games Launcher and the full **Xcode** app. Open Xcode once to finish setup. Epic lists Ventura 13.5 and Xcode 15.2 as minimums for this engine version, with Xcode 15.4 recommended. Check the [UE 5.5 Mac requirements](https://dev.epicgames.com/documentation/en-us/unreal-engine/macos-development-requirements-for-unreal-engine?application_version=5.5) for compatibility with the Mac.
2. Unpack the source into a writable folder. Close any editor session for this project.
3. Double-click **Build.command**. Its default engine location is `/Users/Shared/Epic Games/UE_5.5`. The first run compiles C++, prepares the material and audio assets, and opens the game in a standalone Unreal Editor window. Allow the first shader compilation to finish.
4. Watch the opening or skip to the ticket with **Enter**, a click or Xbox **A**. Choose **Start our date**. During play, use **H** for help. The [quickstart](README.md) covers the date, controls, battles, shop prices and saves.

If the archive lost its executable permissions, run `bash Build.command` from the project directory in Terminal. For a custom installation, set the path to the directory containing the `Engine` folder.

```bash
export UE_ROOT="/Volumes/Games/UE_5.5"
bash Build.command
```

## Make a native package

**Ending spoilers ahead.** The two house modes and the final playtest steps reveal the surprise. For a regular launch, use `bash Build.command` or `Build.bat`.

Run the following from the project folder on the target computer. Each command compiles the editor module and prepares the assets first. The default play command is convenient for development. For a gift that opens without the editor, use **package** and test the resulting build on the destination machine.

| Operation | macOS or Linux | Windows Command Prompt |
| --- | --- | --- |
| Launch the game | `bash Build.command` | `Build.bat` |
| Watch a live demo and take over | `bash Build.command demo` | `Build.bat demo` |
| Tour the updated streets with temporary saves | `bash Build.command streets` | `Build.bat streets` |
| Record the street tour | `bash Build.command streets-movie` | `Build.bat streets-movie` |
| Try the co-op finale in a temporary session | `bash Build.command house` | `Build.bat house` |
| Record the finale as game frames | `bash Build.command house-movie` | `Build.bat house-movie` |
| Record the demo as game frames | `bash Build.command movie` | `Build.bat movie` |
| Prepare for editing | `bash Build.command prepare` | `Build.bat prepare` |
| Run the startup check | `bash Build.command smoke` | `Build.bat smoke` |
| Create a Shipping package | `bash Build.command package` | `Build.bat package` |

The **demo** runs the game with scripted inputs, captures the Unreal viewport in `Saved/SnazzikopiaGameplay/` and then hands you control. It shows the opening, Brandy Library, the three shops, building, a Sunday Service drive, Raveesonic’s battle at the Bowery Ballroom, Ada and the Cyclone. Press **Escape** to take over early. The demo session skips reading and writing saves, even after you take over. Relaunch in normal play mode to keep changes.

**House** starts at the East Village invitation. Press **Escape** after Rob joins to build on the empty lot yourselves, or watch the cottage go up before taking over. This preview leaves the date and both build saves untouched. See [Build Together](Previews/Build-Together.mp4) and [Our First Home](Previews/Our-First-Home.png) for a preview of the ending.

**Movie** records the same demo at 15 simulation frames per second with sound off. It captures only the game viewport. Recording may run slower than real time. To make a clip, run this command with FFmpeg in the timestamped folder containing the numbered frames.

```bash
ffmpeg -framerate 15 -i frame-%05d.png -c:v libx264 -crf 17 -pix_fmt yuv420p -movflags +faststart Snazzikopia.mp4
```

To use the existing game music and effects, run `python3 tools/gameplay.py Saved/SnazzikopiaGameplay/<timestamp>` from the project folder, replacing the placeholder with your recorded directory name. Add `--invitation` to export just the first 23 seconds through the live title. For the separate **house-movie** recording, pass `--house`. Pass `--streets` with the frames from **streets-movie** to assemble [Streets](Previews/Streets.mp4). The tool uses FFmpeg and ffprobe to check every frame and the audio duration.

To remake **For Jessica**, run `python3 tools/reel.py --opening Saved/SnazzikopiaGameplay/<timestamp>` with a regular movie recording. It cuts Fleur’s walk, the handoff and the ticket into the 20-second city tour. The offline shots need Node.js, a C++17 compiler and FFmpeg. They draw the authored shapes without carving or paint, so fur markings are missing and eyes behind carved lids look shut. Use the game capture for close-ups. Pass `--frames Dist/tour` to reuse city shots between edits.

On a machine with limited memory, try `bash Build.command demo --compact` or `Build.bat demo --compact`. This requests a single C++ build action at a time, fewer shader workers and a 960 × 540 window. On Linux it also points temporary files at `Dist/native-tmp` on the project drive. You can use `--compact` with regular play as well.

Packaging uses [Unreal Automation Tool](https://dev.epicgames.com/documentation/en-us/unreal-engine/build-operations-cooking-packaging-deploying-and-running-projects-in-unreal-engine?application_version=5.5). Look in `Dist/` for the native archive. Keep the whole platform folder together. On Mac, open the resulting `.app`. On Windows, open the game `.exe`. On Linux, use the packaged launcher script. Signing and notarization for external distribution are separate from this local build.

## Handheld rendering

Use `bash Build.command play --handheld` on macOS or Linux or `Build.bat play --handheld` on Windows. In a package, add `-SnazHandheld` to the game executable or launcher. Linux players can open `PlayHandheld.sh` beside `Snazzikopia.sh` for a 1280 × 720 window. The handheld profile caps the game at 60 fps, uses a smaller internal image with full-resolution UI, casts shadows from a single cascade, and budgets nearby lights and distant ride updates. The open world, controls, shops and saves are shared between profiles. Computers with integrated Intel or AMD graphics start in this profile on their own. Add `-SnazStandard` to get the full picture there.

The [performance report](Notes/Performance.md) lists the measured frame times and test hardware. To measure a packaged game, run `python3 tools/profile.py /path/to/Snazzikopia.sh` with the appropriate launcher or game executable. Pass `--visible` to show the test or `--reverse` to reverse the order. It writes `Dist/profile.csv` after two uncapped passes in separate temporary save directories. The route stops at five places, then runs through the streets and fights a duel. The test warms each area for 32 frames and samples 90 real frame intervals. Component, vertex and triangle totals count every resident mesh at full detail, including hidden ones. The draw and primitive columns count what was really drawn. For a quick look at the uncooked project, `python3 tools/profile.py --editor --mode handheld` takes about a minute.

Nintendo Switch 2 deployment requires the [approved console tools and engine source](https://dev.epicgames.com/community/learning/knowledge-base/B9xk/getting-started-with-console-development-for-unreal-engine-and-epic-online-services). The desktop handheld profile helps test performance choices before a native hardware pass.

## Check the game in Unreal

Run `bash Build.command smoke` or `Build.bat smoke` in a graphical desktop session. This unattended check disables sound and skips loading and writing saves. It exercises the camera, intro skip, ten date stops and both meetings with the cats, all six catches, a practice rematch, Ada’s close-up, activity entry and exit, kit placement, undo, redo and replay. It also buys one item at each station, checks the 60-credit total, equips Snow Day and gets in and out of the Prius. The street check rides the M14, takes a car, and confirms the heat cools without changing date progress.

After the Two of Cups, the check follows the keys to the East Village. It verifies the vacant lot, Rob joining and leaving, duplicate placement rejection, guest erasing and shared undo. It sends separate controller IDs into the game viewport and checks the switch to keyboard controls.

On Linux you can also test two virtual controllers through Unreal's SDL input system. Close the game and disconnect physical controllers first. After preparing the project, run the following from the project folder in a graphical session. Keep the window in focus and the mouse off it, because moving the mouse hands the controls back to the desktop. The test refuses to run while a real controller is connected. Switch it off, or put its vendor and product number in front of the command, for example `SDL_GAMECONTROLLER_IGNORE_DEVICES=0x045e/0x02fd`. The same setting helps with keyboards that register as a joystick. This test runs in a temporary session with saves disabled and exits automatically.

```bash
"${UE_ROOT:-$HOME/UnrealEngine}/Engine/Binaries/Linux/UnrealEditor" "$PWD/Snazzikopia.uproject" /Engine/Maps/Entry -game -sm5 -windowed -ResX=1280 -ResY=720 -SnazPadTest -nosound -stdout
```

Look for `SnazPadTest passed` in the output or the game log. The test checks the first Menu press, separate rotation, simultaneous trigger pulls, shared undo and redo, opposite stick directions, the case file in the Snazzidex and a guest disconnect. It also unplugs both virtual controllers and plugs them in again. The following hands-on checks cover physical controls and the saved game.

If an unattended run crashes, Unreal's editor build sends its log to Epic, with your user name and folder names in it. To keep it on your machine, turn off **Editor Preferences > Privacy > Bug Reports** once, or add `"-ini:EditorSettings:[/Script/UnrealEd.CrashReportsPrivacySettings]:bSendUnattendedBugReports=False"` to the command. `tools/profile.py` does this itself, and a packaged game has no crash reporter.

The launcher looks for a fresh `Saved/SnazSmoke.ok` and stops waiting after 15 minutes. A slow first shader build can take longer, so try play mode first.

Test the final package on the target platform. A separate local account lets you check save and reload without advancing Jessica’s itinerary.

1. Watch the full cinematic. Check that Fleur carries the letter to Snazzica and that the note opens before the skyline appears. Check that the camera holds on Snazzica and both cats before the illustrated ticket appears on the left. All three should stay visible in the live scene. Test both menu options and click the red ticket to start. Relaunch and skip the opening with Xbox **A**.
2. Press **Menu** to check controller prompts. Use **View** to travel, **A** to talk and **X** to play a recording at a Snazzimon stop. Check the captions and sound. In battle, try a dodge, a free retry and a catch.
3. Try each shop, build with a purchased tile, place a kit and test undo and redo. Save, quit and relaunch. Check the build, credits, outfit, keys and Snazzidex entry.
4. Pet Ada and cycle through all three Cyclone views. Try the mouse and keyboard again after using the controller.
5. Complete the date by building two pieces near the Tribeca cats, speaking to them and finishing the gate conversation in **East Village**. Park the kart if needed. At **Build together**, keep Snazzica on the first Xbox controller and press **Menu** on the second to join as Rob. Verify that both players can walk, aim and place pieces independently. On Rob’s controller press **Y** to copy Snazzica’s selection. On hers use **D-pad left / right** while building to undo and redo his edit.
6. Test the one-controller setup with Snazzica on the mouse and keyboard. Press **Menu** on the controller to join as Rob. Check that **Z** on the keyboard undoes his last edit.
7. Leave with **Menu** and join with **U** to check the shared keyboard controls. Try the arrow keys to aim and **Insert / Delete** to place and erase, then the second set of keys on **I / J / K / L**, **O** and **Backspace**. Num Lock may be on or off. Save and relaunch in regular play, choose **Explore NYC** and revisit East Village. Confirm the house persists and Rob can rejoin.

## Windows and Linux setup

- **Windows x64**. Install UE 5.5 and Visual Studio 2022 with Game development with C++, MSVC v143 and a Windows SDK. Epic's [5.5 platform notes](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-5-release-notes) specify VS 17.8, MSVC 14.38 and SDK 10.0.22621.0. The launcher checks `%ProgramFiles%\Epic Games\UE_5.5`. For a different location, run `set "UE_ROOT=D:\Epic Games\UE_5.5"` before `Build.bat` in Command Prompt.
- **Linux x86-64**. Use a complete Linux UE 5.5 installation. Epic lists Ubuntu 22.04 or Rocky Linux 8 and the v23 clang 18.1.0 toolchain in its [Linux version table](https://dev.epicgames.com/documentation/en-us/unreal-engine/linux-development-requirements-for-unreal-engine). The launcher defaults to `$HOME/UnrealEngine`. Use `export UE_ROOT="/path/to/UE_5.5"` to override it. Run in a graphical desktop session with working Vulkan drivers.

## What gets generated

- The scripts use Unreal's bundled Python when available, with a system Python 3.9+ fallback. `tools/prepare.py` runs inside [Unreal's Python commandlet](https://dev.epicgames.com/documentation/en-us/unreal-engine/scripting-the-unreal-editor-using-python?application_version=5.5). The project enables the required editor plugins.
- `Content/Generated/` is reserved for the generated material and imported sound waves. Every build refreshes these assets. Place custom editor work in a separate directory. Assets are saved before the project is cooked.
- `Content/Data/City.json` contains the baked geometry and game data. `Content/Data/Cast.bin` holds the sculpted characters, props and vehicles it refers to by name, with three levels of detail each. Edits to the authoring files or WAV list require `node tools/bake.mjs` before building. The bake writes both files, and they must stay together. A first bake sculpts the whole cast and takes a few minutes on a laptop. Later ones reuse `Dist/sculpt-cache/`.
- `node tools/look.mjs <rig>` renders a proof sheet of a character or prop without opening Unreal. It needs a C++ compiler. A source bundle with the baked data needs no Node installation to play.
- `node tools/stickers.mjs` prints `Content/Data/Art/Stickers.png`, the portraits in the Snazzidex, shops, speech tags, map and help. They are pictures of the baked cast, so run it after a bake that changes a character. `node tools/pieces.mjs` does the same for the building pieces on the handpurse shelves, in `Content/Data/Art/Pieces.png`. `node tools/lineup.mjs` takes the group photo in `Previews/Snazzimon.png` the same way.
- To check the interface in one run, start a development build with `-game -SnazCapture -SnazScreens -SnazExitAfterCapture`. It writes a still of every panel and prompt to a new folder in `Saved/SnazzikopiaGameplay/`. Use `-SnazScreens=map,help-pets` for just the ones you need. The labels are at the top of `SnazScreens.inl`.
- Three more flags work the same way in place of `-SnazScreens`. `-SnazStudio` takes one still of each performer, place, conversation and concert (`SnazStudio.inl`). `-SnazDuels` plays all six battles and stops at each cue (`SnazDuelTour.inl`). `-SnazStreetStudio` covers neighbors, traffic, Rob and the police (`SnazStreetTour.inl`). Each accepts a list of labels. Check the log for `skipped` or `stopped at scene`, since a tour that ends early still exits normally.
- Keep `Content/Data/Art/` and `Content/Data/Type/` with the project. Unreal reads the [illustration](Notes/Invitation.md) and three font files at runtime. The font licenses are in the type directory.
- The editor opens Epic's Entry map. The city appears when gameplay starts. For editor work, run **prepare** before opening `Snazzikopia.uproject`, then press Play.

## Check the source without Unreal

These optional checks run outside the editor. Use Node 22.2 or newer, a C++17 compiler and Python 3.9 or newer. Run the commands in a Mac or Linux terminal from the project directory.

```bash
(
    set -e
    npm test
    python3 -B -m unittest discover -s tests
    mkdir -p Dist/tests
    for source in tests/booth.cpp tests/shop_ledger.cpp tests/snaz_*.cpp
    do
        program="Dist/tests/$(basename "$source" .cpp)"
        c++ -std=c++17 "$source" -o "$program"
        "$program"
    done
)
```

The JavaScript suite checks the East Village gate and 225 clear building cells. It also compiles `tests/date_route.cpp` and sends it the actual city walls, land and route. The standalone C++ tests cover the shop ledger and save format, battle timing and retries, controller dead zones and menu navigation, pets, speech cards, building, midway games and golf. Python checks the audio files and archive contents and uses stand-ins for launcher tests. Physical controller input, rendering and audio playback still need the on-device checks above.

## If something stops

If the script reports a missing engine file, check that `UE_ROOT` contains `Engine/Build/BatchFiles`. On macOS, select the full Xcode installation under Xcode Settings, Locations, Command Line Tools. For asset failures, inspect the terminal output and `Saved/Logs/Snazzikopia.log`. The preparation script checks every WAV name referenced by the city data. For packaging failures, follow the AutomationTool log path printed in Terminal. A successful local startup check still leaves visual quality, audio and the packaged game to verify on device.
