"""Build and run Snazzikopia on the current host. Needs only Python 3.9+."""
import argparse
import json
import os
from pathlib import Path
import platform
import struct
import subprocess
import sys
import uuid

ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / "Snazzikopia.uproject"
BOOTSTRAP = ROOT / "tools/prepare.py"
RECEIPT = ROOT / "Saved/SnazPrepared.json"


def host_tools(system, engine):
    batch = engine / "Build/BatchFiles"
    bins = engine / "Binaries"
    if system == "Windows":
        return ("Win64", batch / "Build.bat", batch / "RunUAT.bat",
                bins / "Win64/UnrealEditor-Cmd.exe", bins / "Win64/UnrealEditor.exe")
    if system == "Darwin":
        host = "Mac"
        editor = bins / "Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
    elif system == "Linux":
        host = "Linux"
        editor = bins / "Linux/UnrealEditor"
    else:
        raise RuntimeError("Supported hosts are macOS, Windows and Linux.")
    build = batch / host / "Build.sh"
    if not build.exists() and (batch / "Build.sh").exists():
        build = batch / "Build.sh"
    return host, build, batch / "RunUAT.sh", editor, editor


def run(*args, env=None, timeout=None):
    print("  " + " ".join(str(arg) for arg in args), flush=True)
    subprocess.run([str(arg) for arg in args], cwd=ROOT, env=env, timeout=timeout, check=True)


def check_cast(city):
    """The sculpted characters live beside City.json. Both come from one bake."""
    path = ROOT / "Content/Data/Cast.bin"
    people = [*city.get("rigs", []), *city.get("walkers", []), *filter(None, [city.get("partner")])]
    wanted = {joint["mesh"] for rig in people for joint in rig["joints"] if joint.get("mesh")}
    wanted |= {prop["mesh"] for prop in city.get("props", [])}
    if not wanted:
        return
    if not path.is_file():
        raise RuntimeError("Missing Content/Data/Cast.bin. Restore it or run node tools/bake.mjs.")
    try:
        with path.open("rb") as stream:
            magic, version, size = struct.unpack("<4sII", stream.read(12))
            if magic != b"SNZC" or version != 1:
                raise ValueError("Unknown format")
            meshes = json.loads(stream.read(size))["meshes"]
        room = path.stat().st_size - 12 - size
        whole = all(lod["vo"] + 28 * lod["v"] <= room and lod["io"] + 4 * lod["i"] <= room
                    for mesh in meshes for lod in mesh["lods"])
        names = {mesh["id"] for mesh in meshes}
    except (KeyError, TypeError, ValueError, struct.error) as exc:
        raise RuntimeError(f"Cannot read Content/Data/Cast.bin. {exc}") from exc
    if not whole:
        raise RuntimeError("Content/Data/Cast.bin is cut short. Restore it or run node tools/bake.mjs.")
    missing = sorted(wanted - names)
    if missing:
        raise RuntimeError(f"Cast.bin and City.json come from different bakes. Missing {', '.join(missing[:5])}.")


def check_project():
    """Catch incomplete extractions before compiling the editor module."""
    for path in (PROJECT, BOOTSTRAP):
        if not path.is_file():
            raise RuntimeError(f"Missing {path.name}. Unpack the complete project and try again.")
    city_path = ROOT / "Content/Data/City.json"
    if not city_path.is_file():
        raise RuntimeError("Missing Content/Data/City.json. Restore it or run node tools/bake.mjs.")
    try:
        city = json.loads(city_path.read_text(encoding="utf8"))
    except ValueError as exc:
        raise RuntimeError(f"Cannot read Content/Data/City.json. {exc}") from exc
    audio = city.get("audio") if isinstance(city, dict) else None
    if (not isinstance(audio, list) or city.get("schema") != 1
            or not all(isinstance(name, str) for name in audio)
            or len({name.lower() for name in audio}) != len(audio)):
        raise RuntimeError("Invalid audio manifest or schema in Content/Data/City.json.")
    check_cast(city)

    # Match the source naming and lowercase receipt keys in tools/prepare.py.
    sources = [prefix + path.stem for folder, prefix in (("Voice", "voice_"), ("Audio", ""))
               for path in (ROOT / "Content" / folder).glob("*.wav") if path.is_file()]
    missing = sorted(set(audio) - set(sources))
    if missing:
        raise RuntimeError(f"Missing WAV sources in Content/Voice or Content/Audio for {', '.join(missing)}.")
    if len(sources) != len(audio):
        raise RuntimeError("Extra or duplicate WAV sources. Check Content/Voice and Content/Audio against City.json.")
    return sorted(name.lower() for name in audio)


def build_game(mode, engine_root, compact=False, handheld=False):
    house = mode in ("house", "house-movie")
    streets = mode in ("streets", "streets-movie")
    if house or streets:
        mode = "movie" if mode.endswith("-movie") else "demo"
    engine = engine_root.resolve() / "Engine"
    host, build, uat, commandlet, editor = host_tools(platform.system(), engine)
    for tool in (build, commandlet, uat if mode == "package" else editor):
        if not tool.is_file():
            raise RuntimeError(f"Missing {tool}\nSet UE_ROOT to the Unreal 5.5 folder containing Engine.")
    waves = check_project()
    build_args = []
    editor_args = []
    window = []
    env = os.environ.copy()
    if compact:
        build_args.append("-MaxParallelActions=1")
        # Keep shader compilation to a small number of workers during startup.
        unused = max(0, (os.cpu_count() or 2) - 1)
        editor_args.append(
            f"-ini:Engine:[DevOptions.Shaders]:NumUnusedShaderCompilingThreads={unused},"
            f"[DevOptions.Shaders]:NumUnusedShaderCompilingThreadsDuringGame={unused},"
            "[DevOptions.Shaders]:ShaderCompilerCoreCountThreshold=9999")
        if host == "Linux":
            scratch = ROOT / "Dist/native-tmp"
            scratch.mkdir(parents=True, exist_ok=True)
            env["TMPDIR"] = str(scratch)
    if compact or mode in ("demo", "movie"):
        width, height = (960, 540) if compact else ((1280, 720) if mode == "movie" else (1600, 900))
        window = ["-windowed", f"-ResX={width}", f"-ResY={height}"]

    if handheld:
        if not window:
            window = ["-windowed", "-ResX=1280", "-ResY=720"]
        window.append("-SnazHandheld")

    print("Compiling the native editor module...", flush=True)
    run(build, "SnazzikopiaEditor", host, "Development", f"-Project={PROJECT}",
        "-WaitMutex", "-NoHotReloadFromIDE", *build_args, env=env)

    # A new per-launch receipt prevents a stale asset or a skipped commandlet
    # from being mistaken for a successful import.
    nonce = uuid.uuid4().hex
    print("Preparing the lights and recordings...", flush=True)
    # SoundWave import needs the runtime decoder factories even in a commandlet.
    run(commandlet, PROJECT, "-run=pythonscript", f"-script={BOOTSTRAP.as_posix()}",
        "-AllowCommandletAudio", "-unattended", "-nop4", "-nosplash", "-stdout", "-FullStdOutLogOutput",
        *editor_args, env=dict(env, SNAZ_PREPARE_TOKEN=nonce))
    try:
        receipt = json.loads(RECEIPT.read_text(encoding="utf8"))
    except (OSError, ValueError):
        receipt = None
    if not isinstance(receipt, dict) or receipt.get("token") != nonce or receipt.get("waves") != waves:
        raise RuntimeError("Asset preparation did not finish. Check Saved/Logs/Snazzikopia.log.")

    if mode in ("play", "demo", "movie"):
        if mode in ("demo", "movie"):
            print("Demo saves are disabled. Press Escape to take control.", flush=True)
            print(f"Gameplay frames go to {ROOT / 'Saved/SnazzikopiaGameplay'}", flush=True)
            window.append("-SnazCapture")
            if house:
                window.append("-SnazHouse")
            if streets:
                window.append("-SnazStreets")
            if mode == "movie":
                window.extend(["-SnazMovie", "-nosound"])
        run(editor, PROJECT, "/Engine/Maps/Entry", "-game", "-nosplash", *window, *editor_args, env=env)
    elif mode == "smoke":
        passed = ROOT / "Saved/SnazSmoke.ok"
        passed.unlink(missing_ok=True)
        run(commandlet, PROJECT, "/Engine/Maps/Entry", "-game", "-SnazSmoke", "-unattended",
            "-nosound", "-nosplash", "-stdout", *window, *editor_args, env=env, timeout=900)
        if not passed.exists() or passed.read_text(encoding="ascii").strip() != "passed":
            raise RuntimeError("Unreal closed before the Snazzikopia startup check completed.")
        print("The native startup check passed.")
    elif mode == "package":
        dest = ROOT / "Dist"
        # UAT launches separate build and cooker subprocesses. Pass the
        # memory limits through so they apply after editor preparation too.
        package_args = []
        if compact:
            package_args.extend(["-ubtargs=" + " ".join(build_args),
                                 "-AdditionalCookerOptions=" + " ".join(editor_args)])
        run(uat, "BuildCookRun", f"-project={PROJECT}", f"-platform={host}",
            "-clientconfig=Shipping", "-nop4", "-unattended", "-build", "-cook",
            "-map=/Engine/Maps/Entry", "-stage", "-pak", "-iostore", "-package",
            "-archive", f"-archivedirectory={dest}", "-prereqs", "-utf8output", *package_args, env=env)
        if host == "Linux" and (dest / "Linux/Snazzikopia.sh").is_file():
            launcher = dest / "Linux/PlayHandheld.sh"
            launcher.write_bytes((ROOT / "tools/PlayHandheld.sh").read_bytes())
            launcher.chmod(0o755)
        print(f"Native archive written under {dest}")
    else:
        print(f"Ready to open {PROJECT}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=("play", "demo", "movie", "house", "house-movie", "streets", "streets-movie", "prepare", "smoke", "package"), nargs="?", default="play")
    parser.add_argument("--handheld", action="store_true", help="Target 60 fps with reduced scene cost in play, demo and smoke modes")
    parser.add_argument("--compact", action="store_true",
                        help="Limit editor build workers and use a 960 x 540 game window.")
    args = parser.parse_args()
    root = os.environ.get("UE_ROOT")
    if not root:
        parser.error("Set UE_ROOT or start from Build.command or Build.bat.")
    try:
        build_game(args.mode, Path(root).expanduser(), compact=args.compact, handheld=args.handheld)
    except (OSError, RuntimeError, ValueError, subprocess.SubprocessError) as exc:
        print(f"Build stopped. {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
