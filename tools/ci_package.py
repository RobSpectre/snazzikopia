"""Build and archive the host's Shipping game from a fresh CI checkout."""
import argparse
import json
import os
from pathlib import Path
import platform
import stat
import subprocess
import sys
import tarfile
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
GAME = "Snazzikopia"
HOSTS = {"Windows": "Windows", "Darwin": "Mac", "Linux": "Linux"}
SKIP_NAMES = {"saved", "intermediate", "deriveddatacache", "native-tmp", "scratch",
              "logs", "temp", "tmp", "thumbs.db", "desktop.ini", "__macosx"}
SKIP_SUFFIXES = {".pdb", ".debug", ".sym", ".dsym", ".map", ".ilk", ".dmp",
                 ".log", ".tmp", ".sav", ".lnk", ".lib", ".exp"}


def linked(path):
    # Python 3.9 has no Path.is_junction(). Avoid following Windows junctions.
    return path.is_symlink() or bool(
        getattr(path.lstat(), "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT)


def runtime_files(stage, host):
    """Only walk the new game's runtime roots. Preserve framework symlinks."""
    roots = {GAME, "Engine"}
    if host == "Mac":
        roots.update({GAME + ".app", GAME + "-Mac-Shipping.app"})
    elif host == "Windows":
        roots.add(GAME + ".exe")
    else:
        roots.update({GAME + ".sh", "PlayHandheld.sh"})

    def visit(folder):
        for item in sorted(folder.iterdir()):
            if folder == stage and item.name not in roots:
                continue
            name = item.name.lower()
            if (name.startswith((".", "manifest_")) or name in SKIP_NAMES
                    or item.suffix.lower() in SKIP_SUFFIXES):
                continue
            if linked(item):
                if host == "Windows" or os.path.isabs(os.readlink(item)):
                    raise ValueError(f"Non-portable link: {item}")
                yield item
            elif item.is_dir():
                yield item
                yield from visit(item)
            elif item.is_file():
                yield item
            else:
                raise ValueError(f"Unexpected file type: {item}")

    entries = {p.relative_to(stage): p for p in visit(stage)}
    for path in entries.values():
        if path.is_symlink():
            target = path.resolve(strict=True).relative_to(stage.resolve())
            if target not in entries:
                raise ValueError(f"Missing link target in package: {path}")
    return entries


def validate(entries, host):
    def ready(name, executable=False):
        path = entries.get(Path(name))
        return (path and path.is_file() and path.stat().st_size and
                (not executable or os.name == "nt" or os.access(path, os.X_OK)))

    if host == "Windows":
        valid = ready(GAME + ".exe") and ready(f"{GAME}/Binaries/Win64/{GAME}-Win64-Shipping.exe")
    elif host == "Linux":
        valid = ready(GAME + ".sh", True) and ready(f"{GAME}/Binaries/Linux/{GAME}-Linux-Shipping", True)
    else:
        # UE can put the executable in a top-level or nested app bundle.
        valid = any(p.parent.parts[-2:] == ("Contents", "MacOS")
                    and p.parent.parent.parent.name in {GAME + ".app", GAME + "-Mac-Shipping.app"}
                    and p.name in {GAME, GAME + "-Mac-Shipping"}
                    and ready(p.parent.parent / "Info.plist") and ready(p, True)
                    for p in entries)
    if not valid:
        raise ValueError(f"Missing {host} Shipping game executable or launcher")
    # native.py always requests both Pak and IoStore. Ignore unrelated packs.
    for p in entries:
        if (p.parent.parts[-3:] == (GAME, "Content", "Paks")
                and p.name.startswith(GAME + "-") and p.suffix == ".pak"
                and all(ready(p.with_suffix(ext)) for ext in (".pak", ".ucas", ".utoc"))
                and all(ready(p.parent / name) for name in ("global.ucas", "global.utoc"))):
            return
    raise ValueError("Incomplete Shipping Pak or IoStore data")


def archive(entries, output, host):
    prefix = "Snazzikopia-" + host
    if host == "Windows":
        with zipfile.ZipFile(output, "x", compression=zipfile.ZIP_DEFLATED, compresslevel=3) as bundle:
            for name, source in entries.items():
                bundle.write(source, (Path(prefix) / name).as_posix())
    else:
        def anonymize(info):
            info.uid = info.gid = 0
            info.uname = info.gname = ""
            return info

        with tarfile.open(output, "x:gz", compresslevel=3, dereference=False) as bundle:
            for name, source in entries.items():
                bundle.add(source, (Path(prefix) / name).as_posix(), recursive=False, filter=anonymize)


def package(compact=False):
    if not os.environ.get("UE_ROOT"):
        raise ValueError("Set UE_ROOT to the Unreal Engine 5.5 installation")
    host = HOSTS.get(platform.system())
    if not host:
        raise ValueError("Supported hosts are Windows, macOS and Linux")
    dist = ROOT / "Dist"
    stage = dist / host
    extension = ".zip" if host == "Windows" else ".tar.gz"
    output = dist / "ci" / (GAME + "-" + host + extension)
    for folder in (dist, output.parent):
        folder.mkdir(exist_ok=True)
        if linked(folder):
            raise ValueError(f"Expected a local directory: {folder}")
    for path in (stage, output):
        if os.path.lexists(path):
            raise ValueError(f"Refusing to reuse {path}. Run in a fresh checkout.")

    readme = ROOT / "PLAY.md"
    if not readme.is_file() or linked(readme):
        raise ValueError("Expected a local PLAY.md")
    cmd = [sys.executable, str(ROOT / "tools/native.py"), "package"]
    if compact:
        cmd.append("--compact")
    subprocess.run(cmd, cwd=ROOT, check=True)
    if not stage.is_dir() or linked(stage):
        raise ValueError(f"Missing native package directory: {stage}")
    entries = runtime_files(stage, host)
    validate(entries, host)
    entries[Path("README.md")] = readme
    # Publish only a complete archive. An existing artifact is never replaced.
    with tempfile.TemporaryDirectory(dir=output.parent) as temp:
        pending = Path(temp) / output.name
        archive(entries, pending, host)
        if os.name == "nt":
            pending.rename(output)
        else:
            os.link(pending, output)
    return output


def preflight(target, root):
    """Fail before cooking if a runner was assigned to the wrong host or engine."""
    if target not in HOSTS.values() or HOSTS.get(platform.system()) != target:
        raise ValueError(f"Expected a {target} host, got {platform.system()}")
    if not root:
        raise ValueError("Set UE_ROOT to the Unreal Engine 5.5 installation")
    engine = Path(root).expanduser() / "Engine"
    version = json.loads((engine / "Build/Build.version").read_text(encoding="utf-8-sig"))
    if (version["MajorVersion"], version["MinorVersion"]) != (5, 5):
        raise ValueError("Expected Unreal Engine 5.5")
    from native import host_tools
    for tool in host_tools(platform.system(), engine)[1:]:
        if not tool.is_file():
            raise ValueError(f"Missing build tool {tool}")
    print(f"{target} with Unreal 5.5.{version['PatchVersion']}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compact", action="store_true", help="Limit native build workers")
    parser.add_argument("--preflight", action="store_true", help="Verify TARGET and UE_ROOT only")
    args = parser.parse_args()
    try:
        if args.preflight:
            preflight(os.environ.get("TARGET"), os.environ.get("UE_ROOT"))
        else:
            print(package(args.compact))
    except (OSError, RuntimeError, ValueError, subprocess.CalledProcessError, tarfile.TarError) as exc:
        print(f"CI package failed. {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
