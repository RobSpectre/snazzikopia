"""Build and verify the Snazzikopia source archive with Python 3.9+."""
import json
from pathlib import Path
import stat
import tempfile
import zipfile


ROOT = Path(__file__).resolve().parents[1]
PROJECT = "Snazzikopia"
LAUNCHERS = {"Build.command", "Build.bat"}
TOP = LAUNCHERS | {".gitignore", ".gitattributes", "Snazzikopia.uproject", "package.json", "package-lock.json"}
ICONS = {"Build/Mac/Application.icns", "Build/Windows/Application.ico", "Build/Linux/Application.png"}
CITY = "Content/Data/City.json"
CAST = "Content/Data/Cast.bin"
# The bake lists whatever lies in the two audio folders, a stray private
# recording included. Count on purpose: raise this only for a sound that may
# be published.
WAVES = 49
TYPE_FILES = {
    "Content/Data/Type/Calistoga-Regular.ttf", "Content/Data/Type/calistoga-OFL.txt",
    "Content/Data/Type/barlowcondensed-BarlowCondensed-SemiBoldItalic.ttf",
    "Content/Data/Type/barlowcondensed-OFL.txt",
    "Content/Data/Type/ibmplexmono-IBMPlexMono-Medium.ttf", "Content/Data/Type/ibmplexmono-OFL.txt",
}
REQUIRED = TOP | ICONS | TYPE_FILES | {"PLAY.md", "tools/ci_package.py",
                         "Content/Data/Art/TwoTickets.png", "Content/Data/Art/LoveNote.png",
                         "Content/Data/Art/Stickers.png", "Content/Data/Art/Pieces.png",
                         CITY, CAST, "tools/native.py", "tools/prepare.py", "tools/shade_city.py",
                         "tools/shade_pieces.py", "Config/DefaultGame.ini",
                         "Source/Snazzikopia/Snazzikopia.Build.cs", "Source/Snazzikopia.Target.cs",
                         "Source/SnazzikopiaEditor.Target.cs"}
WORKFLOWS = {".github/workflows/checks.yml", ".github/workflows/package.yml"}
TYPES = {
    "Source": {".h", ".cpp", ".cs", ".inl"},
    "Config": {".ini"},
    "src": {".js"},
    "tests": {".js", ".cpp", ".py"},
    "tools": {".py", ".mjs", ".cpp", ".sh"},
    "Notes": {".md", ".json"},
    "Previews": {".png", ".svg", ".mp4"},
}
SKIP = {"__pycache__", "node_modules", "Generated", "DerivedDataCache", "BuildCache",
        "Intermediate", "Saved", "Binaries", "Dist"}


def files(root):
    """Walk only project folders. Never descend through a link or into cached output."""
    paths = {}

    def visit(folder):
        for path in folder.iterdir():
            if path.is_symlink() or path.name in SKIP:
                continue
            key = path.relative_to(root).as_posix()
            if path.name.startswith(".") and key not in TOP | {".github"}:
                continue
            if path.is_dir():
                if folder != root or path.name in TYPES or path.name in {"Build", "Content", "Resources", ".github"}:
                    visit(path)
                continue
            if not path.is_file():
                continue
            parts = path.relative_to(root).parts
            if folder == root:
                keep = key in TOP or path.suffix == ".md"
            elif parts[0] == ".github":
                keep = key in WORKFLOWS
            elif parts[0] == "Build":
                keep = key in ICONS
            elif parts[0] == "Content":
                keep = (key in TYPE_FILES or key in {CITY, CAST}
                        or (parts[:-1] == ("Content", "Data", "Art") and path.suffix.lower() == ".png")
                        or (len(parts) == 3 and parts[1] in {"Audio", "Voice"} and path.suffix == ".wav"))
            elif parts[0] == "Resources":
                keep = (key.startswith("Resources/Mac/Assets.xcassets/") and
                        (path.name == "Contents.json" or
                         (path.parent.name == "AppIcon.appiconset" and path.suffix == ".png")))
            else:
                keep = path.suffix in TYPES[parts[0]] and key != "Notes/Intros.md"
            if keep:
                if "\\" in key or ":" in key:
                    raise ValueError(f"Nonportable file name {key}")
                paths[key] = path

    visit(root)
    missing = REQUIRED.difference(paths)
    if missing:
        raise ValueError(f"Missing project files {sorted(missing)}")
    if len({key.casefold() for key in paths}) != len(paths):
        raise ValueError("File names collide on a case-insensitive filesystem")
    audio = json.loads(paths[CITY].read_text(encoding="utf-8"))["audio"]
    waves = [("voice_" if path.parent.name == "Voice" else "") + path.stem
             for path in paths.values() if path.suffix == ".wav"]
    if len(waves) != WAVES or len({name.casefold() for name in waves}) != WAVES or sorted(audio) != sorted(waves):
        raise ValueError(f"Expected exactly the {WAVES} WAV files listed in City.json")
    return {f"{PROJECT}/{key}": paths[key] for key in sorted(paths)}


def verify(archive, sources):
    with zipfile.ZipFile(archive) as zipped:
        if zipped.namelist() != list(sources):
            raise ValueError("Archive file list differs from the project")
        for info in zipped.infolist():
            source = sources[info.filename]
            if info.file_size != source.stat().st_size:
                raise ValueError(f"Size mismatch for {info.filename}")
            if source.name in LAUNCHERS and (info.create_system != 3 or not (info.external_attr >> 16) & stat.S_IXUSR):
                raise ValueError(f"Missing executable bit for {info.filename}")
            # Reading each member to EOF checks its ZIP CRC. Compare against
            # the source too, so a stale but internally consistent ZIP fails.
            with zipped.open(info) as entry, source.open("rb") as original:
                while chunk := entry.read(1024 * 1024):
                    if chunk != original.read(len(chunk)):
                        raise ValueError(f"Content mismatch for {info.filename}")
                if original.read(1):
                    raise ValueError(f"Truncated member {info.filename}")


def build(root=ROOT):
    sources = files(root)
    target = root / "Dist" / f"{PROJECT}-Source.zip"
    if target.parent.is_symlink() or target.is_symlink():
        raise ValueError("Refusing to write through an archive symlink")
    target.parent.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=target.parent) as work:
        archive = Path(work) / target.name
        with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED, strict_timestamps=False) as zipped:
            for key, path in sources.items():
                zipped.write(path, key, compresslevel=1 if path.suffix == ".wav" else 6)
                # Write Unix permissions even when the host or checkout is Windows.
                info = zipped.getinfo(key)
                info.create_system = 3
                mode = 0o755 if path.name in LAUNCHERS or path.suffix == ".sh" else 0o644
                info.external_attr = (stat.S_IFREG | mode) << 16
        verify(archive, sources)
        archive.replace(target)
    return target


if __name__ == "__main__":
    result = build()
    print(f"Verified {result} ({result.stat().st_size:,} bytes)")
