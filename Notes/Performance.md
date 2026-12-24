# Snazzikopia on a smaller screen

On this Linux laptop, the packaged handheld preset averaged **33.5 fps** uncapped, compared with **19.7 fps** in standard mode. Normal handheld play caps the game at 30 fps. In the uncapped test, 181 of 900 handheld frames exceeded the 33.3 ms budget, so individual dips remain possible.

## Five places on the date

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

The 3D scene uses 70% of the viewport width and height. Text and the invitation draw at display resolution. Signs retain their solid backings and use a single visible face per painted stroke. Smaller shapes and stars use fewer triangles. The profile uses one 512-pixel shadow cascade, eight nearby local lights, fewer snow and water details and lower update rates for distant performers and rides. The game keeps nearby pet animation and real-time driving. Switch profiles by relaunching. Saves are shared.

## Console status

This is a desktop test. A native Nintendo Switch 2 port needs an approved developer environment, engine platform support and measurements on the target hardware. See [Epic’s console setup guidance](https://dev.epicgames.com/community/learning/knowledge-base/B9xk/getting-started-with-console-development-for-unreal-engine-and-epic-online-services).
