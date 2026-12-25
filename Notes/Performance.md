# Snazzikopia on a smaller screen

The packaged game's handheld preset runs at **73 to 92 fps** on an Intel UHD Graphics 770, the small graphics unit inside a desktop processor. Normal handheld play caps the game at 60 fps.

## Packaged game, December 25, 2026

90 frames in each area at 1280 × 720, offscreen, uncapped, on a quiet machine (Linux, Vulkan SM5). The run includes the sculpted cast, the pets, hosts, crowds, footprints, rooms behind windows and the furnished shelves. 60 fps leaves 16.7 ms for a frame.

| Area | Handheld fps | 95th percentile, ms | Draw calls | Triangles drawn |
| --- | ---: | ---: | ---: | ---: |
| Tribeca | 73.0 | 14.3 | 540 | 870,000 |
| Bowery Ballroom | 76.1 | 13.6 | 550 | 876,000 |
| Coney Island | 83.0 | 12.3 | 392 | 634,000 |
| Luna Park | 92.4 | 11.1 | 273 | 493,000 |
| East Village | 80.7 | 12.8 | 442 | 774,000 |
| A run through the streets | 72.9 | 14.4 | 552 | 867,000 |
| A duel | 75.8 | 13.5 | 354 | 930,000 |

`python3 tools/profile.py <packaged launcher> --mode handheld` repeats this route. On Linux, setting `VK_DRIVER_FILES` to a driver file in `/usr/share/vulkan/icd.d/` chooses the chip.

## When a chip cannot keep up

The handheld preset watches the graphics time of every frame. When a second of play averages more than 15.4 ms, it draws the 3D scene smaller, in steps from 85% of the window's width and height down to 60%, and on large windows further, but never under 600 lines. It climbs back when there is room and waits longer after every failed attempt. Text and menus stay sharp. At 1920 × 1080 on the same Intel chip this brought the East Village and the street run from 22 to 24 ms down to about 15 to 17 ms within four seconds. `SnazPace.h` holds the rules, `tests/snaz_pace.cpp` checks them. Measurements switch it off unless the game is started with `-SnazPace`.

## Before the new renderer

The rest of this comparison is from the earlier packaged game, which drew every character and building as a procedural mesh. Its handheld preset averaged 33.5 fps, compared with 19.7 fps in standard mode, and 181 of 900 handheld frames exceeded the 33.3 ms budget.

| Camera location | Standard fps | Handheld fps | Handheld frames over budget, out of 180 | Handheld 95th percentile, ms, both runs |
| --- | ---: | ---: | ---: | ---: |
| Tribeca | 19.4 | 31.6 | 65 | 38.6–39.1 |
| Bowery Ballroom | 19.6 | 30.5 | 82 | 37.5–37.9 |
| Coney Island | 19.7 | 34.3 | 18 | 33.9–38.1 |
| Luna Park | 19.8 | 36.0 | 7 | 31.8–33.5 |
| East Village | 19.8 | 35.6 | 9 | 33.0–33.8 |

The preset reduced the average resident procedural geometry from 2.50 million triangles to 1.46 million, a 41.6% reduction. Those totals include hidden scenery and the characters already loaded, even when the camera faces away from them.

## How to reproduce the comparison

Use a packaged build of the project. The following commands use the Linux launcher and write the two result files separately.

```bash
python3 tools/profile.py Dist/Linux/Snazzikopia.sh --output Dist/forward.csv
python3 tools/profile.py Dist/Linux/Snazzikopia.sh --reverse --output Dist/reverse.csv
```

The test machine used an Intel Core i7-1355U, Iris Xe integrated graphics, 15 GiB of usable RAM and Unreal Engine 5.5.4 on Linux, using Vulkan SM5. An earlier game session was open during the comparison. Both profiles used the same 1280 × 720 viewport. Offscreen rendering was enabled, with no VSync, frame cap, audio or image capture. Each pass used a temporary save directory.

The camera stopped in five locations with the world simulation active. At each stop, 32 warmup frames preceded 90 measured frame intervals. The second pair of runs reversed the order of the two profiles. Each fps figure is total measured frames divided by elapsed time. The last column reports the two runs’ 95th percentiles. This short sample excludes startup and shader compilation. It does not measure long sessions, large player-built structures or an extended pursuit.

## What changes in handheld mode

The 3D scene uses 85% of the viewport width and height (70% in the earlier comparison). Text and the invitation draw at display resolution. Signs retain their solid backings and use a single visible face per painted stroke. Characters, props and vehicles have three levels of detail in both modes. The profile uses one 1024-pixel shadow cascade, eight nearby local lights, fewer smoke puffs, fewer snow and water details and lower update rates for distant performers and rides. The game keeps nearby pet animation and real-time driving. Switch profiles by relaunching. Saves are shared.

## Console status

This is a desktop test. A native Nintendo Switch 2 port needs an approved developer environment, engine platform support and measurements on the target hardware. See [Epic’s console setup guidance](https://dev.epicgames.com/community/learning/knowledge-base/B9xk/getting-started-with-console-development-for-unreal-engine-and-epic-online-services).
