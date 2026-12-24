"""Keep street movie timing tied to the shots recorded by Unreal."""
from decimal import Decimal, ROUND_HALF_UP
from pathlib import Path
import re
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import gameplay


class StreetMovieTests(unittest.TestCase):
    def test_shot_cues(self):
        source = gameplay.ROOT / "Source/Snazzikopia/SnazStreetTour.inl"
        shots = re.findall(r'Shot\(TEXT\("([^"]+)"\),\s*([\d.]+)f\)', source.read_text(encoding="utf8"))
        frame, cuts = 0, {}
        for label, duration in shots:
            cuts[label] = frame
            frame += int((Decimal(duration) * gameplay.FPS).to_integral_value(rounding=ROUND_HALF_UP))
        self.assertEqual(frame, gameplay.STREET_FRAMES)
        events = {(f, name) for f, name, _ in gameplay.STREET_CUES}
        for label, effect in [("ten-stops", "select"), ("m14-board", "select"),
                              ("bus-lanes", "busdoor"), ("getaway", "rev"),
                              ("getaway", "siren"), ("launch", "rev"), ("practice-lot", "step")]:
            self.assertIn((cuts[label], effect), events)
        self.assertIn((cuts["bus-lanes"] + 56, "busdoor"), events)
        self.assertIn((cuts["burnout"] + 2, "skid"), events)
        self.assertEqual(cuts["drift"] - cuts["launch"], 6)
        self.assertEqual(cuts["donut"] - cuts["drift"], 5)
        self.assertIn((cuts["drift"] + 2, "skid"), events)
        self.assertIn((cuts["pursuit"] + 13, "siren"), events)

    @patch.object(gameplay.subprocess, "run")
    def test_local_effects_are_sample_accurate(self, run):
        frames = gameplay.STREET_FRAMES
        gameplay.encode([(Path("capture"), frames)], frames, [], Path("film.mp4"), streets=True)
        command = run.call_args.args[0]
        graph = command[command.index("-filter_complex") + 1]
        wavs = [p for p in command if isinstance(p, Path) and p.suffix == ".wav"]
        self.assertEqual(wavs[0], gameplay.AUDIO / "music_city.wav")
        self.assertEqual(len(wavs), 1 + len(gameplay.STREET_CUES))
        for i, (frame, name, _) in enumerate(gameplay.STREET_CUES):
            self.assertEqual(wavs[1 + i], gameplay.AUDIO / (name + ".wav"))
            self.assertTrue(wavs[1 + i].is_file())
            self.assertIn(f"adelay={frame * 3200}S:all=1[fx{i}]", graph)


if __name__ == "__main__":
    unittest.main()
