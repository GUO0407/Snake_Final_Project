"""Render the project's original action cues to deterministic PCM WAV files."""

from math import exp, pi, sin
from pathlib import Path
from random import Random
from struct import pack
import wave

RATE = 24000
TAU = 2 * pi


# A fixed seed keeps the noise layers reproducible when the clips are regenerated.
# [Use of AI] Codex helped build the reusable layers for the later action audio pass.
class Clip:
    def __init__(self, duration, seed):
        self.samples = [0.0] * round(duration * RATE)
        self.random = Random(seed)

    # A layer can start late in the clip, so stop mixing at the end of the sample buffer.
    def mix(self, at, duration, signal):
        first = round(at * RATE)
        for i in range(min(round(duration * RATE), len(self.samples) - first)):
            self.samples[first + i] += signal(i / RATE)

    def ring(self, at, pitch, decay, gain, attack=0.002, harmonics=0.0, drop=0.0):
        """Strike a resonator with a falling pitch and inharmonic overtones."""
        def signal(t):
            phase = TAU * (pitch * t + drop * 0.048 * (1 - exp(-t / 0.048)))
            amplitude = gain * min(1, t / attack) * exp(-t / decay)
            return amplitude * (sin(phase) + harmonics *
                                (0.65 * sin(phase * 2.17) + 0.35 * sin(phase * 4.31)))

        self.mix(at, decay * 8, signal)

    def air(self, at, duration, low, high, gain, shape="strike"):
        """Filter noise and shape it as a crack, rushing air or material friction."""
        floor = ceiling = 0.0
        lo = 1 - exp(-TAU * low / RATE)
        hi = 1 - exp(-TAU * high / RATE)

        def signal(t):
            nonlocal floor, ceiling
            grain = self.random.uniform(-1, 1)
            floor += lo * (grain - floor)
            ceiling += hi * (grain - ceiling)
            phase = t / duration
            if shape == "rush":
                envelope = sin(pi * phase) ** 1.5
            elif shape == "drag":
                envelope = min(1, t / 0.016) * (1 - phase) ** 1.5
                envelope *= 0.73 + 0.27 * sin(TAU * (19 * t - 5 * t * t))
            else:
                envelope = min(1, t / 0.001) * exp(-5.2 * phase)
            return (ceiling - floor) * envelope * gain

        self.mix(at, duration, signal)

    def glide(self, at, duration, low, high, gain, curve=0.0):
        def signal(t):
            phase = t / duration
            cycles = low * t + (high - low) * t * (phase / 2 + curve * (phase ** 2 / 3 - phase / 2))
            angle = TAU * cycles
            envelope = gain * sin(pi * phase) ** 1.35
            return envelope * (sin(angle) + 0.19 * sin(angle * 1.013) + 0.14 * sin(angle * 2.01))

        self.mix(at, duration, signal)

    # Read each reflection from the original mix so echoes do not feed back into one another.
    def space(self, reflections=((0.026, 0.18), (0.061, 0.10))):
        source = self.samples[:]
        for offset, gain in reflections:
            frames = round(offset * RATE)
            for i in range(frames, len(source)):
                self.samples[i] += source[i - frames] * gain

    # Taper the edges before setting the peak and converting the mix to signed 16-bit PCM.
    def write(self, path, peak):
        last = len(self.samples) - 1
        tapered = [sample * min(1, i / 18, (last - i) / (RATE * 0.012))
                   for i, sample in enumerate(self.samples)]
        gain = peak * 32767 / max(abs(sample) for sample in tapered)
        pcm = [round(sample * gain) for sample in tapered]
        with wave.open(str(path), "wb") as output:
            output.setparams((1, 2, RATE, 0, "NONE", ""))
            output.writeframes(pack(f"<{len(pcm)}h", *pcm))
        rms = (sum(sample * sample for sample in pcm) / len(pcm)) ** 0.5
        print(f"{path.stem:16} {len(pcm)/RATE:.2f}s   peak {max(map(abs, pcm)):5d}   RMS {rms:6.1f}")


def debris(clip, count, gain):
    for i in range(count):
        at = 0.019 + i * 0.042 + clip.random.uniform(0, 0.023)
        volume = gain / (1 + i * 0.42)
        clip.air(at, 0.089, 840, 7700, volume)
        clip.ring(at, clip.random.uniform(370, 1440), 0.031, volume * 0.30, drop=162)


def impact(clip, kind):
    metal = kind == "metal"
    heavy = kind != "body"
    clip.ring(0.0, 47 if heavy else 73, 0.13, 0.89, drop=103 if heavy else 62)
    clip.ring(0.003, 153 if heavy else 254, 0.071, 0.38, drop=153)
    clip.air(0.002, 0.21, 223, 5250 if heavy else 1690, 1.08)
    clip.air(0.009, 0.36, 54, 440, 0.93)
    if metal:
        clip.ring(0.004, 824, 0.081, 0.34, harmonics=0.45)
        clip.ring(0.012, 1437, 0.057, 0.18, harmonics=0.40)
    elif heavy:
        debris(clip, 6, 0.48)
    clip.space()


def latch(clip, at, brightness):
    for offset, pitch, volume in ((0, 211, 0.28), (0.022, 485, 0.20), (0.049, 320, 0.22)):
        clip.ring(at + offset, pitch * brightness, 0.048, volume, harmonics=0.62)
        clip.air(at + offset, 0.091, 920, 6500, 0.47)


def chime(clip, notes):
    for at, pitch, gain in notes:
        clip.ring(at, pitch, 0.31, gain, attack=0.011, harmonics=0.31)
        clip.ring(at + 0.012, pitch * 2.002, 0.168, gain * 0.29, attack=0.007)


def hatch(clip):
    latch(clip, 0.01, 1.0)
    clip.glide(0.078, 0.52, 88, 166, 0.33, curve=0.45)
    clip.air(0.095, 0.50, 160, 1770, 0.65, "drag")
    latch(clip, 0.42, 1.42)
    chime(clip, ((0.24, 587.33, 0.21), (0.45, 880.0, 0.24)))
    clip.space()


def clear(clip, final):
    latch(clip, 0.015, 1.11)
    clip.ring(0.11, 63, 0.22, 0.39, attack=0.035, drop=24)
    clip.air(0.095, 0.61, 150, 1500, 0.36, "rush")
    notes = ((0.13, 392, 0.34), (0.28, 523.25, 0.42), (0.43, 659.25, 0.37), (0.56, 783.99, 0.32))
    if final:
        notes += ((0.86, 523.25, 0.30), (0.89, 659.25, 0.28), (0.91, 1046.5, 0.37))
        clip.ring(0.78, 130.81, 0.36, 0.31, attack=0.058, harmonics=0.19)
    chime(clip, notes)
    clip.space(((0.028, 0.20), (0.067, 0.13), (0.115, 0.075)))


def turbo(clip):
    latch(clip, 0.0, 1.42)
    clip.glide(0.038, 0.61, 140, 1480, 0.47, curve=0.75)
    clip.glide(0.065, 0.49, 96, 482, 0.26, curve=0.55)
    clip.air(0.021, 0.58, 290, 4800, 0.72, "rush")
    for i in range(5):
        clip.air(0.08 + i * (0.065 - i * 0.004), 0.077, 1200, 5200, 0.30)
    clip.space()


def compact(clip):
    latch(clip, 0.0, 0.80)
    clip.glide(0.016, 0.37, 540, 102, 0.41)
    clip.air(0.02, 0.36, 260, 5000, 0.68, "drag")
    for i, at in enumerate((0.11, 0.18, 0.24, 0.29)):
        clip.ring(at, 556 - i * 93, 0.043, 0.25, harmonics=0.36, drop=66)
        clip.air(at, 0.069, 950, 6000, 0.36)
    clip.ring(0.313, 105, 0.103, 0.47, drop=82)
    clip.space()


def life(clip):
    for at in (0.013, 0.34):
        clip.ring(at, 52, 0.11, 0.46, attack=0.013, drop=26)
        clip.ring(at + 0.075, 61, 0.08, 0.37, attack=0.009, drop=19)
    chime(clip, ((0.13, 329.63, 0.26), (0.25, 493.88, 0.30), (0.46, 659.25, 0.40)))
    clip.air(0.12, 0.76, 800, 4440, 0.49, "rush")
    clip.space(((0.045, 0.22), (0.098, 0.12)))


# Use a longer cue on entry and a short layer for each following step.
def terrain(clip, fast, entry):
    period = (0.39 if fast else 0.47) if entry else (0.105 if fast else 0.145)
    if fast:
        clip.glide(0.0, period, 155 if entry else 380, 1020 if entry else 650, 0.34, curve=0.4)
        clip.air(0.0, period, 520, 6300, 0.93, "rush")
        clip.air(period * 0.34, period * 0.66, 980, 6500, 0.55, "rush")
        if entry:
            clip.ring(0.092, 96, 0.106, 0.22, attack=0.014, drop=110)
    else:
        clip.glide(0.0, period, 198 if entry else 155, 63, 0.28)
        clip.air(0.0, period, 115, 1340, 0.78, "drag")
        for i in range(4 if entry else 2):
            offset = 0.012 + i * period * 0.17
            clip.air(offset, period * 0.35, 1680, 7000, 0.74 / (1 + i * 0.42))
            clip.ring(offset, 918 - i * 117, 0.025, 0.097)
    if entry:
        clip.space()


# [Use of AI] The Stonebreaker cue combines basalt impact, rubble, and a separate recoil layer.
def shatter(clip):
    impact(clip, "basalt")
    debris(clip, 10, 1.05)
    # The friction layer outlasts the falling rubble and slows during recoil.
    clip.glide(0.13, 1.13, 256, 47, 0.34, curve=0.34)
    clip.air(0.12, 1.37, 88, 2140, 0.76, "drag")
    latch(clip, 1.18, 0.67)
    clip.space()


# Render each cue as its own file so the game can trigger it independently.
def main():
    directory = Path(__file__).resolve().parents[1] / "assets" / "audio" / "action"
    directory.mkdir(parents=True, exist_ok=True)
    cues = (
        ("wall-hit", 0.68, 0.72, lambda c: impact(c, "metal")),
        ("basalt-hit", 0.68, 0.69, lambda c: impact(c, "basalt")),
        ("body-hit", 0.48, 0.57, lambda c: impact(c, "body")),
        ("hatch-unlock", 1.03, 0.56, hatch),
        ("stage-clear", 1.42, 0.65, lambda c: clear(c, False)),
        ("run-clear", 1.87, 0.72, lambda c: clear(c, True)),
        ("cargo-pickup", 0.31, 0.36, lambda c: latch(c, 0.0, 1.37)),
        ("speed-booster", 0.81, 0.54, turbo),
        ("size-reducer", 0.64, 0.56, compact),
        ("extra-life", 1.22, 0.59, life),
        ("fast-lane", 0.53, 0.49, lambda c: terrain(c, True, True)),
        ("fast-lane-step", 0.16, 0.22, lambda c: terrain(c, True, False)),
        ("slow-lane", 0.59, 0.49, lambda c: terrain(c, False, True)),
        ("slow-lane-step", 0.18, 0.24, lambda c: terrain(c, False, False)),
        ("stonebreaker", 1.63, 0.78, shatter),
    )
    for index, (name, duration, peak, render) in enumerate(cues):
        clip = Clip(duration, 6017 + index * 101)
        render(clip)
        clip.write(directory / f"{name}.wav", peak)


if __name__ == "__main__":
    main()
