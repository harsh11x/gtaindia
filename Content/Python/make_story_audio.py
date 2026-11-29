"""Synthesise the opening scene's placeholder sound and import it as SoundWave assets.

Everything is generated from sine waves and filtered noise with the Python standard library, so the
project owns all of it; no sample, loop or recording comes from anywhere else (see
docs/ASSET_LICENSES.md). The WAV sources are written to ArtSource/Audio/Story/, outside Content, so
the editor never imports them by accident, and are imported to /Game/Audio/Story.

The engine and siren beds are seamless loops: the tail is crossfaded into the head, so the C++ side
can hold one audio component open for the whole scene instead of re-cueing a one-shot.

Usage:
    scripts/run_py.sh Content/Python/make_story_audio.py

Prints one greppable line: STORY_AUDIO_RESULT=created:N updated:N failed:N
"""

import array
import math
import os
import random
import wave

import unreal

SAMPLE_RATE = 32000
ASSET_DIR = "/Game/Audio/Story"
SOURCE_DIR = os.path.join(unreal.Paths.project_dir(), "ArtSource", "Audio", "Story")


# ----------------------------------------------------------------------------- small DSP helpers


def noise(count, rng):
    return [rng.uniform(-1.0, 1.0) for _ in range(count)]


def lowpass(samples, cutoff):
    """One-pole low-pass; enough to shape noise into something with a body."""
    alpha = 1.0 - math.exp(-2.0 * math.pi * cutoff / SAMPLE_RATE)
    out = []
    previous = 0.0
    for sample in samples:
        previous += alpha * (sample - previous)
        out.append(previous)
    return out


def highpass(samples, cutoff):
    return [sample - low for sample, low in zip(samples, lowpass(samples, cutoff))]


def decay(count, tau, attack=0.003):
    """Exponential decay envelope with a short attack, so nothing starts with a click."""
    attack_samples = max(1, int(attack * SAMPLE_RATE))
    out = []
    for index in range(count):
        value = math.exp(-index / (tau * SAMPLE_RATE))
        if index < attack_samples:
            value *= index / attack_samples
        out.append(value)
    return out


def apply_envelope(samples, envelope):
    return [sample * gain for sample, gain in zip(samples, envelope)]


def mix(target, source, at=0.0, gain=1.0):
    start = int(at * SAMPLE_RATE)
    for index, sample in enumerate(source):
        position = start + index
        if 0 <= position < len(target):
            target[position] += sample * gain


def normalize(samples, peak=0.9):
    loudest = max(abs(sample) for sample in samples) or 1.0
    scale = peak / loudest
    return [sample * scale for sample in samples]


def loopify(samples, fade=0.3):
    """Crossfade the tail into the head, then drop the tail: the result loops without a seam."""
    count = min(int(fade * SAMPLE_RATE), len(samples) // 4)
    head = []
    for index in range(count):
        blend = index / max(1, count - 1)
        head.append(samples[index] * blend + samples[len(samples) - count + index] * (1.0 - blend))
    return head + samples[count:len(samples) - count]


def thump(count, frequency, tau, gain=1.0):
    envelope = decay(count, tau)
    return [gain * math.sin(2.0 * math.pi * frequency * index / SAMPLE_RATE) * envelope[index]
            for index in range(count)]


def burst(count, rng, cutoff, tau, gain=1.0, high=0.0, attack=0.002):
    shaped = noise(count, rng)
    shaped = highpass(shaped, high) if high > 0.0 else shaped
    shaped = lowpass(shaped, cutoff)
    return [value * gain for value in apply_envelope(shaped, decay(count, tau, attack))]


# ---------------------------------------------------------------------------------- the nine cues


def make_engine(rng):
    """Diesel idle: firing harmonics plus intake hiss, 3 s seamless."""
    length = int(3.0 * SAMPLE_RATE)
    out = [0.0] * length
    firing = 41.0
    partials = ((1, 1.0), (2, 0.55), (3, 0.30), (5, 0.16), (8, 0.08))

    for index in range(length):
        time = index / SAMPLE_RATE
        # Slight speed wander, as an idling engine never sits exactly on one note.
        wander = 1.0 + 0.004 * math.sin(2.0 * math.pi * 0.7 * time) \
            + 0.002 * math.sin(2.0 * math.pi * 3.1 * time)
        value = 0.0
        for harmonic, amplitude in partials:
            value += amplitude * math.sin(2.0 * math.pi * firing * harmonic * time * wander + harmonic)
        out[index] = value * 0.32

    hiss = lowpass(noise(length, rng), 700.0)
    for index in range(length):
        time = index / SAMPLE_RATE
        out[index] += hiss[index] * 0.9 * (0.75 + 0.25 * math.sin(2.0 * math.pi * 2.3 * time))

    return loopify(normalize(out, 0.9), 0.35)


def make_siren(rng):
    """Two-tone horn siren, 4 s seamless: 0.5 s on each pitch with a 70 ms glide between them."""
    length = int(4.0 * SAMPLE_RATE)
    out = []
    phase = 0.0
    half = 0.5
    pitches = (760.0, 980.0)

    for index in range(length):
        time = index / SAMPLE_RATE
        step = int(time / half)
        frequency = pitches[step % 2]
        into = time - step * half
        if into < 0.07:
            previous = pitches[(step - 1) % 2]
            blend = into / 0.07
            blend = blend * blend * (3.0 - 2.0 * blend)
            frequency = previous + (frequency - previous) * blend
        frequency *= 1.0 + 0.012 * math.sin(2.0 * math.pi * 5.5 * time)
        phase += 2.0 * math.pi * frequency / SAMPLE_RATE
        out.append(math.sin(phase) + 0.30 * math.sin(3.0 * phase) + 0.12 * math.sin(2.0 * phase))

    return loopify(normalize(out, 0.8), 0.3)


def make_door_open(rng):
    """Hinge creak, latch click, then the door swinging out and a rattle."""
    out = [0.0] * int(1.35 * SAMPLE_RATE)

    # Creak: a rough saw whose pitch climbs as the hinge turns.
    creak_length = int(0.45 * SAMPLE_RATE)
    creak = []
    phase = 0.0
    for index in range(creak_length):
        time = index / SAMPLE_RATE
        frequency = 150.0 + 70.0 * (time / 0.45) + 9.0 * math.sin(2.0 * math.pi * 23.0 * time)
        phase += 2.0 * math.pi * frequency / SAMPLE_RATE
        saw = (phase / math.pi) % 2.0 - 1.0
        creak.append((saw + rng.uniform(-0.25, 0.25)) * 0.35)
    creak = lowpass(creak, 1200.0)
    creak = apply_envelope(creak, decay(creak_length, 0.35, attack=0.02))
    mix(out, creak, 0.0, 0.8)

    mix(out, burst(int(0.02 * SAMPLE_RATE), rng, 6000.0, 0.005, 0.35, high=1800.0), 0.15)
    mix(out, thump(int(0.2 * SAMPLE_RATE), 78.0, 0.06, 0.55), 0.62)
    mix(out, burst(int(0.12 * SAMPLE_RATE), rng, 2500.0, 0.03, 0.30, high=250.0), 0.62)
    mix(out, burst(int(0.02 * SAMPLE_RATE), rng, 7000.0, 0.004, 0.28, high=2600.0), 1.0)
    mix(out, burst(int(0.02 * SAMPLE_RATE), rng, 7000.0, 0.004, 0.22, high=2600.0), 1.08)

    return normalize(out, 0.85)


def make_door_close(rng):
    """A heavy steel door: body thunk, latch clack, a small metallic ring."""
    out = [0.0] * int(0.6 * SAMPLE_RATE)
    mix(out, thump(int(0.3 * SAMPLE_RATE), 62.0, 0.09, 0.8), 0.0)
    mix(out, thump(int(0.25 * SAMPLE_RATE), 124.0, 0.06, 0.4), 0.0)
    mix(out, burst(int(0.1 * SAMPLE_RATE), rng, 1800.0, 0.025, 0.45, high=200.0), 0.0)
    mix(out, burst(int(0.02 * SAMPLE_RATE), rng, 8000.0, 0.004, 0.35, high=3000.0), 0.12)

    ring_length = int(0.18 * SAMPLE_RATE)
    ring = [0.16 * math.sin(2.0 * math.pi * 1120.0 * index / SAMPLE_RATE) for index in range(ring_length)]
    mix(out, apply_envelope(ring, decay(ring_length, 0.05)), 0.12)

    return normalize(out, 0.9)


def make_scuffle(rng):
    """Five seconds of boots on tarmac, cloth and two body hits: the haul from the car."""
    out = [0.0] * int(5.0 * SAMPLE_RATE)

    scuffs = (0.0, 0.22, 0.5, 0.63, 0.95, 1.2, 1.5, 1.9, 2.15, 2.5, 2.8, 2.98,
              3.3, 3.62, 3.9, 4.18, 4.5, 4.75)
    for order, start in enumerate(scuffs):
        intensity = 0.55 + 0.45 * (order / float(len(scuffs) - 1))
        length = int(rng.uniform(0.07, 0.12) * SAMPLE_RATE)
        mix(out, burst(length, rng, 2600.0, 0.035, 0.55 * intensity, high=280.0, attack=0.004),
            start + rng.uniform(-0.015, 0.015))
        mix(out, thump(int(0.09 * SAMPLE_RATE), 88.0, 0.03, 0.20 * intensity), start)

    # Cloth: band-limited noise breathing in and out as they grab and haul him.
    cloth_length = int(4.9 * SAMPLE_RATE)
    cloth = highpass(lowpass(noise(cloth_length, rng), 2400.0), 500.0)
    for index in range(cloth_length):
        time = index / SAMPLE_RATE
        cloth[index] *= 0.10 + 0.06 * math.sin(2.0 * math.pi * 1.7 * time) \
            + 0.05 * math.sin(2.0 * math.pi * 0.6 * time)
    mix(out, cloth, 0.05)

    for start in (1.62, 3.05, 3.85):
        mix(out, thump(int(0.18 * SAMPLE_RATE), 70.0, 0.05, 0.55), start)
        mix(out, burst(int(0.08 * SAMPLE_RATE), rng, 900.0, 0.02, 0.3, high=120.0), start)

    return normalize(out, 0.9)


def make_body_fall(rng):
    """A body hitting the road: low thud, a slap, then dust."""
    out = [0.0] * int(0.75 * SAMPLE_RATE)
    mix(out, thump(int(0.35 * SAMPLE_RATE), 48.0, 0.10, 0.9))
    mix(out, thump(int(0.3 * SAMPLE_RATE), 96.0, 0.07, 0.45))
    mix(out, thump(int(0.25 * SAMPLE_RATE), 144.0, 0.05, 0.22))
    mix(out, burst(int(0.12 * SAMPLE_RATE), rng, 1400.0, 0.03, 0.55, high=150.0))
    mix(out, burst(int(0.5 * SAMPLE_RATE), rng, 5000.0, 0.16, 0.14, high=1400.0), 0.03)
    return normalize(out, 0.9)


def make_spit(rng):
    """Short and wet: a hiss of air, the spit itself, then it lands."""
    out = [0.0] * int(0.32 * SAMPLE_RATE)
    mix(out, burst(int(0.05 * SAMPLE_RATE), rng, 6000.0, 0.012, 0.45, high=900.0), 0.0)
    mix(out, burst(int(0.06 * SAMPLE_RATE), rng, 5000.0, 0.018, 0.8, high=1200.0), 0.03)

    # The "pt" of it: a fast downward sweep, which reads as a tongue releasing.
    sweep_length = int(0.09 * SAMPLE_RATE)
    sweep = []
    phase = 0.0
    for index in range(sweep_length):
        frequency = 1400.0 - 1050.0 * (index / sweep_length)
        phase += 2.0 * math.pi * frequency / SAMPLE_RATE
        sweep.append(math.sin(phase) * 0.28)
    mix(out, apply_envelope(sweep, decay(sweep_length, 0.03)), 0.03)

    mix(out, burst(int(0.1 * SAMPLE_RATE), rng, 7000.0, 0.03, 0.16, high=2200.0), 0.19)
    return normalize(out, 0.8)


def make_footstep(rng):
    """One boot on gritty tarmac."""
    out = [0.0] * int(0.3 * SAMPLE_RATE)
    mix(out, burst(int(0.09 * SAMPLE_RATE), rng, 1900.0, 0.03, 0.55, high=120.0, attack=0.002))
    mix(out, thump(int(0.1 * SAMPLE_RATE), 64.0, 0.035, 0.35))
    for _ in range(6):
        start = rng.uniform(0.0, 0.08)
        mix(out, burst(int(0.004 * SAMPLE_RATE), rng, 9000.0, 0.001, 0.10, high=2500.0), start)
    return normalize(out, 0.7)


def make_water_splash(rng):
    """A bucket of water thrown over a face: impact, bubbles, then it drips off him."""
    out = [0.0] * int(1.7 * SAMPLE_RATE)
    mix(out, burst(int(0.5 * SAMPLE_RATE), rng, 6500.0, 0.14, 0.95, high=350.0, attack=0.002))
    mix(out, thump(int(0.3 * SAMPLE_RATE), 55.0, 0.09, 0.5))

    for start in (0.08, 0.17, 0.26, 0.4, 0.55, 0.72, 0.95, 1.15):
        length = int(rng.uniform(0.04, 0.09) * SAMPLE_RATE)
        rise = rng.uniform(900.0, 1700.0)
        fall = rng.uniform(350.0, 700.0)
        bubble = []
        phase = 0.0
        for index in range(length):
            blend = index / length
            frequency = rise + (fall - rise) * blend
            phase += 2.0 * math.pi * frequency / SAMPLE_RATE
            bubble.append(math.sin(phase) * (1.0 - blend) * 0.25)
        mix(out, bubble, start)

    for _ in range(14):
        mix(out, burst(int(0.004 * SAMPLE_RATE), rng, 9000.0, 0.0012, rng.uniform(0.02, 0.06),
                       high=2500.0), rng.uniform(0.5, 1.62))

    return normalize(out, 0.9)


# name, asset name, looping, generator
CUES = (
    ("S_Siren", True, make_siren),
    ("S_Engine", True, make_engine),
    ("S_DoorOpen", False, make_door_open),
    ("S_DoorClose", False, make_door_close),
    ("S_Scuffle", False, make_scuffle),
    ("S_BodyFall", False, make_body_fall),
    ("S_Spit", False, make_spit),
    ("S_Footstep", False, make_footstep),
    ("S_WaterSplash", False, make_water_splash),
)


# ------------------------------------------------------------------------------- writing/importing


def write_wav(path, samples):
    pcm = array.array("h")
    for sample in samples:
        pcm.append(int(max(-1.0, min(1.0, sample)) * 32767))
    with wave.open(path, "wb") as handle:
        handle.setnchannels(1)
        handle.setsampwidth(2)
        handle.setframerate(SAMPLE_RATE)
        handle.writeframes(pcm.tobytes())
    return len(samples) / float(SAMPLE_RATE)


def import_cue(asset_name, filename, looping):
    asset_path = "{}/{}".format(ASSET_DIR, asset_name)
    existed = unreal.EditorAssetLibrary.does_asset_exist(asset_path)

    task = unreal.AssetImportTask()
    task.set_editor_property("filename", filename)
    task.set_editor_property("destination_path", ASSET_DIR)
    task.set_editor_property("destination_name", asset_name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

    if not unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        unreal.log_error("[story-audio] import produced no asset at {}".format(asset_path))
        return None

    sound = unreal.EditorAssetLibrary.load_asset(asset_path)
    if sound and looping:
        # The C++ keeps one audio component open for a bed, so the flag has to be on the asset.
        try:
            sound.set_editor_property("looping", True)
            unreal.EditorAssetLibrary.save_loaded_asset(sound)
        except Exception as error:  # noqa: BLE001 - report, the engine decides what is exposed
            unreal.log_warning("[story-audio] {} could not be marked looping: {}".format(
                asset_path, error))

    flag = "unavailable"
    if sound:
        try:
            flag = str(sound.get_editor_property("looping"))
        except Exception:  # noqa: BLE001
            flag = "unavailable"
    unreal.log("[story-audio] {} {} looping={}".format(
        "updated" if existed else "created", asset_path, flag))
    return existed


def main():
    os.makedirs(SOURCE_DIR, exist_ok=True)
    unreal.log("[story-audio] writing sources to {}".format(SOURCE_DIR))

    created = 0
    updated = 0
    failed = 0
    for asset_name, looping, generator in CUES:
        filename = os.path.join(SOURCE_DIR, asset_name + ".wav")
        seconds = write_wav(filename, generator(random.Random(asset_name)))
        existed = import_cue(asset_name, filename, looping)
        if existed is None:
            failed += 1
            unreal.log_error("[story-audio] {} failed ({:.2f} s)".format(asset_name, seconds))
        elif existed:
            updated += 1
        else:
            created += 1

    print("STORY_AUDIO_RESULT=created:{} updated:{} failed:{}".format(created, updated, failed))


main()
