# Oxide's factory bank Pads: 48 voices, every one set by hand (tools/factory/voice.py has the helpers' laws). The
# instrument plays one note, two in DUO: its pads are swells, drones and slow-moving single lines, best held (the HOLD
# positions of FUNCTION keep them).
from voice import *

NAME, STEM = "Pads", "06_Pads"


def v(name, *parts, **knobs):
    return voice(name, NAME, *parts, **knobs)


SWELL = vol(a(2.0), t(4.0), 1.0, t(5.0))
SLOW_SWEEP = dict(lfo_wave=L_TRI, lfo_rate=rate(0.15), lfo_filter=oc(1.2))

VOICES = [
    # ---- warm and wide
    v("Oxide Pad", SLOW, flt(t(2.0), t(4.0), 0.6, t(3.0)), detune=ct(12), lfo_wave=L_TRI, lfo_rate=rate(0.3),
      lfo_filter=oc(0.8), frequency=hz(1000), q=q(1.5), env_amount=oc(2.0)),
    v("PWM Pad", SLOW, osc1_wave=PWM, osc2_wave=PWM, pulse_width=0.8, detune=ct(6), frequency=hz(1500), q=q(1.2),
      env_amount=0.5),
    v("Fifth Pad", SLOW, flt(t(1.5), t(3.0), 0.5, t(3.0)), interval=semis(7), detune=ct(4), frequency=hz(900),
      q=q(1.5), env_amount=oc(1.5)),
    v("Slow Swell", vol(a(4.0), t(4.0), 1.0, t(5.0)), flt(t(6.0), t(6.0), 0.7, t(5.0)), detune=ct(8),
      frequency=hz(400), q=q(2.0), env_amount=oc(3.0)),
    v("Sweep Pad", SLOW, flt(t(3.0), t(5.0), 0.3, t(4.0)), osc2_wave=PWM, pulse_width=0.6, frequency=hz(500),
      q=q(10.0), env_amount=oc(3.5)),
    v("Warm Blanket", SWELL, osc1_wave=TRI, osc2_wave=SAW, detune=ct(9), osc_balance=0.5, frequency=hz(700),
      q=q(1.0), env_amount=0.5, lfo_wave=L_TRI, lfo_rate=rate(0.2), lfo_filter=oc(0.5)),
    v("Wide Strings", SLOW, VIBRATO, detune=ct(18), osc2_octave=shift(-1), frequency=hz(2200), q=q(1.0),
      env_amount=0.5),
    v("Solo Strings", vol(a(0.4), t(2.0), 1.0, t(1.2)), dict(lfo_wave=L_TRI, lfo_rate=rate(5.5), lfo_pitch=st(0.2),
      lfo_intro=intro(1.0)), detune=ct(7), filter_type=BP, separation=0.6, frequency=hz(1500), q=q(1.5),
      env_amount=0.5),
    v("Cello Drone", vol(a(0.6), t(2.0), 1.0, t(1.5)), octave=F16, osc1_wave=PW, pulse_width=0.55, osc2_wave=SAW,
      detune=ct(6), frequency=hz(1100), q=q(1.5), env_amount=0.5, lfo_wave=L_TRI, lfo_rate=rate(5.0),
      lfo_pitch=st(0.15), lfo_intro=intro(1.5)),
    v("Velvet Fog", SWELL, osc1_wave=PWM, osc2_wave=TRI, pulse_width=0.5, osc2_octave=shift(1), osc_balance=0.4,
      noise_balance=0.08, frequency=hz(900), q=q(1.0), env_amount=0.5),

    # ---- voices and vowels
    v("Vowel Pad", SLOW, filter_type=BP, separation=0.2, lfo_wave=L_TRI, lfo_rate=rate(0.2), lfo_filter=oc(1.5),
      frequency=hz(700), q=q(5.0), env_amount=0.5),
    v("Choir", SLOW, VIBRATO, osc1_wave=PW, pulse_width=0.5, noise_balance=0.1, filter_type=BP, separation=0.15,
      frequency=hz(800), q=q(4.0), env_amount=0.5),
    v("Breathing Choir", SWELL, osc1_wave=PWM, osc2_wave=PWM, pulse_width=0.7, noise_balance=0.15,
      filter_type=BP, separation=0.3, lfo_wave=L_TRI, lfo_rate=rate(0.12), lfo_filter=oc(1.0), frequency=hz(900),
      q=q(3.5), env_amount=0.5),
    v("Distant Voices", vol(a(1.5), t(4.0), 1.0, t(6.0)), dict(lfo_wave=L_TRI, lfo_rate=rate(4.5),
      lfo_pitch=st(0.15), lfo_intro=intro(2.0)), noise_balance=0.2, filter_type=BP, separation=0.4,
      frequency=hz(1100), q=q(5.0), env_amount=0.5),
    v("Ooh Pad", SLOW, osc1_wave=TRI, osc2_wave=PW, pulse_width=0.5, filter_type=BP, separation=0.1,
      frequency=hz(500), q=q(3.0), env_amount=0.5, lfo_wave=L_TRI, lfo_rate=rate(5.0), lfo_pitch=st(0.12)),
    v("Aah Pad", SLOW, filter_type=BP, separation=0.35, frequency=hz(1000), q=q(4.0), env_amount=0.5,
      lfo_wave=L_TRI, lfo_rate=rate(5.2), lfo_pitch=st(0.12)),

    # ---- glass and metal
    v("Glass Pad", SLOW, osc1_wave=TRI, osc2_wave=TRI, osc2_octave=shift(1), detune=ct(5), filter_type=HP,
      frequency=hz(300), q=q(2.0), env_amount=0.5),
    v("Crystal Field", SWELL, octave=F4, osc1_special=WAVE_8, osc2_wave=TRI, detune=ct(6), osc_balance=0.4,
      frequency=hz(4000), q=q(1.0), env_amount=0.5),
    v("Ring Pad", SLOW, osc1_special=WAVE_9, osc2_wave=TRI, osc2_octave=shift(-1), osc_balance=0.45,
      frequency=hz(2500), q=q(1.5), env_amount=0.5),
    v("Gapped Choir", SWELL, osc1_special=WAVE_10, osc2_wave=OSC1, detune=ct(7), frequency=hz(2000), q=q(1.5),
      env_amount=0.5),
    v("Hollow Wave Pad", SLOW, SLOW_SWEEP, osc1_special=WAVE_11, osc2_wave=OSC1, detune=ct(9), frequency=hz(1200),
      q=q(2.5), env_amount=0.5),
    v("Steel Sky", SWELL, osc1_special=WAVE_12, osc2_wave=TRI, osc_balance=0.4, filter_type=HP, frequency=hz(500),
      q=q(2.0), env_amount=0.5),
    v("Organ Pad", SLOW, osc1_special=FULL_ORGAN, osc2_wave=TRI, osc2_octave=shift(1), osc_balance=0.3,
      frequency=hz(2500), q=q(1.0), env_amount=0.5, lfo_wave=L_TRI, lfo_rate=rate(5.0), lfo_pitch=st(0.08)),
    v("Harpsi Pad", SLOW, osc1_special=HARPSICHORD, osc2_wave=SAW, detune=ct(10), frequency=hz(1400), q=q(1.5),
      env_amount=0.5),
    v("Twin Pulse Pad", SWELL, osc1_special=DOUBLE_PULSE, osc2_wave=PWM, pulse_width=0.5, detune=ct(8),
      frequency=hz(1300), q=q(1.5), env_amount=0.5, lfo_wave=L_TRI, lfo_rate=rate(0.18), lfo_filter=oc(0.7)),

    # ---- dark and moving
    v("Dark Drone", vol(a(2.0), t(4.0), 1.0, t(6.0)), octave=F32, osc2_wave=SQR, lfo_wave=L_RND,
      lfo_rate=rate(0.25), lfo_filter=oc(1.0), frequency=hz(1200), q=q(3.0), env_amount=0.5),
    v("Deep Space", vol(a(3.0), t(4.0), 1.0, t(8.0)), octave=F16, detune=ct(20), lfo_wave=L_TRI,
      lfo_rate=rate(0.08), lfo_filter=oc(2.0), frequency=hz(800), q=q(4.0), env_amount=0.5),
    v("Ocean Floor", SWELL, octave=F16, osc1_wave=TRI, osc2_wave=SAW, noise_balance=0.25, lfo_wave=L_TRI,
      lfo_rate=rate(0.1), lfo_filter=oc(1.5), frequency=hz(600), q=q(2.5), env_amount=0.5),
    v("Storm Front", vol(a(2.5), t(4.0), 1.0, t(5.0)), noise_balance=0.5, lfo_wave=L_RND, lfo_rate=rate(0.5),
      lfo_filter=oc(2.0), frequency=hz(900), q=q(6.0), env_amount=0.5),
    v("Noise Wash", vol(a(2.5), t(4.0), 1.0, t(5.0)), noise_balance=0.6, lfo_wave=L_TRI, lfo_rate=rate(0.12),
      lfo_filter=oc(2.0), frequency=hz(1500), q=q(8.0), env_amount=0.5),
    v("Haunted Hall", SWELL, dict(lfo_wave=L_TRI, lfo_rate=rate(0.3), lfo_pitch=st(0.4)), osc1_wave=TRI,
      osc2_wave=TRI, interval=semis(6), osc_balance=0.45, frequency=hz(900), q=q(2.0), env_amount=0.5),
    v("Separation Sweep", SLOW, lfo_wave=L_TRI, lfo_rate=rate(0.1), lfo_filter=oc(1.0), separation=0.8,
      detune=ct(8), frequency=hz(500), q=q(8.0), env_amount=0.5),
    v("Pulse Tide", SWELL, osc1_wave=PWM, osc2_wave=PWM, pulse_width=0.9, osc2_octave=shift(-1), detune=ct(5),
      frequency=hz(1100), q=q(2.0), env_amount=0.5, lfo_wave=L_TRI, lfo_rate=rate(0.2), lfo_filter=oc(0.8)),

    # ---- held and doubled
    v("Hold Drone", vol(a(1.5), t(4.0), 1.0, t(3.0)), function=NORM_HOLD, octave=F16, detune=ct(9),
      lfo_wave=L_TRI, lfo_rate=rate(0.15), lfo_filter=oc(1.2), frequency=hz(1500), q=q(4.0), env_amount=0.5),
    v("Duo Pad", SLOW, function=DUO, detune=ct(6), frequency=hz(1200), q=q(1.5), env_amount=0.5),
    v("Duo Strings", vol(a(0.5), t(2.0), 1.0, t(1.5)), VIBRATO, function=DUO, frequency=hz(1800), q=q(1.0),
      env_amount=0.5),
    v("Duo Hold Choir", SWELL, function=DUO_HOLD, osc1_wave=PWM, osc2_wave=PWM, pulse_width=0.6, filter_type=BP,
      separation=0.25, frequency=hz(900), q=q(3.0), env_amount=0.5),
    # the strings plucked again every second: the repeats strike the volume back up from its sustain
    v("Tanpura", vol(a(0.02), t(1.2), vs(-14.0), t(0.8)), function=NORM_HOLD, octave=F16, interval=semis(7),
      osc1_wave=PW, pulse_width=0.85, osc2_wave=OSC1, triggering=RPT1, tempo=pulses(60, 1), gate_time=gate(0.8),
      filter_type=BP, separation=0.5, frequency=hz(1500), q=q(5.0), env_amount=0.5),
    v("Bagpipe Drone", vol(a(0.2), t(2.0), 1.0, t(0.8)), function=NORM_HOLD, octave=F16, interval=semis(7),
      osc1_wave=PW, pulse_width=0.75, osc2_wave=OSC1, osc2_octave=shift(1), frequency=hz(2000), q=q(2.0),
      env_amount=0.5),

    # ---- the filter's own song
    # the sections ring an octave over the key (they track oscillator 1); the oscillators only start them
    v("Singing Filter Pad", vol(a(1.0), t(4.0), 1.0, t(3.0)), filter_drive=db(-14.0), q=SINGS,
      frequency=hz(523.25), lfo_wave=L_TRI, lfo_rate=rate(5.0), lfo_filter=oc(0.02), lfo_intro=intro(1.0),
      env_amount=0.5),
    v("Whistling Wind", vol(a(2.0), t(4.0), 1.0, t(4.0)), noise_balance=0.7, filter_type=BP, frequency=hz(900),
      q=q(30.0), lfo_wave=L_RND, lfo_rate=rate(0.3), lfo_filter=oc(1.5), env_amount=0.5),
    v("Resonant Sky", SWELL, detune=ct(10), frequency=hz(700), q=q(18.0), lfo_wave=L_TRI, lfo_rate=rate(0.07),
      lfo_filter=oc(2.5), env_amount=0.5),

    # ---- bright and airy
    v("Air Pad", SWELL, osc1_wave=TRI, osc2_wave=SAW, osc2_octave=shift(1), noise_balance=0.2, filter_type=HP,
      separation=0.3, frequency=hz(400), q=q(1.5), env_amount=0.5),
    v("Silver Lining", SLOW, osc2_octave=shift(1), detune=ct(7), osc_balance=0.4, frequency=hz(3500), q=q(1.2),
      env_amount=0.5, lfo_wave=L_TRI, lfo_rate=rate(0.25), lfo_filter=oc(0.6)),
    v("Morning Mist", vol(a(3.0), t(4.0), 1.0, t(6.0)), osc1_wave=TRI, osc2_wave=TRI, interval=semis(7),
      osc2_octave=shift(1), noise_balance=0.12, frequency=hz(2500), q=q(1.0), env_amount=0.5),
    v("Halo", SWELL, octave=F4, osc1_wave=PWM, pulse_width=0.6, osc2_wave=TRI, detune=ct(8), frequency=hz(5000),
      q=q(1.0), env_amount=0.5),
    v("Polar Light", SLOW, osc1_wave=PW, pulse_width=0.85, osc2_wave=SAW, osc2_octave=shift(1), detune=ct(9),
      filter_type=HP, frequency=hz(600), q=q(3.0), env_amount=0.5, lfo_wave=L_TRI, lfo_rate=rate(0.3),
      lfo_filter=oc(0.8)),
    v("Dawn Chorus", SWELL, dict(lfo_wave=L_TRI, lfo_rate=rate(6.0), lfo_pitch=st(0.25), lfo_intro=intro(2.5)),
      octave=F4, osc1_wave=TRI, osc2_wave=TRI, interval=semis(4), osc_balance=0.45, frequency=hz(4000), q=q(1.0),
      env_amount=0.5),
]
