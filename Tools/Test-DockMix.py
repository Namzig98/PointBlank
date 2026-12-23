"""Check a real-time Unreal mixer bounce, or a window around one event.

Run Ranges/Test-Gunplay.ps1 -Audio then pass the printed WAV path here.
For a matched listening pass, compare the same camera, kit and event window.
A centered source may legitimately have identical channels. Require stereo
differences only in a capture with an audible off-axis source. Full-scale
samples flag possible overload. This does not measure true peaks or masking.
"""
import argparse
from array import array
import math
from pathlib import Path
import sys
import wave


def db(linear):
    return 20 * math.log10(linear / 32768) if linear else -math.inf


def inspect(path, start=0, duration=None, spatial=False):
    with wave.open(str(path), "rb") as src:
        if (src.getnchannels(), src.getsampwidth()) != (2, 2):
            raise ValueError("expected stereo 16-bit PCM")
        rate = src.getframerate()
        src.setpos(round(rate * start))
        frames = src.getnframes() - src.tell()
        if duration is not None:
            frames = min(frames, round(rate * duration))
        if frames <= 0:
            raise ValueError("empty listening window")
        data = array("h", src.readframes(frames))
        if len(data) != frames * 2:
            raise ValueError("truncated capture")
        if sys.byteorder != "little":
            data.byteswap()
    left, right = data[::2], data[1::2]
    levels = [db(math.sqrt(sum(x*x for x in ch) / frames)) for ch in (left, right)]
    peak = db(max(abs(min(data)), max(data)))
    rails = data.count(32767) + data.count(-32768)
    side = db(math.sqrt(sum((a-b)**2 for a, b in zip(left, right)) / frames) / 2)
    print(f"{path.name} {start:.3f}-{start + frames / rate:.3f}s "
          f"peak {peak:.2f} dBFS, RMS L/R {levels[0]:.2f}/{levels[1]:.2f}, "
          f"side {side:.2f}, full-scale samples {rails}")
    return rails == 0 and all(map(math.isfinite, levels)) and (not spatial or math.isfinite(side))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("wav", type=Path, nargs="+")
    parser.add_argument("--start", type=float, default=0, help="start in seconds")
    parser.add_argument("--duration", type=float, help="window in seconds")
    parser.add_argument("--spatial", action="store_true", help="reject identical L/R")
    args = parser.parse_args()
    if args.start < 0 or (args.duration is not None and args.duration <= 0):
        parser.error("use a nonnegative start and positive duration")
    success = True
    for path in args.wav:
        try:
            success &= inspect(path, args.start, args.duration, args.spatial)
        except (OSError, ValueError, EOFError, wave.Error, OverflowError) as exc:
            print(f"{path} {exc}", file=sys.stderr)
            success = False
    return 0 if success else 1


if __name__ == "__main__":
    sys.exit(main())
