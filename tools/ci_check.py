"""Run the cross-platform source gate without Unreal or package installs."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

import bundle

ROOT = Path(__file__).resolve().parents[1]


def run(*args):
    print("+", *args, flush=True)
    subprocess.run(args, cwd=ROOT, check=True)


def main():
    if os.name == "nt" and not shutil.which("c++"):
        for folder in ("C:/mingw64/bin", "C:/msys64/mingw64/bin", "C:/msys64/ucrt64/bin"):
            if (Path(folder) / "c++.exe").is_file():
                os.environ["PATH"] = folder + os.pathsep + os.environ["PATH"]
                break
    if not shutil.which("c++"):
        sys.exit("Install a C++17 compiler named c++ on PATH (MinGW-w64 on Windows).")
    print(f"Validated {len(bundle.files(ROOT))} source files", flush=True)
    run("node", "--test", "--test-concurrency=2",
        *sorted(p.relative_to(ROOT) for p in (ROOT / "tests").glob("*.test.js")))
    run(sys.executable, "-B", "-m", "unittest", "discover", "-s", "tests", "-v")
    with tempfile.TemporaryDirectory(prefix="snazzikopia-") as work:
        for source in sorted((ROOT / "tests").glob("*.cpp")):
            # Four tests receive input or compile flags from their Node harness.
            if source.with_suffix(".test.js").exists():
                continue
            binary = Path(work) / (source.stem + (".exe" if os.name == "nt" else ""))
            run("c++", "-std=c++17", source.relative_to(ROOT), "-o", binary)
            run(binary)


if __name__ == "__main__":
    main()
