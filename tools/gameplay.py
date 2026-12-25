"""Package a complete -SnazMovie capture at its native resolution and 15 fps.

Run python3 tools/gameplay.py Saved/SnazzikopiaGameplay/<timestamp>.
For a -SnazMovie -SnazStreets capture, add --streets.
Requires FFmpeg and ffprobe. The movie mode records silent frames, so the
soundtrack is a separate mix of the game's local music and effect recordings.
"""
import argparse
import json
from pathlib import Path
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
AUDIO = ROOT / "Content/Audio"
FPS = 15
RATE = 48000
# New shots before the crane move, plus the original three-second title hold.
DELIVERY_FRAMES = 10 * FPS
OPENING_EXTENSION = 3 * FPS + DELIVERY_FRAMES
BASE_FRAMES = 680 + OPENING_EXTENSION
INVITATION_FRAMES = 13 * FPS + DELIVERY_FRAMES  # End just before the scripted Start at 347.
OPENING_CUES = [(104, "cat", 1.25)]  # Fleur lets go of the letter.
HOUSE_FRAMES = 185
HOUSE_CUES = [(58, "gate", 1.2), (88, "cheer", .88)] + [
    (frame, "place", 1.65) for frame in (88, 96, 103, 111, 119, 128, 137, 147, 155)
]

# -SnazStreets. Each shot rounds separately in SnazCapture.cpp. The M14
# ride from Tribeca to Surf Avenue takes 3.708 s, or 56 ticks after boarding.
# The six-frame launch ends at 243. Accentuate the return to the handbrake,
# then follow the sustained slide and second star in TickStreetSound.
STREET_FRAMES = 335
STREET_CUES = (
    (0, "cat", 1.35), (20, "select", .65), (50, "step", .45),
    (75, "select", .65), (98, "busdoor", 1.2), (154, "busdoor", 1.2),
    (173, "step", .45), (194, "rev", .9), (194, "siren", .65),
    (216, "skid", .62), (237, "rev", .68), (245, "skid", .62),
    (274, "skid", .48), (289, "siren", .72), (318, "step", .55),
)

# Zero-based film frames, not wall time. Match the shot switches in
# SnazCapture.cpp and the sound choices in SnazBattle.cpp / SnazAudio.cpp.
# SnazAudio aliases the flight effect to jump.wav.
CUES = (
    (152, "cat", 1.9),
    (196, "select", 1.0), (217, "place", 1.8), (234, "select", 1.0),
    (246, "place", 1.6), (258, "place", 1.8), (273, "erase", 1.8),
    (282, "place", 1.8), (296, "select", 1.0), (317, "cheer", .85),
    (338, "select", 1.0), (359, "cheer", .85),
    (415, "gate", 1.0),
    (427, "putt", 1.1), (430, "select", 1.0), (442, "jump", .85),
    (470, "putt", 1.1), (473, "select", 1.0), (486, "jump", .85),
    (505, "putt", 1.1), (508, "gate", 1.05), (523, "jump", .96),
    (533, "putt", 1.0), (544, "place", 1.5), (548, "place", 1.5), (552, "place", 1.5),
    (556, "cheer", 1.1), (570, "cat", 1.2),
    (602, "dog", 1.65), (627, "lift", 2.7),
)


def inspect_frames(folder, limit=None):
    """Reject a partial frame or a gap before starting a long encode."""
    files = sorted(folder.glob("frame-[0-9][0-9][0-9][0-9][0-9].png"))[:limit]
    if not files:
        raise ValueError(f"No movie frames in {folder}")
    size = None
    for index, path in enumerate(files):
        if path.name != f"frame-{index:05}.png":
            raise ValueError(f"Missing frame {index} in {folder}")
        with path.open("rb") as image:
            header = image.read(24)
            if len(header) != 24 or header[:8] != b"\x89PNG\r\n\x1a\n":
                raise ValueError(f"Invalid PNG header in {path}")
            wh = struct.unpack(">II", header[16:24])
            if (size and size != wh) or any(n == 0 or n % 2 for n in wh):
                raise ValueError(f"Inconsistent or odd frame dimensions in {path}")
            size = wh
            image.seek(-12, 2)
            if image.read() != b"\0\0\0\0IEND\xae\x42\x60\x82":
                raise ValueError(f"Unfinished PNG in {path}")
    return len(files), size


def encode(sequences, total, extra, output, house=False, invitation=False, streets=False):
    seconds = total / FPS
    if streets:
        title, cues = "Streets", list(STREET_CUES)
    elif house:
        title, cues = "Build Together", list(HOUSE_CUES)
    elif invitation:
        title, cues = "For Jessica", list(OPENING_CUES)
    else:
        title, cues = "Date Night", list(OPENING_CUES)
        cues.extend((f + OPENING_EXTENSION, clip, gain) for f, clip, gain in CUES)
    cues.extend((frame, "place", 1.8) for frame in extra)
    if any(frame < 0 or frame >= total for frame, _, _ in cues):
        raise ValueError("A sound cue falls outside the movie")
    args = ["ffmpeg", "-nostdin", "-v", "error", "-xerror", "-cpucount", "2",
            "-filter_complex_threads", "1", "-filter_threads", "1"]
    graph = []
    for i, (folder, frames) in enumerate(sequences):
        args += ["-threads", "1", "-framerate", str(FPS), "-start_number", "0",
                 "-i", folder / "frame-%05d.png"]
        graph.append(f"[{i}:v]trim=end_frame={frames},setsar=1[v{i}]")
    video = "".join(f"[v{i}]" for i in range(len(sequences)))
    graph.append(f"{video}concat=n={len(sequences)}:v=1:a=0,format=yuv420p[film]")

    # 3,200 samples per frame keeps every impact on the input frame,
    # including events that fall on fractional milliseconds.
    samples = total * (RATE // FPS)
    music = len(sequences)
    args += ["-stream_loop", "-1", "-i", AUDIO / ("music_finale.wav" if house else "music_city.wav")]
    music_gain = .34 if streets else .81
    graph.append(f"[{music}:a]aresample={RATE},atrim=end_sample={samples},volume={music_gain}[city]")
    for i, (frame, clip, gain) in enumerate(cues):
        args += ["-i", AUDIO / f"{clip}.wav"]
        delay = frame * (RATE // FPS)
        graph.append(f"[{music+1+i}:a]aresample={RATE},volume={gain},adelay={delay}S:all=1[fx{i}]")
    layers = "[city]" + "".join(f"[fx{i}]" for i in range(len(cues)))
    graph.append(f"{layers}amix=inputs={len(cues)+1}:duration=first:normalize=0,"
                 "alimiter=limit=.85:level=0:latency=1,afade=t=in:d=0.34,"
                 f"afade=t=out:st={seconds-1.25:.6f}:d=1.25[sound]")
    args += ["-filter_complex", ";".join(graph), "-map", "[film]", "-map", "[sound]",
             "-r", str(FPS), "-c:v", "libx264", "-threads:v", "2", "-crf", "16",
             "-preset", "medium", "-c:a", "aac", "-threads:a", "1", "-b:a", "192k",
             "-movflags", "+faststart", "-metadata", "title=Snazzikopia | " + title, output]
    subprocess.run(args, check=True)


def validate(path, size, frames):
    result = subprocess.run(
        ["ffprobe", "-v", "error", "-threads", "2", "-count_frames", "-show_streams",
         "-of", "json", path], capture_output=True, text=True, check=True)
    if result.stderr:
        raise ValueError(result.stderr)
    video, audio = json.loads(result.stdout)["streams"]
    if (video["codec_name"] != "h264" or video["avg_frame_rate"] != f"{FPS}/1" or
            int(video["nb_read_frames"]) != frames or (video["width"], video["height"]) != size or
            audio["codec_name"] != "aac" or audio["channels"] != 2 or
            int(audio["sample_rate"]) != RATE or
            abs(float(audio["duration"]) - frames / FPS) > 1024 / RATE):
        raise ValueError("The encoded footage or soundtrack failed validation")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path, help="Completed Unreal movie directory")
    parser.add_argument("--append", type=Path, action="append", default=[],
                        help="Additional frame directory numbered from zero")
    parser.add_argument("--place", type=int, action="append", default=[], metavar="FRAME",
                        help="Additional placement effect at a zero-based frame in the final clip")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--house", action="store_true", help="Use a -SnazHouse capture and finale audio")
    mode.add_argument("--invitation", action="store_true", help="Export the opening through the live title")
    mode.add_argument("--streets", action="store_true", help="Use a -SnazStreets capture and street effects")
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    if args.invitation and (args.append or args.place):
        parser.error("--invitation takes only the opening of one recording")
    if args.streets:
        minimum, name = STREET_FRAMES, "Streets.mp4"
    elif args.invitation:
        minimum, name = INVITATION_FRAMES, "Invitation.mp4"
    elif args.house:
        minimum, name = HOUSE_FRAMES, "Build-Together.mp4"
    else:
        minimum, name = BASE_FRAMES, "Date-Night.mp4"
    if args.output is None:
        args.output = ROOT / "Previews" / name
    try:
        sequences = []
        total = 0
        for folder in [args.capture, *args.append]:
            frames, size = inspect_frames(folder, INVITATION_FRAMES if args.invitation else None)
            if not sequences:
                if frames < minimum:
                    raise ValueError(f"Capture incomplete, found {frames} of {minimum} frames")
                original = size
            elif size != original:
                raise ValueError(f"Frame size differs from the first sequence in {folder}")
            sequences.append((folder, frames))
            total += frames
        args.output.parent.mkdir(parents=True, exist_ok=True)
        # Replace the previous gift only after decoding the new file end to end.
        with tempfile.TemporaryDirectory(dir=args.output.parent) as scratch:
            movie = Path(scratch) / "preview.mp4"
            encode(sequences, total, args.place, movie, args.house, args.invitation, args.streets)
            validate(movie, original, total)
            movie.replace(args.output)
        print(f"{args.output}   {original[0]}x{original[1]}   {total} frames   {total/FPS:.3f}s")
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
