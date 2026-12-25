"""Private source archive checks against a miniature project in a temporary folder."""
import json
from pathlib import Path
import stat
import sys
import tempfile
import unittest
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import bundle


class BundleTests(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory(prefix="snaz bundle ")
        self.addCleanup(work.cleanup)
        self.root = Path(work.name)
        self.expected = bundle.REQUIRED | bundle.WORKFLOWS | {
            "BUILD.md", "src/world/luna.js", "Source/Snazzikopia/SnazPawn.h",
            "Resources/Mac/Assets.xcassets/AppIcon.appiconset/Snazzikopia-32x32.png",
            "tools/voice.sh", "tools/bake.mjs", "tests/test_bundle.py", "tests/state.cpp",
            "Notes/Score.json", "Previews/park.mp4", "Previews/map.svg", "Previews/title.png",
            "Content/Voice/jim.wav", *(f"Content/Audio/take{i}.wav" for i in range(bundle.WAVES - 1)),
        }
        for name in self.expected:
            self.add(name)
        audio = ["voice_jim"] + [f"take{i}" for i in range(bundle.WAVES - 1)]
        (self.root / bundle.CITY).write_text(json.dumps({"audio": audio}))

    def add(self, name):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(b"fixture")

    def test_optional_art_pngs(self):
        expected = {f"Snazzikopia/{name}" for name in self.expected}
        self.assertEqual(set(bundle.files(self.root)), expected)
        art = {"Content/Data/Art/scene.png", "Content/Data/Art/stamp.PNG", "Content/Data/Art/heart.PnG"}
        for name in art:
            self.add(name)
        for name in ("Content/Data/Art/portrait.jpg", "Content/Data/Art/notes.png.txt",
                     "Content/Data/Art/.draft.png", "Content/Data/Art/raw/photo.png",
                     "Content/Data/ArtBackup/photo.png", "Content/Data/photo.png"):
            self.add(name)
        self.assertEqual(set(bundle.files(self.root)), expected | {f"Snazzikopia/{name}" for name in art})

    def test_private_archive(self):
        for name in ("Dist/previous.zip", ".env", "Notes/Intros.md", ".github/other.yml", "private.png", "Build/other.png",
                     "Content/Generated/clip.uasset", "Content/Voice/raw/interview.wav",
                     "Resources/photos/Jess.png", "Previews/selfie.jpg", "tools/__pycache__/x.py",
                     "tools/private.exe", "src/node_modules/extra.js", "tests/.local/x.py"):
            self.add(name)
        archive = bundle.build(self.root)
        self.assertEqual(archive, self.root / "Dist/Snazzikopia-Source.zip")
        with zipfile.ZipFile(archive) as zipped:
            self.assertCountEqual(zipped.namelist(), [f"Snazzikopia/{key}" for key in self.expected])
            for name in ("Build.command", "Build.bat"):
                info = zipped.getinfo("Snazzikopia/" + name)
                self.assertEqual(info.create_system, 3)
                self.assertTrue(info.external_attr >> 16 & stat.S_IXUSR)
            self.assertIsNone(zipped.testzip())
        (self.root / "Content/Voice/jim.wav").rename(self.root / "Content/Voice/other.wav")
        with self.assertRaisesRegex(ValueError, f"{bundle.WAVES} WAV"):
            bundle.build(self.root)

    def test_no_links(self):
        self.add("private/secret.js")
        try:
            (self.root / "src/link.js").symlink_to(self.root / "private/secret.js")
            (self.root / "src/link").symlink_to(self.root / "private", target_is_directory=True)
        except OSError as exc:
            self.skipTest(str(exc))
        self.assertCountEqual(bundle.files(self.root), [f"Snazzikopia/{key}" for key in self.expected])

    def test_corrupt_crc(self):
        name = "Snazzikopia/BUILD.md"
        archive = self.root / "corrupt.zip"
        source = self.root / "BUILD.md"
        with zipfile.ZipFile(archive, "w") as zipped:
            zipped.write(source, name)
            zipped.getinfo(name).CRC ^= 1
        with self.assertRaisesRegex(zipfile.BadZipFile, "CRC"):
            bundle.verify(archive, {name: source})


if __name__ == "__main__":
    unittest.main()
