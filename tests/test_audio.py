"""Check the shipped PCM payloads and the metadata the native player consumes."""
import hashlib
import json
from pathlib import Path
import unittest
import wave


ROOT = Path(__file__).resolve().parents[1]
CONTENT = ROOT / "Content"
CITY = json.loads((CONTENT / "Data/City.json").read_text(encoding="utf-8"))
SCORE = json.loads((ROOT / "Notes/Score.json").read_text(encoding="utf-8"))

# Seconds after the cuts in tools/voice.sh and the trims on the effect exports.
VOICES = {"bowery": 14.5, "magic": 14.3, "jim": 16.5, "shed": 11.3,
          "picnic": 21.8, "firehouse": 11.0}
EFFECTS = {"siren": 2.4, "rev": 2.8, "busdoor": 2.3, "skid": 1.8,
           "cat": 1.6, "cheer": 2.4, "coast": 6.9, "curtain": 2.8,
           "dog": 1.5, "erase": .7, "gate": .9, "jump": .7, "lift": 5.9, "piano": 2.4,
           "place": .7, "putt": 1.1, "select": .5, "snake": 1.3, "step": .7}


def duration(path):
    with wave.open(str(path), "rb") as wav:
        return wav.getnframes() / wav.getframerate()


class AudioTests(unittest.TestCase):
    def test_import_keys_and_pcm_payloads(self):
        files = [(prefix + path.stem, path)
                 for folder, prefix in (("Voice", "voice_"), ("Audio", ""))
                 for path in (CONTENT / folder).glob("*.wav")]
        self.assertEqual(len(files), 49)
        self.assertCountEqual([key for key, _ in files], CITY["audio"])
        self.assertEqual(len({key.casefold() for key, _ in files}), 49)
        durations = {**EFFECTS, **{"voice_" + k: v for k, v in VOICES.items()},
                     **{song["asset"]: song["seconds"] for song in SCORE}}
        self.assertCountEqual(CITY["audio"], durations.keys())
        seen = {}
        for key, path in files:
            with self.subTest(key=key), wave.open(str(path), "rb") as wav:
                channels, rate = (1, 24000) if path.parent.name == "Voice" else (
                    2, 44100 if key.startswith("music_") else 48000)
                self.assertEqual((wav.getcomptype(), wav.getsampwidth()), ("NONE", 2))
                self.assertEqual((wav.getnchannels(), wav.getframerate()), (channels, rate))
                frames = wav.getnframes()
                self.assertAlmostEqual(frames / rate, durations[key], delta=.005)
                pcm = wav.readframes(frames)
                self.assertEqual(len(pcm), frames * channels * 2, "Truncated PCM data")
                self.assertTrue(any(pcm), "Silent file")
                # Compare samples only. Tags can hide two copies of one take.
                digest = hashlib.sha256(pcm).digest()
                self.assertNotIn(digest, seen, f"Duplicate of {seen.get(digest)}")
                seen[digest] = key

    def test_score_has_two_named_takes_per_cue(self):
        cues = {p["id"] for p in CITY["places"] if p["act"]}
        cues.update(("city", "date", "coney", "golf", "marathon", "finale"))
        self.assertEqual(len(cues), 12)
        songs = {song["asset"]: song for song in SCORE}
        self.assertEqual(len(songs), 24)
        self.assertEqual(len(SCORE), 24)
        self.assertEqual(CITY["tracks"], {key: s["title"] for key, s in songs.items()})
        self.assertEqual(len(set(CITY["tracks"].values())), 12)
        for cue in cues:
            with self.subTest(cue=cue):
                a, b = songs["music_" + cue], songs["music_" + cue + "_b"]
                self.assertEqual((a["take"], b["take"]), ("A", "B"))
                self.assertRegex(a["title"], r"\S")
                self.assertEqual(a["title"], b["title"])
                self.assertGreater(min(a["seconds"], b["seconds"]), 10)

    def test_captions_start_at_zero_and_stay_inside_each_recording(self):
        self.assertCountEqual(CITY["captions"].keys(), VOICES.keys())
        for stop, lines in CITY["captions"].items():
            with self.subTest(stop=stop):
                self.assertIn(stop, CITY["script"])
                self.assertEqual(len(lines), 3 if stop == "picnic" else 2)
                self.assertEqual(lines[0][0], 0)
                end = duration(CONTENT / "Voice" / (stop + ".wav"))
                previous = -1
                for start, text in lines:
                    self.assertTrue(previous < start < end, (previous, start, end))
                    self.assertRegex(text, r"\S")
                    previous = start


if __name__ == "__main__":
    unittest.main()
