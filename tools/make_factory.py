# Oxide: writes the factory banks, data/banks/NN_<name>.oxidebank: 512 voices in ten banks, one a kind of sound -
# Bass, Leads, Brass, Keys, Plucks, Pads, FX, Arp, Psytrance, Acid. Every voice is set by hand, knob by knob, as one
# would set the instrument's panel for that sound; nothing is made by a formula. The banks are tools/factory/b01_bass.py
# ... b10_acid.py; tools/factory/voice.py has the Init sound and the helpers they are written with.
#   python tools/make_factory.py          (from the project's folder)
# The script checks every value against its range, that something sounds (a source goes into the filter: the drive
# not at its end and an oscillator or the noise in the mix - a filter that sings by itself needs them to start it
# too), that no two voices share a name, that no bank holds more than a page of the PRESETS tab and that there are 512.
# A voice lists only what it changes from the Init sound; the file only what differs from it.
import os
import sys
import xml.sax.saxutils as sax

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "factory"))

from voice import PLAIN, SWITCHES, OFF, OSC1, SWITCH_WAVE  # noqa: E402
import b01_bass  # noqa: E402
import b02_leads  # noqa: E402
import b03_brass  # noqa: E402
import b04_keys  # noqa: E402
import b05_plucks  # noqa: E402
import b06_pads  # noqa: E402
import b07_fx  # noqa: E402
import b08_arp  # noqa: E402
import b09_psytrance  # noqa: E402
import b10_acid  # noqa: E402

BANKS = [b01_bass, b02_leads, b03_brass, b04_keys, b05_plucks, b06_pads, b07_fx, b08_arp, b09_psytrance, b10_acid]
TOTAL = 512
PAGE = 64       # the voices one page of the PRESETS tab shows


def value_text(v):
    return ("%.4f" % v).rstrip("0").rstrip(".")


def write_bank(path, name, voices):
    lines = ['<?xml version="1.0" encoding="UTF-8"?>', '', '<OxideBank name="%s">' % sax.escape(name)]
    for voice_name, kind, changes in voices:
        lines.append('  <Preset name="%s">' % sax.escape(voice_name))
        for key in PLAIN:
            if key in changes and abs(float(changes[key]) - float(PLAIN[key])) > 1e-6:
                lines.append('    <p id="%s" v="%s"/>' % (key, value_text(float(changes[key]))))
        lines.append('  </Preset>')
    lines.append('</OxideBank>')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    print("written %s (%d presets)" % (path, len(voices)))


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


def check(banks):
    names = set()
    stems = set()
    total = 0
    for bank in banks:
        if bank.STEM in stems:
            raise SystemExit("two banks are written to %s" % bank.STEM)
        stems.add(bank.STEM)
        if not 0 < len(bank.VOICES) <= PAGE:
            raise SystemExit("the bank %s has %d voices: one page holds %d" % (bank.NAME, len(bank.VOICES), PAGE))
        total += len(bank.VOICES)
        for voice_name, kind, changes in bank.VOICES:
            if kind != bank.NAME:
                raise SystemExit("%s stands in the bank %s but is made for %s" % (voice_name, bank.NAME, kind))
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
            if sources(dict(PLAIN, **changes)) <= 0.0:
                raise SystemExit("%s: nothing goes into the filter: it makes no sound" % voice_name)
    if total != TOTAL:
        raise SystemExit("the banks have %d voices, not %d" % (total, TOTAL))


if __name__ == "__main__":
    check(BANKS)
    for bank in BANKS:
        write_bank(os.path.join("data", "banks", bank.STEM + ".oxidebank"), bank.NAME, bank.VOICES)
    print("%d voices in %d banks" % (TOTAL, len(BANKS)))
