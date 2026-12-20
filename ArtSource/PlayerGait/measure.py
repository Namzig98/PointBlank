"""Summarize Range 07 -PlayerBodyCheck -GaitReview logs, in cm and seconds."""
import math
import sys

WINDOWS = [
    ("walk", 1.62, 2.03),
    ("back", 9.1, 9.64),
    ("sprint diagonal", 13.68, 14.04),
    ("strafe left", 15.9, 17.39),
    ("strafe right", 17.9, 19.49),
    ("rapid A/D", 19.5, 20.4),
    ("sprint", 20.95, 22.59),
    ("sprint reversal", 22.6, 23.6),
]


def report(path):
    with open(path, encoding="utf-8") as log:
        rows = [list(map(float, line.split("Display: Shoe ")[1].split()))
                for line in log if "Display: Shoe " in line]
    if not rows or rows[-1][0] < 23.6:
        raise ValueError(f"Incomplete GaitReview log {path}")
    print(path)
    print("                       speed  drift  seconds near floor  lowest ball")
    for name, start, end in WINDOWS:
        frames = [r for r in rows if start <= r[0] <= end]
        distance = seconds = 0.0
        # Both ends of the interval must be near the floor. Manny's neutral
        # ball height is 0.75 cm. Count sliding in either direction.
        for a, b in zip(frames, frames[1:]):
            for i in (9, 12):
                if max(a[i+2], b[i+2]) <= 2.75:
                    distance += math.dist(a[i:i+2], b[i:i+2])
                    seconds += b[0] - a[0]
        speed = sum(math.hypot(r[1], r[2]) for r in frames) / len(frames)
        low = min(min(r[11], r[14]) for r in frames)
        drift = distance / seconds if seconds else math.nan
        print(f"{name:22} {speed:5.1f} {drift:6.1f} {seconds:10.2f} {low:18.2f}")


if __name__ == "__main__":
    for filename in sys.argv[1:]:
        report(filename)
