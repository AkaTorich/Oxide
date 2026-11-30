# Oxide: what the factory banks (tools/factory/b*.py) are written with: the Init sound, the switches' positions and the
# helpers that turn what one means - seconds, hertz, octaves, Q - into the knobs' turns, by the laws of
# src/engine/knobs.h, envelope.h, lfo.h and glide.h:
#   t(s)       DECAY, RELEASE and the filter's ATTACK: the full change in s seconds (0.5 ms ... 64 s)
#   a(s)       the volume's ATTACK: s seconds (0.5 ms ... 16 s)
#   hz(f)      FREQUENCY: the cutoff at middle C at 8' (16 Hz ... 16 kHz); LP, HP and BP track oscillator 1 from there,
#              so a bass at 16' two octaves under middle C has a quarter of it
#   oc(o)      AMOUNT of the filter envelope, the LFO's AMOUNT, MOD FILTER: o octaves, either way
#   st(s)      PITCH MOD, MOD PITCH: s semitones, either way
#   q(Q)       Q: each section's Q (0.47 at the left); SINGS: the knob's end, where the sections ring on by themselves
#   ct(c)      DETUNE: c cents
#   rate(f)    the LFO's RATE in hertz
#   db(d)      FILTER DRIVE: d decibels of full level (0 dB at 0.71; one oscillator then gives the low-pass +-1.2 V)
#   vs(d)      the volume's SUSTAIN: d decibels below the top (its scale is the VCA's: 60 dB from end to end)
#   gate(s)    GATE TIME in seconds
#   glide(s)   GLIDE TIME for N, AUTO, GLISS: s seconds an octave;  fix(s): for FIX N, FIX A, FIX G, s seconds a leap
#   intro(s)   INTRO in seconds
#   semis(n)   TRANSPOSE, INTERVAL: n semitones;  shift(n): OCT SHIFT, n octaves
#   pulses(bpm, per_beat)   TEMPO: the clock's pulses for that tempo (4 a beat: sixteenths); EXT_CLOCK: the DAW's
#              sixteenths (TRIGGERING not at EXT);  divide(n): TRIGGERING at EXT, every n-th of the DAW's sixteenths
# The volume's SUSTAIN 1.0 is the top; 0.0 lets the note die. The filter's SUSTAIN at 0 turns its RELEASE into a delay
# before its attack: flt() leaves that delay at nothing unless delay= asks for one.
import math

PLAIN = {
    "osc1_wave": 1, "osc2_wave": 1, "pulse_width": 0.0, "octave": 2, "osc2_octave": 2, "detune": 0.5,
    "transpose": 7, "interval": 7, "glide_type": 0, "glide_time": 0.0,
    "osc_balance": 0.5, "noise_balance": 0.0, "filter_drive": 0.6,
    "lfo_wave": 0, "lfo_rate": 0.6, "lfo_intro": 0.0, "lfo_pitch": 0.5, "lfo_filter": 0.5,
    "bend_amount": 0.143, "mod_pitch": 0.62, "mod_filter": 0.5,
    "filter_type": 0, "separation": 0.0, "frequency": 0.45, "q": 0.15, "env_amount": 0.75,
    "env1_a": 0.0, "env1_d": 0.6, "env1_s": 1.0, "env1_r": 0.45,
    "env2_a": 0.0, "env2_d": 0.55, "env2_s": 0.3, "env2_r": 0.45,
    "triggering": 1, "gate_time": 0.3, "function": 0, "arp_direction": 2, "arp_memory": 0,
    "osc1_special": 0, "osc2_special": 0,
    "volume": 0.5, "fine_tune": 0.5, "tempo": 0.5,
}

# the switches' last position; every other parameter is a knob, 0 ... 1
SWITCHES = {"osc1_wave": 5, "osc2_wave": 5, "octave": 4, "osc2_octave": 5, "transpose": 14, "interval": 14,
            "glide_type": 5, "lfo_wave": 5, "filter_type": 5, "triggering": 5, "function": 5, "arp_direction": 2,
            "arp_memory": 1, "osc1_special": 13, "osc2_special": 13}

TRI, SAW, SQR, PW, PWM, OFF = 0, 1, 2, 3, 4, 5
OSC1 = 5
F32, F16, F8, F4, F2 = 0, 1, 2, 3, 4
N, AUTO, GLISS, FIX_N, FIX_A, FIX_G = 0, 1, 2, 3, 4, 5
L_TRI, L_SAW, L_SQR, L_ENV, L_KBD, L_RND = 0, 1, 2, 3, 4, 5
LP, HP, BP, LP_NT, HP_NT, BP_NT = 0, 1, 2, 3, 4, 5
SGL, MULT, RPT1, RPT2, RPT12, EXT = 0, 1, 2, 3, 4, 5
NORM, ARP, DUO, NORM_HOLD, ARP_HOLD, DUO_HOLD = 0, 1, 2, 3, 4, 5
UP, DOWN, UP_DOWN = 0, 1, 2
HANDS_ON, MEMORY = 0, 1
# the special waveforms (osc1_special, osc2_special): the PRE-SET ones of keys -3 ... -7, the PROGRAMMABLE ones of keys
# -8 ... -12 as they are until the player stores others there (-8 bell-like, -9 ring-mod, -10 a gapped spectrum,
# -11 hollow, -12 harsh)
SWITCH_WAVE, FULL_ORGAN, HARPSICHORD, STRONG_LEAD, DOUBLE_PULSE, RANDOM_WAVE = 0, 1, 2, 3, 4, 5
WAVE_8, WAVE_9, WAVE_10, WAVE_11, WAVE_12 = 6, 7, 8, 9, 10
SINGS = 1.0
EXT_CLOCK = 0.0


def clamp(v):
    return min(1.0, max(0.0, v))


def t(s):
    return clamp(math.log(s / 0.0005) / math.log(64.0 / 0.0005))


def a(s):
    return clamp(math.log(s / 0.0005) / math.log(16.0 / 0.0005))


def hz(f):
    return clamp(math.log2(f / 16.0) / 10.0)


def both(v, most):
    if v == 0:
        return 0.5
    x = 0.03 + 0.97 * math.sqrt(abs(v) / most)
    return clamp(0.5 + math.copysign(x / 2.0, v))


def oc(o):
    return both(o, 10.0)


def st(s):
    return both(s, 7.0)


def q(Q):
    # the resonance current that leaves a section this Q (knobs.h, oscar_filter.h): k = 3628 * I - 0.047
    current = (1.0 / Q + 0.047) / 3628.0
    return clamp(math.log(current / 0.6e-3) / math.log(8e-6 / 0.6e-3))


def ct(c):
    return clamp(0.5 + math.copysign((0.03 + 0.97 * abs(c) / 100.0) / 2.0, c))


def rate(f):
    return clamp(math.log(f * 30.0) / math.log(900.0))


def db(d):
    return clamp((d + 30.0) / 42.0)


def vs(d):
    return clamp(1.0 + d / 60.0)


def gate(s):
    return clamp(math.log(s / 0.03) / math.log(8.0 / 0.03))


def glide(s):
    return clamp(math.sqrt(s / 6.0))


def fix(s):
    return clamp(math.sqrt(s / 1.0))


def intro(s):
    return clamp(math.sqrt(s / 8.0))


def semis(n):
    return n + 7


def shift(n):
    return n + 2


def pulses(bpm, per_beat=4):
    # TEMPO: 0.03 ... 1 runs 0.25 ... 32 pulses a second, exponentially (knobs.h); at 0.03 and under the clock is the
    # DAW's, so no tempo of its own goes that low
    hertz = bpm / 60.0 * per_beat
    return max(0.035, clamp(0.03 + 0.97 * math.log(hertz / 0.25) / math.log(128.0)))


def divide(n):
    # TEMPO with TRIGGERING at EXT: the DAW's sixteenths taken every n-th (1, 2, 3, 4, 6, 8, 12, 16), the middle of its
    # eighth of the knob (knobs.h)
    return ([1, 2, 3, 4, 6, 8, 12, 16].index(n) + 0.5) / 8.0


# The envelopes, four knobs each: attack, decay, sustain, release
def vol(attack, decay, sustain, release):
    return dict(env1_a=attack, env1_d=decay, env1_s=sustain, env1_r=release)


def flt(attack, decay, sustain, release, delay=None):
    # with SUSTAIN at zero RELEASE is the delay before the attack: none, unless asked for (seconds, 0 ... 1)
    if sustain <= 0.0:
        return dict(env2_a=attack, env2_d=decay, env2_s=0.0, env2_r=clamp(delay or 0.0))
    return dict(env2_a=attack, env2_d=decay, env2_s=sustain, env2_r=release)


# The volume shapes most voices start from. The volume envelope falls evenly in decibels, its whole 60 dB in the
# time given: a note is 20 dB down - half heard - after a third of that time, so a decay under about 0.35 s is a
# click, not a note.
HELD = vol(0.0, t(2.0), 1.0, t(0.25))
PLUCKED = vol(0.0, t(1.2), 0.0, t(0.3))
SHORT = vol(0.0, t(0.5), 0.0, t(0.08))
SLOW = vol(a(1.2), t(3.0), 1.0, t(4.0))
VIBRATO = dict(lfo_wave=L_TRI, lfo_rate=rate(5.5), lfo_pitch=st(0.25), lfo_intro=intro(0.5))


def voice(name, kind, *parts, **knobs):
    # a voice: its name, its bank, the parts it is made of and the knobs it changes
    changes = {}
    for part in parts:
        changes.update(part)
    changes.update(knobs)
    return (name, kind, changes)
