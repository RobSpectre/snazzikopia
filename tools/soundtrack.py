"""Prepare PCM assets from the private Suno exports, preserving both takes."""
import argparse
import json
from pathlib import Path
import subprocess
import wave

ROOT = Path(__file__).resolve().parents[1]
CUES = [
    ("city", "Two Seats on the Same Side"),
    ("bowery", "Last Train to the Boardwalk"),
    ("irving", "Tin Foil Crown"),
    ("townhall", "Twenty Four Tiny Doors"),
    ("lpr", "Odd Socks in the Village"),
    ("terminal5", "Midnight Freight Elevator"),
    ("carnegie", "Carnegie in Snow"),
    ("golf", "Putter on the Throne"),
    ("marathon", "Five Boroughs at a Run"),
    ("coney", "Gulls After Closing"),
    ("date", "The Capacious Handpurse"),
    ("finale", "Two of Cups"),
]


def import_tracks(directory):
    destination = ROOT / "Content/Audio"
    destination.mkdir(exist_ok=True, parents=True)
    missing = []
    table = []
    for cue, title in CUES:
        for suffix, filename in [("", ""), ("_b", " (1)")]:
            out = destination / f"music_{cue}{suffix}.wav"
            if not out.exists():
                base = directory / ("Snazzikopia — " + title + filename)
                source = next((base.with_suffix(ext) for ext in [".wav", ".mp3"]
                               if base.with_suffix(ext).is_file()), None)
                if not source:
                    missing.append(out.stem)
                    continue
                temp = out.with_suffix(".part.wav")
                subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", source,
                                "-map_metadata", "-1", "-map", "0:a:0", "-vn",
                                "-ac", "2", "-ar", "44100", "-c:a", "pcm_s16le", temp], check=True)
                temp.replace(out)
            with wave.open(str(out), "rb") as audio:
                assert audio.getnchannels() == 2 and audio.getsampwidth() == 2
                seconds = round(audio.getnframes() / audio.getframerate(), 2)
                assert seconds > 10
            table.append(dict(asset=out.stem, title=title, take="B" if suffix else "A", seconds=seconds))
    print(f"{len(table)} audio assets, {sum(t['seconds'] for t in table)/60:.1f} minutes")
    if missing:
        print("Awaiting " + ", ".join(missing))
    else:
        (ROOT / "Notes/Score.json").write_text(json.dumps(table, indent=2) + "\n")
    return missing


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    args = parser.parse_args()
    import_tracks(args.folder)
