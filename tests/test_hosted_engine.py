"""Exercise private tarball validation without a real engine or connection."""
import hashlib
import io
from pathlib import Path
import sys
import tarfile
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import hosted_engine as host


@unittest.skipUnless(hasattr(tarfile, "data_filter"), "Requires safe tar support in hosted Python")
class EngineTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.base = Path(temp.name)
        self.archive = self.base / "input.tar.gz"
        self.root = self.base / "ue55"

    def fixture(self, name):
        with tarfile.open(self.archive, "w:gz") as tar:
            member = tarfile.TarInfo(name)
            member.size = 2
            tar.addfile(member, io.BytesIO(b"{}"))

    def test_extracts_expected_layout(self):
        self.fixture("Engine/Build/Build.version")
        host.install(self.archive, self.root)
        self.assertEqual((self.root / "Engine/Build/Build.version").read_bytes(), b"{}")

    def test_traversal_blocked(self):
        self.fixture("../escape")
        with self.assertRaises(tarfile.TarError):
            host.install(self.archive, self.root)
        self.assertFalse((self.base / "escape").exists())

    def test_wrong_layout(self):
        self.fixture("UE/Engine/Build/Build.version")
        with self.assertRaisesRegex(ValueError, "root"):
            host.install(self.archive, self.root)

    def test_checksum(self):
        checksum = hashlib.sha256(b"abc").hexdigest()
        with patch.object(host.shutil, "disk_usage") as usage:
            usage.return_value.free = 40 * host.GIB
            host.fetch(io.BytesIO(b"abc"), self.archive, checksum)
            with self.assertRaisesRegex(ValueError, "checksum"):
                host.fetch(io.BytesIO(b"invalid"), self.base / "other", checksum)

    def test_disk_limit(self):
        with patch.object(host.shutil, "disk_usage") as usage:
            usage.return_value.free = host.GIB
            with self.assertRaisesRegex(ValueError, "space"):
                host.fetch(io.BytesIO(b"abc"), self.archive, "0" * 64)

    def test_missing_secrets(self):
        with patch.dict(host.os.environ, {"TARGET": "Mac"}, clear=True):
            with self.assertRaisesRegex(ValueError, "UE55_MAC_URL"):
                host.main()


if __name__ == "__main__":
    unittest.main()
