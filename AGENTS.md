# Working on Snazzikopia

Snazzikopia is an Unreal Engine 5.5 C++ game. Start with [README.md](README.md) for the player experience and controls, [BUILD.md](BUILD.md) for local setup, smoke tests and packaging, and [CI.md](CI.md) for automation, runner requirements and release artifacts. The build guide and source contain ending spoilers.

## Start a change

1. Read the current request and the files that implement the affected feature. Check for existing local changes and preserve unrelated work. Treat previous handoffs as history. Establish who is working on this change now.
2. If working in parallel, agree on files, action names, coordinate units, save compatibility and the tests each contributor will run. Give one integrator ownership of shared controller, HUD and configuration changes. Have one person bake the combined content, run Unreal and package from the same revision. Concurrent launches share generated assets, receipts, logs and output directories.
3. Choose the shortest test that reproduces the problem. Report what changed, which checks passed or were skipped, and which platforms still need testing. For camera or rendering changes, record the relevant scene, resolution, profile and capture frame.

## Where to work

The native module lives in `Source/Snazzikopia/`. File stems below include their matching headers, implementations and included `.inl` files where applicable.

| Area | Start here |
| --- | --- |
| Startup and progression | `Config/DefaultEngine.ini` selects the Entry map, game mode and viewport client. `SnazController` starts the game, dispatches actions, owns screen state and saves the date journal. `SnazMilestones` maps story steps to ten tickets. The two cat conversations have their own steps. |
| Level and cast | `SnazCity` loads the baked data and builds obstacles, rigs, lights and cutaways. `SnazMesh` reads the sculpted cast and makes static meshes with three levels of detail. `SnazMeshBatch.h` turns boxes into geometry. `SnazLook` lights the city, `SnazActing` animates the cast and `SnazMotion` updates moving attractions and runs the ferry and the 7 train along their lines (`SnazVoyage.h`), with the bears and seals of `src/world/shore.js` and `src/world/harbour.js`. `SnazCompanions.h` holds the rules for the pets that follow Snazzica. `SnazPets`, `SnazSweep`, `SnazIntro`, `SnazArtwork` and `SnazAudio` cover animation, presentation and sound. |
| Street life | `SnazStaff*` seats the ten hosts at their posts, `SnazCrowd` the concert crowds, `SnazStreetLife` the gulls, pigeons, raccoon and snowmen, `SnazRink*` the ice. `SnazTracks` draws footprints, `SnazSteam` the smoke of grates and chimneys, `SnazWater` the harbour. All of them sleep when she is far away. |
| Evening and home | `SnazEvening*` with `src/evening.js` holds what the pets and neighbours say, the ornament caper, favours and keepsakes. `SnazHouse*` lets placed pieces do something: lamps, fires, records, seats, sills. `SnazPaint` dyes them. |
| Builder and camera | `SnazPawn` handles movement and saves, `SnazBuild` placement and history, `SnazCamera` the view, `SnazCutaway` what steps aside for it. They are one class in four files. `SnazShelf*` is the handpurse. `SnazGrid` contains geometry and routing helpers. `SnazHome` and `SnazPartner` implement local, shared-screen building. |
| Input and interface | Check `SnazController`, `SnazGamepad`, `SnazViewportClient`, `SnazPadDevices`, `SnazHUD` and the relevant HUD include together. Trace an action from keyboard, pointer and controller through dispatch to the displayed prompt. |
| Activities | `SnazActivities` and `SnazPutt` handle race and golf, `SnazPark` and `SnazBooth` handle the midway, rides and shows, and `SnazBattle` and `SnazBattleRules` handle encounters. |
| Shops and streets | `SnazShop*` owns credits, inventory, stations, clothes and owned karts. `SnazStreet*` owns M14 transit, ambient vehicles, pedestrians, theft and pursuit. `SnazDrive*` supplies shared handling. `SnazTransitHUD.inl` draws transit and driving controls. |
| Verification | `SnazCapture.cpp`, `SnazStreetTour.inl` and `SnazPadTest.inl` exercise gameplay. `SnazPerformance` and `tools/profile.py` measure rendering, and `SnazPace.h` lowers the handheld resolution when a chip cannot keep up. Standalone checks live in `tests/`. |

## Change the right source

- **City content.** Edit `src/world.js` and `src/world/` for places, scenery, routes and rides. See `src/actors.js` and the character modules for rigs, `src/staff.js` and `src/fans.js` for hosts and crowds, `src/blocks.js`, `src/blocks/` and `src/kits.js` for building, and `src/story.js`, `src/evening.js` and `src/captions.js` for dialogue. Rob's lines in `src/story.js` are real memories: leave them alone and let nothing follow them in a scene. A test checks both. Preserve existing place, block, joint and group IDs. Attraction IDs depend on array order.
- **Bake.** From the project root run `node tools/bake.mjs` or `npm run build` after authoring or WAV inventory changes. Both regenerate `Content/Data/City.json` and `Content/Data/Cast.bin`, the sculpted meshes it names. They belong together: include both refreshed files with the source change. Finished sculpts are cached in `Dist/sculpt-cache/`, so only edited characters are rebuilt. After a change to a face run `node tools/stickers.mjs`, after a change to a building piece `node tools/pieces.mjs`: they draw the portraits and the shelf pictures. `tools/piano.py` writes the one note the upright piano plays. A drawn surface lives in three places that must agree: its number in `src/world/surfaces.js`, its pattern in `tools/shade_pieces.py` or `tools/shade_city.py` for the game, and in `src/finishes.js` for pictures. After a shader change prepare the assets again. Avoid manual edits or line merges in either file. Resolve conflicts in the sources, then rebake. Confirm the required assets and score metadata are present first. A bake from a partial checkout can silently drop entries.
- **Coordinates.** JavaScript uses metres with +X east, +Y up and +Z south. The bake converts positions to Unreal centimetres as `(-100*z, 100*x, 100*y)`. Street map and pedestrian routes use east/south metres. Builder cells are 100 cm square with 50 cm vertical steps. Visual geometry and collision are separate. Check both when moving anything.
- **Visibility.** The nine island foundations share a ground-only batch. Keep decorative props separate. The Wonder Wheel rim rotates with its group. The stationary supports and sign share its cutaway flag. Preserve both behaviors and check `tests/cutaways.test.js`. Check the actual camera at the Coney curb, by the parked car, during a donut and at the East Village gate. Watch for single-frame losses when changing views.
- **Saves.** `Snazzikopia_Date` holds the journal, including the shop ledger. Register purchased materials before validating player builds. `Snazzikopia_Builds_A` and `Snazzikopia_Builds_B` alternate complete snapshots. The highest valid revision wins. `Snazzikopia_Date_Spare` is a second copy of the journal, read only when the first cannot be. A file the game cannot read is copied to `NAME_Unread1` and so on before anything is written over it (`SnazSave.h`). Keep older revisions readable or supply a migration and recovery tests. Test save/reload under a disposable local profile. Preserve the player's existing saves.
- **Interactions.** Protect the entire 15 × 15 East Village lot and its west approach. Test P1 and P2 independently, including shared undo, disconnect and rejoin. Keep LT context-sensitive for building and street actions. Check both owned and stolen vehicles. Travel, conversations, activities and co-op must leave the correct camera, input mode and character visibility on exit.

## Check the change

Run commands from the repository root. For source checks use Node 22.2+, Python 3.9+ and a C++17 compiler. These examples use a Unix shell.

```sh
node --test tests/lot.test.js tests/date_route.test.js tests/cutaways.test.js
node --test tests/street_people.test.js tests/street_routes.test.js tests/street_rules.test.js tests/street_drive.test.js
npm test
python3 -B -m unittest discover -s tests
```

The first two lines are targeted subsets. Some Node tests compile C++ helpers and can skip when `c++` is unavailable. Check the skip count. Run the standalone C++ loop in [BUILD.md](BUILD.md#check-the-source-without-unreal) as well. Python launcher tests use stand-ins. For CI results and native runner coverage consult [CI.md](CI.md).

For runtime checks set `UE_ROOT` to the directory containing `Engine/` if needed and close the editor first. Use `bash Build.command smoke` on macOS/Linux or `Build.bat smoke` in Windows Command Prompt. `tools/native.py` builds the editor module and runs `tools/prepare.py` inside Unreal to create the material and sound assets. Keep `Content/Generated/` disposable. The Entry map looks empty before Play because the city is generated at runtime.

Use `demo`, `streets` or `house` in place of `smoke` for isolated visual checks. Review the fresh timestamped folder under `Saved/SnazzikopiaGameplay/`. Start a new process after a bake. Movie captures use fixed simulation timing and muted sound. Verify playback, controller behavior and normal persistence separately. Use `--compact` for constrained build resources and `--handheld` to test the lower-cost rendering profile.

For a failed launch, inspect `Saved/Logs/Snazzikopia.log` locally. Check the engine path, then the asset preparation receipt and the baked audio list. The launcher checks WAV names against `Content/Audio/` and `Content/Voice/` with a `voice_` prefix for voice entries. A successful smoke run produces a fresh `Saved/SnazSmoke.ok`. For input changes, [BUILD.md](BUILD.md#check-the-game-in-unreal) also covers Linux virtual controllers and physical controller checks.

## Release handoff

- Review the committed revision before using [the Shipping controller](tools/ue_runner.py). The owner dispatches on `main`. Each native job gets a fresh registration scoped by run and attempt. Linux uses [an isolated process](tools/linux_runner.py) with a disposable engine overlay. Windows and Mac use SSH to prepared, disposable workers. See [CI.md](CI.md) for commands and prerequisites. Keep personal machines and signing secrets away from public workflow jobs.
- Leave the tag blank for artifacts only. A tag requests public distribution after the selected jobs pass. Verify release checksums and test the downloaded package. The game executable and cooked content come from the run SHA. Exclude unrelated work from build changes.

- A Linux Shipping package has been exercised. Keep Windows x64 and Apple silicon macOS validation open until each platform has its own successful build and hands-on results. On Windows use UE 5.5 with Visual Studio 2022 and the Windows SDK. On macOS use UE 5.5 with full Xcode. Run `smoke` and `package` with the native launcher on each host. See [BUILD.md](BUILD.md) for toolchain versions and the full playtest checklist.
- Check a fresh extraction of the complete platform package on the target OS. Verify startup without the editor, fonts, title artwork, voices, controller switching, two-player building, purchases, saves and relaunch. Record signing or notarization status and outstanding hardware checks. Keep platform claims tied to the tested revision.
- Confirm the archive path in the current packaging log. Old packages can coexist in `Dist/`. Check that `Content/Data/` is staged and `/Game/Generated` is cooked per `Config/DefaultGame.ini`. Keep the executable, platform launcher, dependencies and content files together. See `tools/ci_package.py` for runtime archive selection and [CI.md](CI.md) for the release procedure.

## Public repository boundary

Keep raw recordings, personal reference files, private notes, credentials, signing keys, local paths, save files and unreviewed screenshots or logs out of commits, issues and release assets. Review the actual file list and media before publishing. `tools/bundle.py` can include root Markdown, notes, previews and WAVs in a source archive. Check its allowlist whenever adding files. Retain approved game assets, font licenses, platform icons and the Mac asset catalog. Exclude engine installations, caches, `Saved/`, `Intermediate/`, `Binaries/`, `DerivedDataCache/`, `node_modules/` and local `Dist/` outputs from source commits. Keep signing and publishing credentials in the approved CI secret store.
