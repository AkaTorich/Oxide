# Oxide: writes the factory banks, data/banks/NN_<name>.oxidebank: 512 voices in ten banks, one a kind of sound -
# Bass, Leads, Brass, Keys, Plucks, Pads, FX, Arp, Psytrance, Acid. Every voice is set by hand, knob by knob, as one
# would set the instrument's panel for that sound; nothing is made by a formula but its VOLUME: every voice is played
# by the plugin and its VOLUME set so that all of them are equally loud. The banks are tools/factory/b01_bass.py ...
# b10_acid.py; tools/factory/voice.py has the Init sound and the helpers they are written with.
#   python tools/make_factory.py           writes the banks with the loudness measured before (factory/levels.tsv)
#   python tools/make_factory.py --level   plays the voices set since anew first (needs the built OxideTest), then
#                                          writes; with --all every voice
#   python tools/make_factory.py --only b01_bass,b02_leads   a look at some banks, every voice with its figures
# (from the project's folder). The script checks every value against its range, that something sounds (a source goes
# into the filter: the drive not at its end and an oscillator or the noise in the mix - a filter that sings by itself
# needs them to start it too), that no two voices share a name, that no bank holds more than a page of the PRESETS
# tab and that there are 512. A voice lists only what it changes from the Init sound; the file only what differs.
#
# The loudness: a voice is played as its kind is played (phrase_of below; tests/loudness.h has the phrases) with
# VOLUME all the way up; the loudest 200 ms (LUFS) and the peak are kept in factory/levels.tsv beside a stamp of the
# voice's knobs. VOLUME is then turned down to TARGET, or as far as keeps the peak under CEILING; a voice too quiet
# to reach TARGET stays all the way up. A voice whose knobs were changed since has another stamp: --level.
import hashlib
import importlib
import math
import os
import subprocess
import sys
import xml.sax.saxutils as sax

HERE = os.path.dirname(os.path.abspath(__file__))
PROJECT = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(HERE, "factory"))

from voice import PLAIN, SWITCHES, OFF, OSC1, SWITCH_WAVE, ARP, ARP_HOLD, DUO, DUO_HOLD, F16  # noqa: E402

BANKS = ["b01_bass", "b02_leads", "b03_brass", "b04_keys", "b05_plucks", "b06_pads", "b07_fx", "b08_arp",
         "b09_psytrance", "b10_acid"]
TOTAL = 512
PAGE = 64       # the voices one page of the PRESETS tab shows

TARGET = -16.0                  # LUFS, the loudest 200 ms of the phrase
CEILING = -1.0                  # dB of full scale, the phrase's peak
LEVELS = os.path.join(HERE, "factory", "levels.tsv")
TEST = os.path.join(PROJECT, "build", "OxideTest_artefacts", "Release", "OxideTest.exe")
WORK = os.path.join(PROJECT, "build", "factory")

# how a bank's voices are played when their loudness is measured. The instrument's keyboard begins at the C an octave
# under middle C (MIDI 48): its basses are set for the keys from there up, at 16' or 32'
PHRASES = {"Bass": "bass:+12", "Leads": "lead", "Brass": "lead", "Keys": "line", "Plucks": "line", "Pads": "pad",
           "FX": "fx", "Arp": "arp", "Acid": "lead:-12"}


def value_text(v):
    return ("%.4f" % v).rstrip("0").rstrip(".")


def phrase_of(bank_name, sound):
    """the phrase a voice's loudness is measured with: by what it is and how it is set"""
    low = sound["octave"] <= F16
    if sound["function"] in (ARP, ARP_HOLD):
        return "arp"
    if sound["function"] in (DUO, DUO_HOLD):
        return "duo"
    if bank_name == "Psytrance":
        # its basses roll in sixteenths, its pads and risers swell, the rest are lines
        attack = 0.0005 * (16.0 / 0.0005) ** sound["env1_a"]
        decay = 0.0005 * (64.0 / 0.0005) ** sound["env1_d"]
        if attack > 0.3:
            return "pad"
        if low and sound["env1_s"] <= 0.005 and decay <= 0.7:
            return "roll:+12"
        return "lead:-12" if low else "lead"
    phrase = PHRASES[bank_name]
    if low and phrase in ("lead", "line", "fx", "pad"):
        return phrase + ":-12"
    return phrase


def stamp_of(changes, play):
    """the voice's knobs but VOLUME and the phrase it is played with, as a short stamp"""
    sound = dict(PLAIN, **changes)
    text = play + " " + " ".join("%s=%s" % (key, value_text(float(sound[key]))) for key in PLAIN if key != "volume")
    return hashlib.md5(text.encode("ascii")).hexdigest()[:10]


def load(only=None):
    """the banks: (file stem, name, [(voice's name, phrase, changes)])"""
    banks = []
    for module_name in BANKS:
        if only and module_name not in only:
            continue
        module = importlib.import_module(module_name)
        voices = []
        for name, kind, changes in module.VOICES:
            if kind != module.NAME:
                raise SystemExit("%s stands in the bank %s but is made for %s" % (name, module.NAME, kind))
            voices.append((name, phrase_of(module.NAME, dict(PLAIN, **changes)), changes))
        banks.append((module.STEM, module.NAME, voices))
    return banks


def sources(sound):
    # what reaches the first section, by the mix's law (src/engine/voice.cpp): OSC BALANCE and NOISE BALANCE keep both
    # sides full in the middle, FILTER DRIVE's left end shuts the whole mix; oscillator 2 at OSC1 takes oscillator 1's
    # waveform, a special waveform stands in for the switch's
    if sound["filter_drive"] < 0.002:
        return 0.0
    oscillators = min(1.0, 2.0 * (1.0 - sound["noise_balance"]))
    sounds1 = sound["osc1_wave"] != OFF or sound["osc1_special"] != SWITCH_WAVE
    sounds2 = sound["osc2_special"] != SWITCH_WAVE or (sound["osc2_wave"] != OSC1 or sounds1)
    level1 = oscillators * min(1.0, 2.0 * (1.0 - sound["osc_balance"])) if sounds1 else 0.0
    level2 = oscillators * min(1.0, 2.0 * sound["osc_balance"]) if sounds2 else 0.0
    noise = min(1.0, 2.0 * sound["noise_balance"])
    return level1 + level2 + noise


def check(banks, whole=True):
    names = set()
    stems = set()
    total = 0
    for stem, bank_name, voices in banks:
        if stem in stems:
            raise SystemExit("two banks are written to %s" % stem)
        stems.add(stem)
        if not 0 < len(voices) <= PAGE:
            raise SystemExit("the bank %s has %d voices: one page holds %d" % (bank_name, len(voices), PAGE))
        total += len(voices)
        for voice_name, play, changes in voices:
            if voice_name in names:
                raise SystemExit("two voices are called %s" % voice_name)
            names.add(voice_name)
            for key, value in changes.items():
                if key not in PLAIN:
                    raise SystemExit("%s: unknown parameter %s" % (voice_name, key))
                top = SWITCHES.get(key, 1.0)
                if not 0.0 <= float(value) <= top:
                    raise SystemExit("%s: %s = %s is out of 0 ... %s" % (voice_name, key, value, top))
                if key in SWITCHES and float(value) != int(value):
                    raise SystemExit("%s: %s is a switch, %s is not one of its positions" % (voice_name, key, value))
            if "volume" in changes:
                raise SystemExit("%s: VOLUME is set by the loudness, not by hand" % voice_name)
            if sources(dict(PLAIN, **changes)) <= 0.0:
                raise SystemExit("%s: nothing goes into the filter: it makes no sound" % voice_name)
    if whole and total != TOTAL:
        raise SystemExit("the banks have %d voices, not %d" % (total, TOTAL))


def write_plan(path, banks):
    """every voice with VOLUME all the way up"""
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        for stem, bank_name, voices in banks:
            for name, play, changes in voices:
                sound = dict(changes, volume=1.0)
                f.write("%s\t%s\t%s\n" % (name, play, " ".join("%s=%s" % (key, value_text(float(sound[key])))
                                                               for key in PLAIN if key in sound)))


def read_results(path):
    """name -> (loudest LUFS, peak dB, bright dB, heard after s)"""
    results = {}
    with open(path, encoding="utf-8") as f:
        for row in f:
            cells = row.rstrip("\n").split("\t")
            if len(cells) >= 5 and cells[1] != "broken":
                results[cells[0]] = tuple(float(c) for c in cells[1:5])
            elif len(cells) >= 2:
                raise SystemExit("%s: the engine gave no numbers" % cells[0])
    return results


def read_levels():
    levels = {}
    if os.path.exists(LEVELS):
        with open(LEVELS, encoding="utf-8") as f:
            for row in f:
                cells = row.rstrip("\n").split("\t")
                if not row.startswith("#") and len(cells) >= 6:
                    levels[cells[0]] = (cells[1],) + tuple(float(c) for c in cells[2:6])
    return levels


def measure(banks, every, keep_others=False):
    """plays the voices with VOLUME all the way up and keeps what was measured (`every`: all of them, not only those
    whose knobs were changed since they were played)"""
    known = read_levels()
    todo = [(stem, bank_name, [voice for voice in voices if every or known.get(voice[0], ("",))[0] != stamp_of(voice[2], voice[1])])
            for stem, bank_name, voices in banks]
    count = sum(len(voices) for stem, bank_name, voices in todo)
    if count:
        if not os.path.exists(TEST):
            raise SystemExit("OxideTest is not built: %s" % TEST)
        write_plan(os.path.join(WORK, "plan.tsv"), todo)
        # the files by their names alone, from their folder: the program reads its arguments in the system's code page
        done = subprocess.run([TEST, "--loudness", "plan.tsv", "loudness.tsv"], cwd=WORK)
        if done.returncode != 0:
            raise SystemExit("OxideTest --loudness failed")
        results = read_results(os.path.join(WORK, "loudness.tsv"))
        for stem, bank_name, voices in todo:
            for name, play, changes in voices:
                known[name] = (stamp_of(changes, play),) + results[name]
    with open(LEVELS, "w", encoding="utf-8", newline="\n") as f:
        f.write("# name, the stamp of its knobs, and with VOLUME all the way up: the loudest 200 ms (LUFS), the peak "
                "(dB of full scale), the share above 2 kHz (dB), seconds until it is heard\n")
        written = set()
        for stem, bank_name, voices in banks:
            for name, play, changes in voices:
                f.write("%s\t%s\t%s\n" % (name, known[name][0], "\t".join("%.2f" % v for v in known[name][1:])))
                written.add(name)
        # a look at some banks only leaves the others' figures as they are
        for name in sorted(set(known) - written) if keep_others else []:
            f.write("%s\t%s\t%s\n" % (name, known[name][0], "\t".join("%.2f" % v for v in known[name][1:])))
    print("%d voices played" % count)


def volume_for(loudest, peak):
    """VOLUME's knob and the dB it turns the voice down by: to TARGET, the peak kept under CEILING. The knob is an
    audio taper: 40 dB a tenth of its turn (src/engine/knobs.h)"""
    down = min(0.0, TARGET - loudest, CEILING - peak)
    return round(10.0 ** (down / 40.0), 4), down


def volumes_of(banks):
    levels = read_levels()
    volumes, stale = {}, []
    for stem, bank_name, voices in banks:
        for name, play, changes in voices:
            if name not in levels or levels[name][0] != stamp_of(changes, play):
                stale.append(name)
            else:
                volumes[name] = volume_for(levels[name][1], levels[name][2])[0]
    if stale:
        raise SystemExit("%d voices were not played since they were set (%s ...): python tools/make_factory.py --level"
                         % (len(stale), ", ".join(stale[:5])))
    return volumes


def report(banks, each=False):
    levels = read_levels()
    print("%-10s %4s  %-18s %-15s" % ("bank", "", "LUFS at full VOLUME", "VOLUME"))
    for stem, bank_name, voices in banks:
        rows = [(name, play) + levels[name][1:] + volume_for(levels[name][1], levels[name][2]) for name, play, changes in voices]
        loud = [r[2] for r in rows]
        knobs = [r[6] for r in rows]
        short = [(r[0], TARGET - r[2]) for r in rows if r[2] < TARGET - 0.05]
        capped = [r[0] for r in rows if CEILING - r[3] < min(0.0, TARGET - r[2]) - 0.05]
        print("%-10s %4d  %6.1f ... %6.1f   %5.2f ... %4.2f   %d under the target, %d held by the peak"
              % (bank_name, len(rows), min(loud), max(loud), min(knobs), max(knobs), len(short), len(capped)))
        if each:
            for name, play, loudest, peak, bright, heard, knob, down in rows:
                print("      %-24s %-9s %6.1f LUFS  peak %6.1f  bright %6.1f  heard %4.2f s  VOLUME %.2f"
                      % (name, play, loudest, peak, bright, heard, knob))
        else:
            for name, by in sorted(short, key=lambda s: -s[1]):
                print("      %-24s %.1f dB under" % (name, by))


def write_bank(path, bank_name, voices, volumes):
    lines = ['<?xml version="1.0" encoding="UTF-8"?>', '', '<OxideBank name="%s">' % sax.escape(bank_name)]
    for voice_name, play, changes in voices:
        sound = dict(changes, volume=volumes[voice_name])
        lines.append('  <Preset name="%s">' % sax.escape(voice_name))
        for key in PLAIN:
            if key in sound and abs(float(sound[key]) - float(PLAIN[key])) > 1e-6:
                lines.append('    <p id="%s" v="%s"/>' % (key, value_text(float(sound[key]))))
        lines.append('  </Preset>')
    lines.append('</OxideBank>')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    print("written %s (%d voices)" % (os.path.relpath(path, PROJECT), len(voices)))


if __name__ == "__main__":
    only = None
    if "--only" in sys.argv:
        only = sys.argv[sys.argv.index("--only") + 1].split(",")
    banks = load(only)
    check(banks, whole=only is None)
    os.makedirs(WORK, exist_ok=True)
    if "--level" in sys.argv or only:
        measure(banks, every="--all" in sys.argv, keep_others=only is not None)
    volumes = volumes_of(banks)
    if only:
        report(banks, each=True)
    else:
        for stem, bank_name, voices in banks:
            write_bank(os.path.join(PROJECT, "data", "banks", stem + ".oxidebank"), bank_name, voices, volumes)
        print("%d voices in %d banks" % (TOTAL, len(banks)))
        report(banks)
