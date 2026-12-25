"""Install a verified private UE tarball in a disposable GitHub-hosted job."""
import hashlib
import os
from pathlib import Path
import re
import shutil
import sys
import tarfile
import tempfile
import urllib.request
from urllib.parse import urlsplit

from ci_package import preflight

GIB = 1024 ** 3
BUILD_SPACE = 15 * GIB


class HTTPSRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        if urlsplit(newurl).scheme != "https":
            raise ValueError("Engine download requires HTTPS")
        return super().redirect_request(req, fp, code, msg, headers, newurl)


def fetch(source, dest, expected):
    digest = hashlib.sha256()
    available = shutil.disk_usage(dest.parent).free - BUILD_SPACE
    with dest.open("xb") as output:
        while chunk := source.read(4 * 1024 ** 2):
            available -= len(chunk)
            if available < 0:
                raise ValueError("Insufficient space to download engine")
            digest.update(chunk)
            output.write(chunk)
    if digest.hexdigest() != expected:
        raise ValueError("Engine archive checksum mismatch")


def install(archive, root):
    # Never extract into the project or execute any downloaded code here.
    root.mkdir()
    free = shutil.disk_usage(root).free
    with tarfile.open(archive, mode="r:gz") as tar:
        for i, item in enumerate(tar):
            if i % 512 == 0:
                free = shutil.disk_usage(root).free
            free -= item.size
            if free < 2 * GIB:
                raise ValueError("Insufficient space to unpack engine")
            tar.extract(item, root, filter="data")
    if not (root / "Engine/Build/Build.version").is_file():
        raise ValueError("Archive must have Engine/ at its root")


def main():
    url = os.environ.pop("ENGINE_URL", "")
    digest = os.environ.pop("ENGINE_SHA256", "").strip().lower()
    target = os.environ["TARGET"]
    if target not in ("Windows", "Mac", "Linux") or not url.startswith("https://") or not re.fullmatch("[0-9a-f]{64}", digest):
        raise ValueError(f"Set UE55_{target.upper()}_URL and UE55_{target.upper()}_SHA256 in Actions secrets")
    scratch = Path(os.environ["RUNNER_TEMP"])
    root = scratch / "ue55"
    print(f"{shutil.disk_usage(scratch).free / GIB:.1f} GiB free before engine download", flush=True)
    with tempfile.TemporaryDirectory(dir=scratch) as folder:
        archive = Path(folder) / "ue.tar.gz"
        try:
            with urllib.request.build_opener(HTTPSRedirect).open(url, timeout=180) as response:
                fetch(response, archive, digest)
        except OSError:
            raise ValueError("Engine download failed. Verify the private URL and expiration.") from None
        install(archive, root)
    if shutil.disk_usage(scratch).free < BUILD_SPACE:
        raise ValueError("Less than 15 GiB remains for the native build")
    preflight(target, str(root))
    with open(os.environ["GITHUB_ENV"], "a", encoding="utf-8") as output:
        print(f"UE_ROOT={root}", file=output)


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, tarfile.TarError) as error:
        sys.exit(str(error))
