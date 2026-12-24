"""Run an isolated A/B test of the two graphics settings in a packaged build."""
import argparse
import csv
import io
import math
from pathlib import Path
import subprocess
import sys
import tempfile

AREAS = ["home", "bowery", "coney", "luna", "lot"]


def trial(game, mode, width, height, offscreen=True):
    with tempfile.TemporaryDirectory(prefix="snazprofile-") as directory:
        root = Path(directory)
        cmd = [str(game), "-SnazProfile", "-UserDir=" + str(root) + "/",
               "-windowed", f"-ResX={width}", f"-ResY={height}", "-nosplash",
               "-nosound", "-unattended", "-NoVSync", "-nocrashreports"]
        if sys.platform.startswith("linux"):
            cmd.append("-sm5")  # Match PlayHandheld.sh in both trials.
        if offscreen:
            cmd.append("-RenderOffscreen")
        if mode == "handheld":
            cmd.append("-SnazHandheld")
        print("Measuring", mode, flush=True)
        subprocess.run(cmd, cwd=game.parent, check=True, timeout=480)
        text = (root / "Saved" / "SnazProfile.csv").read_text(encoding="utf-8-sig")
        rows = list(csv.DictReader(io.StringIO(text)))
        if (root / "Saved" / "SaveGames").exists():
            raise ValueError("Profile mode touched a save slot")
        if [r["area"] for r in rows] != AREAS:
            raise ValueError("Incomplete route")
        for r in rows:
            ms = float(r["mean_ms"])
            if (r["mode"] != mode or int(r["width"]) != width or int(r["height"]) != height
                    or int(r["frames"]) != 90 or not math.isfinite(ms) or ms <= 0
                    or not 0 < float(r["p50_ms"]) <= float(r["p95_ms"]) <= float(r["p99_ms"])
                    or int(r["vertices"]) <= 0 or int(r["triangles"]) <= 0):
                raise ValueError(f"Invalid measurement for {r['area']}")
            print(f"{mode:10} {r['area']:8} {1000/ms:5.1f} fps   p95 {r['p95_ms']:>7} ms"
                  f"   {int(r['triangles']):,} scene triangles")
        return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path, help="Packaged launcher or game executable")
    parser.add_argument("--width", default=1280, type=int)
    parser.add_argument("--height", default=720, type=int)
    parser.add_argument("--visible", action="store_true")
    parser.add_argument("--reverse", action="store_true", help="Run handheld first to check for order effects")
    parser.add_argument("--output", default=Path("Dist/profile.csv"), type=Path)
    args = parser.parse_args()
    rows = []
    modes = ["standard", "handheld"]
    if args.reverse:
        modes.reverse()
    for mode in modes:
        rows.extend(trial(args.executable.resolve(), mode, args.width, args.height, not args.visible))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with args.output.open("w", newline="", encoding="utf-8") as out:
        writer = csv.DictWriter(out, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)


if __name__ == "__main__":
    main()
