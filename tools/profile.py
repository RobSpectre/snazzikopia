"""Measure frame times along a fixed route, in a packaged or an uncooked build.

Packaged game, both graphics settings (the comparison in Notes/Performance.md):
    python3 tools/profile.py Dist/Linux/Snazzikopia.sh

Uncooked editor module, handheld settings only, about a minute:
    python3 tools/profile.py --mode handheld --editor

Which setting is worth its cost? Each group runs next to an untouched control:
    python3 tools/profile.py --mode handheld --editor --areas bowery,walk \\
        --try "ShowFlag.DynamicShadows=0" --try "r.ScreenPercentage=50,r.BloomQuality=0"
"""
import argparse
import csv
import io
import math
import os
from pathlib import Path
import signal
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
AREAS = ["home", "bowery", "coney", "luna", "lot", "walk", "battle"]
# Added after the first published results. Older files simply lack them.
THREADS = ["game_ms", "render_ms", "rhi_ms", "gpu_ms"]


def editor_command():
    root = Path(os.environ.get("UE_ROOT", Path.home() / "UnrealEngine")) / "Engine/Binaries"
    platform = {"win32": "Win64", "darwin": "Mac"}.get(sys.platform, "Linux")
    name = "UnrealEditor.exe" if platform == "Win64" else "UnrealEditor"
    return [str(root / platform / name), str(ROOT / "Snazzikopia.uproject"), "/Engine/Maps/Entry", "-game"]


def execute(cmd, cwd, timeout):
    """Run the game and never leave it behind.

    The packaged launcher is a shell script. Killing only the script on a
    timeout would leave the game running and spoil every later measurement.
    """
    options = {} if os.name == "nt" else {"start_new_session": True}
    process = subprocess.Popen(cmd, cwd=cwd, **options)
    try:
        code = process.wait(timeout=timeout)
    except BaseException:
        if os.name == "nt":
            process.kill()
        else:
            os.killpg(process.pid, signal.SIGKILL)
        process.wait()
        raise
    if code:
        raise subprocess.CalledProcessError(code, cmd)


def check(rows, mode, width, height, areas, trials=()):
    """Reject a partial or implausible run instead of reporting it."""
    steps = [""]
    if trials:
        steps = [step for trial in trials for step in ("", trial.replace(",", " "))]
    # Packaged builds from before December 24 spelled some areas with a capital.
    if [(r["area"].lower(), r.get("trial") or "") for r in rows] != [(a, s) for a in areas for s in steps]:
        raise ValueError("Incomplete route")
    for r in rows:
        ms = float(r["mean_ms"])
        if (r["mode"] != mode or int(r["width"]) != width or int(r["height"]) != height
                or int(r["frames"]) != (180 if trials else 90) or not math.isfinite(ms) or ms <= 0
                or not 0 < float(r["p50_ms"]) <= float(r["p95_ms"]) <= float(r["p99_ms"])
                or int(r["vertices"]) <= 0 or int(r["triangles"]) <= 0
                or any(float(r.get(key) or 0) < 0 for key in THREADS)):
            raise ValueError(f"Invalid measurement for {r['area']}")
    return rows


def describe(row):
    ms = float(row["mean_ms"])
    line = f"{row['mode']:10} {row['area']:8} {1000 / ms:6.1f} fps   p95 {float(row['p95_ms']):6.1f} ms"
    if row.get("game_ms"):
        line += "   game {:.1f}  render {:.1f}  rhi {:.1f}  gpu {:.1f}".format(*(float(row[k]) for k in THREADS))
        line += f"   {int(row['draws']):,} draws  {int(row['primitives']):,} triangles drawn"
    if row.get("trial"):
        line += "   " + row["trial"]
    return line


def trial(command, cwd, mode, width, height, offscreen=True, areas=AREAS, trials=()):
    with tempfile.TemporaryDirectory(prefix="snazprofile-") as directory:
        root = Path(directory)
        cmd = [*command, "-SnazProfile", "-UserDir=" + str(root) + "/",
               "-windowed", f"-ResX={width}", f"-ResY={height}", "-nosplash",
               "-nosound", "-unattended", "-NoVSync",
               # A crash stays on this machine instead of going to Epic.
               "-ini:EditorSettings:[/Script/UnrealEd."
               "CrashReportsPrivacySettings]:bSendUnattendedBugReports=False"]
        if sys.platform.startswith("linux"):
            cmd.append("-sm5")  # Match PlayHandheld.sh in both trials.
        if offscreen:
            cmd.append("-RenderOffscreen")
        # Say which, or integrated graphics would choose handheld for both.
        cmd.append("-SnazHandheld" if mode == "handheld" else "-SnazStandard")
        if list(areas) != AREAS:
            cmd.append("-SnazAreas=" + ",".join(areas))
        if trials:
            cmd.append("-SnazTry=" + ";".join(trials))
        print("Measuring", mode, flush=True)
        execute(cmd, cwd, 480)
        text = (root / "Saved" / "SnazProfile.csv").read_text(encoding="utf-8-sig")
        if (root / "Saved" / "SaveGames").exists():
            raise ValueError("Profile mode touched a save slot")
        rows = list(csv.DictReader(io.StringIO(text)))
        for row in rows:
            # Shipping builds do not keep the capitals of a name.
            row["area"] = row["area"].lower()
        rows = check(rows, mode, width, height, areas, trials)
        for r in rows:
            print(describe(r))
        return rows


def area_list(text):
    chosen = text.split(",")
    unknown = [a for a in chosen if a not in AREAS]
    if unknown:
        raise argparse.ArgumentTypeError("unknown area " + ", ".join(unknown))
    return [a for a in AREAS if a in chosen]


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("executable", type=Path, nargs="?", help="Packaged launcher or game executable")
    parser.add_argument("--editor", action="store_true", help="Profile the uncooked project with UE_ROOT's editor")
    parser.add_argument("--mode", choices=["handheld", "standard", "both"], default="both")
    parser.add_argument("--areas", type=area_list, default=AREAS, help="Comma-separated: " + ", ".join(AREAS))
    parser.add_argument("--try", dest="trials", action="append", default=[], metavar="NAME=VALUE[,NAME=VALUE]",
                        help="Settings to compare against an untouched run. Not available in Shipping builds")
    parser.add_argument("--width", default=1280, type=int)
    parser.add_argument("--height", default=720, type=int)
    parser.add_argument("--visible", action="store_true")
    parser.add_argument("--reverse", action="store_true", help="Run handheld first to check for order effects")
    parser.add_argument("--output", default=Path("Dist/profile.csv"), type=Path)
    args = parser.parse_args(argv)
    if bool(args.executable) == args.editor:
        parser.error("give a packaged executable or --editor")
    if args.editor:
        command, cwd = editor_command(), ROOT
    else:
        game = args.executable.resolve()
        command, cwd = [str(game)], game.parent
    rows = []
    modes = ["standard", "handheld"] if args.mode == "both" else [args.mode]
    if args.reverse:
        modes.reverse()
    for mode in modes:
        rows.extend(trial(command, cwd, mode, args.width, args.height, not args.visible,
                          args.areas, args.trials))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with args.output.open("w", newline="", encoding="utf-8") as out:
        writer = csv.DictWriter(out, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)


if __name__ == "__main__":
    main()
