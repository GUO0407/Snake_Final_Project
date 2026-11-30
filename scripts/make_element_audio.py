"""Render original elemental effects and Open JTalk spell calls to offline WAV files."""

import argparse
from pathlib import Path
import wave

import numpy as np
import pyopenjtalk


RATE = 24000


def clock(seconds):
    return np.arange(int(seconds * RATE)) / RATE


def band(t, random, low, high):
    """White noise filtered between two soft cutoff frequencies."""
    bins = np.fft.rfftfreq(len(t), 1 / RATE)
    raw = np.fft.rfft(random.normal(size=len(t)))
    fade_in = (bins / low) ** 3 / (1 + (bins / low) ** 3)
    fade_out = 1 / (1 + (bins / high) ** 4)
    signal = np.fft.irfft(raw * fade_in * fade_out, n=len(t))
    return signal / max(np.std(signal), 0.001)


def impact(t, at, length):
    elapsed = np.maximum(t - at, 0)
    return (t >= at) * np.minimum(elapsed * 290, 1) * np.exp(-elapsed / length)


# The warning uses fewer shards. The heavy version adds a low impact under the crackle.
# [Use of AI] The elemental update added separate ice warnings, impacts, and ultimate cues.
def ice(seconds, heavy, windup=False):
    t = clock(seconds)
    random = np.random.default_rng(2831 + int(seconds * 10))
    airy = band(t, random, 600, 6000)
    crunch = band(t, random, 1600, 9200)
    sound = airy * (0.07 + 0.08 * heavy) * np.sin(np.pi * t / seconds) ** 2
    shards = (0.12, 0.33, 0.45) if windup else (0.015, 0.08, 0.18, 0.28, 0.48, 0.71, 0.94)
    for at in shards:
        if at >= seconds:
            continue
        pitch = random.uniform(860, 2400)
        spark = np.sin(2 * np.pi * pitch * (t - at)) + 0.4 * np.sin(2 * np.pi * pitch * 1.59 * (t - at))
        sound += impact(t, at, random.uniform(0.025, 0.075)) * (0.28 * crunch + 0.15 * spark)
    if heavy:
        sound += impact(t, 0.045, 0.42) * (0.43 * np.sin(2 * np.pi * (56 * t - 9 * t * t)) +
                                            0.24 * band(t, random, 37, 180))
    return sound


# Layer steam and rubble under the rising bubble tones for the magma texture.
def magma(seconds, heavy, windup=False):
    t = clock(seconds)
    random = np.random.default_rng(925 + int(seconds * 10))
    steam = band(t, random, 420, 2600)
    rubble = band(t, random, 38, 260)
    flow = (0.50 + 0.30 * np.sin(2 * np.pi * (2.1 * t + 0.7 * t * t))) * np.sin(np.pi * t / seconds) ** 1.3
    sound = flow * (0.23 * rubble + 0.12 * steam)
    for at in np.arange(0.035, seconds - 0.05, 0.105 if windup else 0.083):
        pitch = random.uniform(84, 240)
        elapsed = np.maximum(t - at, 0)
        bubble = np.sin(2 * np.pi * (pitch * elapsed + 360 * elapsed**2))
        sound += impact(t, at, 0.047) * (0.18 * bubble + 0.11 * steam)
    if heavy:
        for at in (0.02, 0.23, 0.47):
            elapsed = np.maximum(t - at, 0)
            thump = np.sin(2 * np.pi * (49 * elapsed + 8 * np.log1p(elapsed * 10)))
            sound += impact(t, at, 0.41) * (0.52 * thump + 0.21 * rubble + 0.13 * steam)
    return sound


# [Use of AI] The boss audio work included rendering the Japanese spell calls offline with Open JTalk.
def call(text, voice, speed, pitch, echo):
    engine = pyopenjtalk.HTSEngine(str(voice).encode("utf-8"))
    engine.set_speed(speed)
    engine.add_half_tone(pitch)
    data = engine.synthesize(pyopenjtalk.extract_fullcontext(text, predict_nani=False))
    sample_rate = engine.get_sampling_frequency()
    # Trim leading and trailing silence before resampling the call to the effects sample rate.
    indices = np.flatnonzero(np.abs(data) > np.max(np.abs(data)) * 0.026)
    data = data[max(0, indices[0] - 400):indices[-1] + 1000]
    resampled = np.interp(np.arange(0, len(data), sample_rate / RATE), np.arange(len(data)), data)
    resampled /= max(np.max(np.abs(resampled)), 1)
    source = np.tanh(resampled * 1.6)
    # Leave room for the delayed copies to decay after the dry call.
    tail = int(0.25 * RATE)
    out = np.pad(source, (0, tail))
    for offset, gain in ((echo, 0.23), (echo * 2, 0.12)):
        start = int(offset * RATE)
        out[start:start + len(source)] += source * gain
    return out


# Leave headroom and fade both ends to avoid clicks at the file boundaries.
def save(directory, name, sound, peak):
    sound = sound / max(np.max(np.abs(sound)), 0.0001) * peak
    fade = min(240, len(sound) // 2)
    sound[:fade] *= np.linspace(0, 1, fade)
    sound[-fade:] *= np.linspace(1, 0, fade)
    with wave.open(str(directory / name), "wb") as output:
        output.setparams((1, 2, RATE, 0, "NONE", "not compressed"))
        output.writeframes((sound * 32767).astype("<i2").tobytes())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("voice", type=Path, help="NIT ATR503 M001 HTS voice model")
    args = parser.parse_args()
    directory = Path(__file__).resolve().parents[1] / "assets" / "audio"
    directory.mkdir(parents=True, exist_ok=True)
    clips = {
        "ice-warn.wav": (ice(0.55, False, True), 0.36),
        "ice-crack.wav": (ice(0.86, False), 0.53),
        "ice-age.wav": (ice(2.2, True), 0.71),
        "magma-warn.wav": (magma(0.52, False, True), 0.38),
        "magma-flow.wav": (magma(0.93, False), 0.54),
        "meteor-volcano.wav": (magma(2.35, True), 0.71),
        "meteor-call.wav": (call("リュウセイカザン！", args.voice, 1.10, -2.5, 0.070), 0.77),
        "ice-age-call.wav": (call("アイスエイジ！", args.voice, 0.95, 1.9, 0.092), 0.77),
    }
    for name, (sound, level) in clips.items():
        save(directory, name, sound, level)
        print(f"{name}: {len(sound) / RATE:.2f} s")


if __name__ == "__main__":
    main()
