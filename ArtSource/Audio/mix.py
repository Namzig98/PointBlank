"""AUDIO-01. Run python mix.py INPUT OUTPUT with numpy and scipy.

Use isolated single-shot WAVs cleared for redistribution, listed in the
associated provenance notes. Builds six variations for each slot and room.
The room response is part of each mono shot, so the engine can spatialize
it once at the shooter. Never schedule premixed bursts for live fire.
"""
import argparse
from pathlib import Path

import numpy as np
from scipy import signal
from scipy.io import wavfile

RATE = 48000
T = np.arange(int(1.2 * RATE)) / RATE
NAMES = ("pistol", "carbine", "heavy")


def rms(samples):
    return np.sqrt(np.mean(samples ** 2))


def filter_band(x, lo, hi):
    return signal.sosfilt(signal.butter(2, [lo, hi], fs=RATE, btype="bandpass", output="sos"), x)


def read(path):
    rate, x = wavfile.read(path)
    if x.dtype != np.int16 or x.size == 0 or not np.any(x):
        raise ValueError(f"Expected nonempty signed 16-bit PCM in {path}")
    x = x.astype(float) / 32768
    if x.ndim == 2:
        mono = x.mean(axis=1)
        # Avoid cancellation on wide stereo recordings.
        x = x[:, 0] if rms(mono) < .4 * rms(x) else mono
    x = signal.resample_poly(x, RATE, rate)
    x = filter_band(x, 38, 16500)
    peak = np.max(abs(x))
    start = max(0, int(np.argmax(abs(x) > .085 * peak)) - 18)
    # Retain the recorded transient. Shape the original reflections out
    # so that firing outdoors never comes with a baked indoor wash.
    shot = x[start:start + RATE // 2]
    shot = shot / max(peak * .07, rms(shot[:2400]))
    return shot


def dry_shot(source, slot, rng):
    speed = rng.uniform(.976, 1.024)
    sound = np.interp(T * RATE * speed, np.arange(len(source)), source, right=0.)
    sound *= np.exp(-np.maximum(T - .052, 0) / (.062, .069, .09)[slot])
    sound[:14] *= np.linspace(0, 1, 14)

    def noise(lo, hi):
        n = filter_band(rng.normal(size=T.size), lo, hi)
        return n / rms(n)

    # Short pressure pulse with a fast, downward pitch sweep. Keep
    # upper harmonics present for playback through small speakers.
    hz = (146, 108, 76)[slot] * rng.uniform(.95, 1.05)
    attack = np.minimum(T * 4100, 1)
    phase = 2 * np.pi * hz * (T + .009 * (1 - np.exp(-220 * T)))
    decay = (.025, .038, .057)[slot]
    body = np.sin(phase) + .23 * np.sin(phase * 2.09) + .42 * noise(62, 358)
    sound += (.52, .68, .83)[slot] * body * np.exp(-T / decay) * attack
    sound += (.26, .43, .29)[slot] * attack * noise(3200, 10200) * np.exp(-T / .005)
    # Action and return clicks fit inside the existing firing cadence.
    for delay, weight in ((.012, .18), ((.037, .055, .076)[slot], .36)):
        age = T - delay * rng.uniform(.94, 1.06)
        click = .62 * noise(900, 7800) + .48 * noise(280, 1090)
        click += .44 * np.sin(2 * np.pi * age * (2790, 2290, 1580)[slot])
        sound += weight * click * (age >= 0) * np.exp(-age / .004)
    return np.tanh(sound * .86)


def room_response(room):
    # Early wall reflections (seconds), diffuse decay, return gain and
    # high-frequency rolloff. Use a consistent acoustic space across guns.
    taps, decay, gain, top = [
        ([(.063, .095), (.122, -.046)], .095, .075, 3200),
        ([(.017, .24), (.032, -.19), (.055, .14), (.079, .106)], .175, .33, 6100),
        ([(.005, .32), (.009, -.27), (.014, .21), (.021, .18)], .063, .37, 4200),
    ][room]
    rng = np.random.default_rng(8120 + room)
    age = T - taps[0][0]
    cloud = rng.normal(size=T.size) * np.maximum(0, 1 - np.exp(-age / .017)) * np.exp(-age / decay)
    response = cloud * (gain / np.linalg.norm(cloud))
    for delay, amount in taps:
        response[round(delay * RATE)] += amount
    return filter_band(response, 165, top)


def render(dry, response, slot):
    reflections = signal.fftconvolve(dry, response)[:T.size]
    combined = filter_band(dry + reflections, 36, 17000)
    combined *= np.minimum(1, (T[-1] - T) * 28)
    # Leave transient headroom where tails overlap on automatic weapons.
    target = (.201, .219, .249)[slot]
    scale = min(.78 / np.max(abs(combined)), target / rms(combined[:4800]))
    return combined * scale


def pcm(audio):
    return np.rint(np.clip(audio, -1, 1) * 32767).astype(np.int16)


def build(inputs, output):
    output.mkdir(parents=True, exist_ok=True)
    responses = [room_response(room) for room in range(3)]
    reel = np.zeros((RATE * 15, 2))
    for slot, name in enumerate(NAMES):
        source = read(inputs / (name + ".wav"))
        rng = np.random.default_rng(2717 + slot)
        dry = [dry_shot(source, slot, rng) for _ in range(6)]
        for room, response in enumerate(responses):
            burst = np.zeros(int(1.6 * RATE))
            for variant, shot in enumerate(dry):
                mix = render(shot, response, slot)
                wavfile.write(output / f"W{slot}_{room}_{variant}.wav", RATE, pcm(mix))
                if variant < (1, 4, 3)[slot]:
                    start = round(RATE * variant * (.2, .095, .14)[slot])
                    burst[start:start + T.size] += mix
            print(name, room, "burst peak dBFS", round(20 * np.log10(np.max(abs(burst))), 1))
            start = round(RATE * (room * 5 + .2 + slot * 1.55))
            pan = (slot - 1) * .085
            reel[start:start + burst.size] += burst[:, None] * np.array([1 - pan, 1 + pan])
    wavfile.write(output.parent / "Preview.wav", RATE, pcm(reel * .69 / np.max(abs(reel))))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("inputs", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    build(args.inputs, args.output)
