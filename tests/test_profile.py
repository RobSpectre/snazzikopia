"""The profiler must reject partial runs and never leave a game running."""
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import time
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import profile as profiler

if not hasattr(profiler, "AREAS"):  # the standard library has a profile module too
    import importlib.util
    spec = importlib.util.spec_from_file_location(
        "snaz_profile", Path(__file__).resolve().parents[1] / "tools/profile.py")
    profiler = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(profiler)

SOURCE = profiler.ROOT / "Source/Snazzikopia/SnazPerformance.cpp"


def row(area, **changes):
    values = dict(mode="handheld", area=area, width=1280, height=720, frames=90, mean_ms=9.5, p50_ms=9,
                  p95_ms=11, p99_ms=14, over_33ms=0, components=400, vertices=1000, triangles=900,
                  game_ms=4, render_ms=6, rhi_ms=7, gpu_ms=8, draws=300, primitives=800, trial="")
    values.update(changes)
    return {key: str(value) for key, value in values.items()}


class ProfileTests(unittest.TestCase):
    def test_route_and_columns_match_the_game(self):
        source = SOURCE.read_text(encoding="utf8")
        areas = re.search(r"Areas\[\]=\{(.*?)\};", source, re.S).group(1)
        self.assertEqual(re.findall(r'TEXT\("(\w+)"\)', areas), profiler.AREAS)
        header = "".join(re.findall(r'TEXT\("([^"]*)"\)', source[source.index("Report=TEXT"):])[:2])
        self.assertEqual(header.replace("\\n", "").split(","), list(row("home")))

    def test_complete_route_passes(self):
        rows = [row(area) for area in profiler.AREAS]
        self.assertEqual(profiler.check(rows, "handheld", 1280, 720, profiler.AREAS), rows)
        self.assertIn("300 draws", profiler.describe(rows[0]))

    def test_partial_or_bad_runs_are_rejected(self):
        rows = [row(area) for area in profiler.AREAS]
        for bad in [rows[:-1], [row("home", mode="standard")] + rows[1:], [row("home", mean_ms="nan")] + rows[1:],
                    [row("home", p95_ms=1)] + rows[1:], [row("home", gpu_ms=-1)] + rows[1:]]:
            with self.assertRaises(ValueError):
                profiler.check(bad, "handheld", 1280, 720, profiler.AREAS)

    def test_results_from_older_builds_still_read(self):
        old = {k: v for k, v in row("home").items() if k not in (*profiler.THREADS, "draws", "primitives", "trial")}
        profiler.check([old], "handheld", 1280, 720, ["home"])
        self.assertNotIn("draws", profiler.describe(old))

    def test_each_experiment_has_a_control(self):
        tries = ["r.A=0,r.B=1", "r.C=0"]
        rows = [row("bowery", frames=180, trial=t) for t in ["", "r.A=0 r.B=1", "", "r.C=0"]]
        profiler.check(rows, "handheld", 1280, 720, ["bowery"], tries)
        with self.assertRaises(ValueError):
            profiler.check(rows[1:], "handheld", 1280, 720, ["bowery"], tries)

    def test_mode_selects_the_passes(self):
        for mode, expected in [("handheld", ["handheld"]), ("both", ["standard", "handheld"])]:
            with tempfile.TemporaryDirectory() as folder, patch.object(profiler, "trial") as run:
                run.side_effect = lambda command, cwd, m, *rest: [row("home", mode=m)]
                profiler.main(["--editor", "--mode", mode, "--output", str(Path(folder) / "out.csv")])
                self.assertEqual([call.args[2] for call in run.call_args_list], expected)

    @unittest.skipIf(os.name == "nt", "process groups are a POSIX feature")
    def test_timeout_stops_the_whole_game(self):
        with tempfile.TemporaryDirectory() as folder:
            pid = Path(folder) / "pid"
            script = f"sleep 60 & echo $! > '{pid}'; wait"
            with self.assertRaises(subprocess.TimeoutExpired):
                profiler.execute(["/bin/sh", "-c", script], folder, .5)
            child = int(pid.read_text())
            for _ in range(40):
                state = Path(f"/proc/{child}/stat")
                # It may go between a check and a read, so just try to read it.
                try:
                    gone = state.read_text().rsplit(")", 1)[1].split()[0] == "Z"
                except (FileNotFoundError, ProcessLookupError):
                    gone = True
                if gone:
                    break
                time.sleep(.05)
            else:
                self.fail("The game outlived its launcher")


if __name__ == "__main__":
    unittest.main()
