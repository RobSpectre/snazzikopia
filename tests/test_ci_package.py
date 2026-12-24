"""Exercise the CI artifact boundary with synthetic UAT trees only."""
import os
from pathlib import Path
import subprocess
import sys
import tarfile
import tempfile
import unittest
from unittest.mock import patch
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import ci_package as ci


class PackageTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix="ci game ")
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve()
        self.dist = self.root / "Dist"
        self.write(self.root / "PLAY.md")
        self.write(self.dist / "unrelated.txt")
        self.write(self.dist / "native-tmp/scratch")
        for context in (patch.object(ci, "ROOT", self.root),
                        patch.dict(os.environ, {"UE_ROOT": str(self.root / "Fake Engine")}),
                        patch.object(ci.platform, "system", return_value="Linux"),
                        patch.object(ci.subprocess, "run", side_effect=self.build)):
            context.start()
            self.addCleanup(context.stop)

    @staticmethod
    def write(path, executable=False):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(b"synthetic")
        if executable:
            path.chmod(0o755)

    def build(self, *args, **kwargs):
        host = ci.HOSTS[ci.platform.system()]
        stage = self.dist / host
        data = stage
        if host == "Windows":
            self.write(stage / "Snazzikopia.exe")
            self.write(stage / "Snazzikopia/Binaries/Win64/Snazzikopia-Win64-Shipping.exe")
            self.write(stage / "Engine/Extras/Redist/en-us/UEPrereqSetup_x64.exe")
        elif host == "Mac":
            contents = stage / "Snazzikopia.app/Contents"
            self.write(contents / "MacOS/Snazzikopia-Mac-Shipping", True)
            self.write(contents / "Info.plist")
            self.write(contents / "_CodeSignature/CodeResources")
            data = contents / "UE"
        else:
            self.write(stage / "Snazzikopia.sh", True)
            self.write(stage / "PlayHandheld.sh", True)
            self.write(stage / "Snazzikopia/Binaries/Linux/Snazzikopia-Linux-Shipping", True)
        paks = data / "Snazzikopia/Content/Paks"
        for ext in (".ucas", ".utoc", ".pak"):
            self.write(paks / ("Snazzikopia-" + host + ext))
            if ext != ".pak":
                self.write(paks / ("global" + ext))
        for path in ("Manifest_UFSFiles.txt", "extra.txt", "Snazzikopia/Saved/slot.sav",
                     "Engine/desktop.ini", "Engine/Thumbs.db", "Engine/.DS_Store",
                     "Engine/foo.dSYM/Contents/file", "Snazzikopia/Intermediate/old",
                     "Engine/Binaries/app.debug", "Engine/Binaries/app.PDB", "Engine/app.sym"):
            self.write(data / path)

    def test_compact_linux(self):
        output = ci.package(compact=True)
        self.assertEqual(output, self.dist / "ci/Snazzikopia-Linux.tar.gz")
        ci.subprocess.run.assert_called_once_with(
            [sys.executable, str(self.root / "tools/native.py"), "package", "--compact"],
            cwd=self.root, check=True)
        with tarfile.open(output) as bundle:
            files = [p for p in bundle if p.isfile()]
            self.assertEqual(len(files), 9)
            for member in files:
                self.assertEqual(member.uname, "")
                self.assertTrue(member.name.startswith("Snazzikopia-Linux/"))
            for name in ("Snazzikopia.sh", "PlayHandheld.sh", "README.md"):
                member = bundle.getmember("Snazzikopia-Linux/" + name)
                if os.name != "nt" and name.endswith(".sh"):
                    self.assertTrue(member.mode & 0o111)
        self.assertTrue((self.dist / "unrelated.txt").is_file())

    def test_missing_player_guide(self):
        (self.root / "PLAY.md").unlink()
        with self.assertRaisesRegex(ValueError, "PLAY.md"):
            ci.package()
        ci.subprocess.run.assert_not_called()
        self.assertFalse(list((self.dist / "ci").iterdir()))

    def test_windows(self):
        ci.platform.system.return_value = "Windows"
        output = ci.package()
        self.assertEqual(output, self.dist / "ci/Snazzikopia-Windows.zip")
        self.assertNotIn("--compact", ci.subprocess.run.call_args.args[0])
        with zipfile.ZipFile(output) as bundle:
            files = [p.filename for p in bundle.infolist() if not p.is_dir()]
            self.assertEqual(len(files), 9)
            self.assertIn("Snazzikopia-Windows/Snazzikopia.exe", files)
            self.assertTrue(any(p.endswith("/UEPrereqSetup_x64.exe") for p in files))
            self.assertIsNone(bundle.testzip())

    def test_mac(self):
        ci.platform.system.return_value = "Darwin"
        output = ci.package()
        self.assertEqual(output, self.dist / "ci/Snazzikopia-Mac.tar.gz")
        with tarfile.open(output) as bundle:
            base = "Snazzikopia-Mac/Snazzikopia.app/Contents/"
            self.assertIn(base + "_CodeSignature/CodeResources", bundle.getnames())
            self.assertIn(base + "UE/Snazzikopia/Content/Paks/Snazzikopia-Mac.pak", bundle.getnames())

    @unittest.skipIf(os.name == "nt", "Windows builders may not grant symlink privileges")
    def test_framework_links(self):
        ci.platform.system.return_value = "Darwin"

        def framework(*args, **kwargs):
            self.build()
            versions = self.dist / "Mac/Snazzikopia.app/Contents/Frameworks/Test.framework/Versions"
            self.write(versions / "A/Test")
            (versions / "Current").symlink_to("A", target_is_directory=True)

        ci.subprocess.run.side_effect = framework
        with tarfile.open(ci.package()) as bundle:
            link = next(p for p in bundle if p.name.endswith("/Versions/Current"))
            self.assertTrue(link.issym())
            self.assertEqual(link.linkname, "A")

    @unittest.skipIf(os.name == "nt", "Windows builders may not grant symlink privileges")
    def test_external_link_rejected(self):
        def escape(*args, **kwargs):
            self.build()
            (self.dist / "Linux/Engine/link").symlink_to("../../unrelated.txt")

        ci.subprocess.run.side_effect = escape
        with self.assertRaises(ValueError):
            ci.package()
        self.assertFalse(list((self.dist / "ci").iterdir()))

    def test_existing_build_is_untouched(self):
        stale = self.dist / "Linux/user.txt"
        self.write(stale)
        with self.assertRaisesRegex(ValueError, "reuse"):
            ci.package()
        self.assertEqual(stale.read_bytes(), b"synthetic")
        ci.subprocess.run.assert_not_called()

    def test_existing_archive_is_untouched(self):
        stale = self.dist / "ci/Snazzikopia-Linux.tar.gz"
        self.write(stale)
        with self.assertRaisesRegex(ValueError, "reuse"):
            ci.package()
        self.assertEqual(stale.read_bytes(), b"synthetic")
        ci.subprocess.run.assert_not_called()

    def test_missing_engine(self):
        with patch.dict(os.environ, {"UE_ROOT": ""}), self.assertRaisesRegex(ValueError, "UE_ROOT"):
            ci.package()
        ci.subprocess.run.assert_not_called()

    def test_failed_build(self):
        ci.subprocess.run.side_effect = subprocess.CalledProcessError(1, ["native.py"])
        with self.assertRaises(subprocess.CalledProcessError):
            ci.package()
        self.assertFalse(list((self.dist / "ci").iterdir()))

    def test_interrupted_archive_is_not_published(self):
        def interrupted(entries, pending, host):
            pending.write_bytes(b"partial")
            raise OSError("full disk")

        with patch.object(ci, "archive", side_effect=interrupted), self.assertRaises(OSError):
            ci.package()
        self.assertFalse(list((self.dist / "ci").iterdir()))
        self.assertTrue((self.dist / "Linux/Snazzikopia.sh").is_file())

    def test_no_output_from_native_command(self):
        ci.subprocess.run.side_effect = None
        with self.assertRaisesRegex(ValueError, "package directory"):
            ci.package()

    def test_missing_shipping_binary(self):
        def development(*args, **kwargs):
            self.build()
            exe = self.dist / "Linux/Snazzikopia/Binaries/Linux/Snazzikopia-Linux-Shipping"
            exe.rename(exe.with_name("Snazzikopia"))

        ci.subprocess.run.side_effect = development
        with self.assertRaisesRegex(ValueError, "Shipping"):
            ci.package()

    def test_empty_iostore(self):
        def broken(*args, **kwargs):
            self.build()
            (self.dist / "Linux/Snazzikopia/Content/Paks/Snazzikopia-Linux.ucas").write_bytes(b"")

        ci.subprocess.run.side_effect = broken
        with self.assertRaisesRegex(ValueError, "IoStore"):
            ci.package()


if __name__ == "__main__":
    unittest.main()
