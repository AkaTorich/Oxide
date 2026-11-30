# Oxide's factory bank Acid: 48 voices, every one set by hand (tools/factory/voice.py has the helpers' laws). Lines in
# the way of the little bass machines: one oscillator, the filter's envelope dying to nothing, much resonance, and a
# key played over a held one slides to it without striking again (SGL with FIX A).
from voice import *

NAME, STEM = "Acid", "10_Acid"


def v(name, *parts, **knobs):
    return voice(name, NAME, *parts, **knobs)


LINE = dict(octave=F16, osc_balance=0.0, triggering=SGL, glide_type=FIX_A, glide_time=fix(0.06))
GATED = vol(0.0, t(2.0), vs(-3.0), t(0.03))
SIXTEENTHS = pulses(130)


def squelch(decay):
    # the filter's envelope: up at once, down to nothing in `decay` seconds, no delay
    return flt(0.0, t(decay), 0.0, 0.0)


VOICES = [
    # ---- the squelch itself
    v("Acid Rust", LINE, GATED, squelch(0.3), frequency=hz(1000), q=q(14.0), env_amount=oc(3.5), filter_drive=db(6.0)),
    v("Squelch Bass", LINE, GATED, squelch(0.25), frequency=hz(800), q=q(18.0), env_amount=oc(4.0),
      filter_drive=db(4.0)),
    v("Acid Saw", LINE, GATED, squelch(0.4), frequency=hz(1200), q=q(10.0), env_amount=oc(3.0)),
    v("Acid Square", LINE, GATED, squelch(0.35), osc1_wave=SQR, frequency=hz(1100), q=q(12.0), env_amount=oc(3.0)),
    v("Rubber Acid", LINE, GATED, squelch(0.2), osc1_wave=SQR, frequency=hz(700), q=q(8.0), env_amount=oc(2.5),
      filter_drive=db(3.0)),
    v("Dry Acid", LINE, GATED, squelch(0.15), frequency=hz(900), q=q(6.0), env_amount=oc(2.5)),
    v("Long Squelch", LINE, GATED, squelch(1.2), frequency=hz(600), q=q(16.0), env_amount=oc(4.0)),
    v("Short Squelch", LINE, GATED, squelch(0.1), frequency=hz(700), q=q(16.0), env_amount=oc(4.5)),
    v("Bright Acid", LINE, GATED, squelch(0.3), frequency=hz(2000), q=q(12.0), env_amount=oc(2.5)),
    v("Dark Acid", LINE, GATED, squelch(0.35), frequency=hz(400), q=q(12.0), env_amount=oc(3.5)),
    v("Screaming Acid", LINE, GATED, squelch(0.4), frequency=hz(900), q=q(25.0), env_amount=oc(4.0),
      filter_drive=db(10.0)),
    v("Mellow Acid", LINE, GATED, squelch(0.5), osc1_wave=SQR, frequency=hz(600), q=q(5.0), env_amount=oc(2.0),
      filter_drive=db(-3.0)),

    # ---- driven and dirty
    v("Distorted Acid", LINE, GATED, squelch(0.3), frequency=hz(1000), q=q(12.0), env_amount=oc(3.5),
      filter_drive=db(12.0)),
    v("Overdrive Squelch", LINE, GATED, squelch(0.25), osc1_wave=SQR, frequency=hz(800), q=q(15.0),
      env_amount=oc(4.0), filter_drive=db(11.0)),
    v("Fuzz Acid", LINE, GATED, squelch(0.3), osc2_wave=SQR, osc_balance=0.5, detune=ct(3), frequency=hz(900),
      q=q(10.0), env_amount=oc(3.0), filter_drive=db(12.0)),
    v("Grit Line", LINE, GATED, squelch(0.25), osc1_wave=PW, pulse_width=0.7, frequency=hz(900), q=q(12.0),
      env_amount=oc(3.5), filter_drive=db(9.0)),
    v("Crushed Acid", LINE, GATED, squelch(0.3), osc1_special=WAVE_12, frequency=hz(1000), q=q(10.0),
      env_amount=oc(3.0), filter_drive=db(8.0)),
    v("Burnt Acid", LINE, GATED, squelch(0.35), noise_balance=0.1, frequency=hz(700), q=q(14.0), env_amount=oc(4.0),
      filter_drive=db(10.0)),
    v("Hot Wire", LINE, GATED, squelch(0.2), osc1_wave=SQR, frequency=hz(1200), q=q(20.0), env_amount=oc(3.0),
      filter_drive=db(12.0)),
    v("Melted Line", LINE, GATED, squelch(0.6), glide_time=fix(0.12), frequency=hz(500), q=q(18.0),
      env_amount=oc(4.5), filter_drive=db(8.0)),

    # ---- slides and glides
    v("Slide Acid", LINE, GATED, squelch(0.3), glide_time=fix(0.1), frequency=hz(900), q=q(12.0), env_amount=oc(3.0)),
    v("Portamento Acid", LINE, GATED, squelch(0.3), glide_type=AUTO, glide_time=glide(0.15), osc1_wave=SQR,
      frequency=hz(900), q=q(12.0), env_amount=oc(3.0)),
    v("Gliss Acid", LINE, GATED, squelch(0.3), glide_type=GLISS, glide_time=glide(0.3), frequency=hz(1000),
      q=q(10.0), env_amount=oc(3.0)),
    v("Always Slide", LINE, GATED, squelch(0.3), triggering=MULT, glide_type=N, glide_time=glide(0.08),
      frequency=hz(800), q=q(14.0), env_amount=oc(3.5)),
    v("Stair Acid", LINE, GATED, squelch(0.3), glide_type=FIX_G, glide_time=fix(0.08), osc1_wave=SQR,
      frequency=hz(900), q=q(12.0), env_amount=oc(3.0)),
    v("Bending Acid", LINE, GATED, squelch(0.3), lfo_wave=L_ENV, lfo_pitch=st(-1.0), frequency=hz(900), q=q(12.0),
      env_amount=oc(3.0)),

    # ---- moving filters
    v("Sweeping Acid", LINE, GATED, squelch(0.3), lfo_wave=L_TRI, lfo_rate=rate(0.1), lfo_filter=oc(2.0),
      frequency=hz(700), q=q(14.0), env_amount=oc(3.0)),
    v("Wobbling Acid", LINE, GATED, squelch(0.3), lfo_wave=L_TRI, lfo_rate=rate(2.0), lfo_filter=oc(1.0),
      osc1_wave=SQR, frequency=hz(800), q=q(12.0), env_amount=oc(3.0)),
    v("Random Acid", LINE, GATED, squelch(0.25), lfo_wave=L_RND, lfo_rate=rate(4.0), lfo_filter=oc(1.5),
      frequency=hz(800), q=q(14.0), env_amount=oc(3.0)),
    v("Accent Acid", LINE, GATED, squelch(0.3), lfo_wave=L_SQR, lfo_rate=rate(1.0), lfo_filter=oc(1.0),
      frequency=hz(800), q=q(14.0), env_amount=oc(3.0)),
    v("Rising Acid", LINE, GATED, squelch(0.3), lfo_wave=L_SAW, lfo_rate=rate(0.06), lfo_filter=oc(2.5),
      frequency=hz(800), q=q(14.0), env_amount=oc(3.0)),
    v("Keyed Acid", LINE, GATED, squelch(0.3), lfo_wave=L_KBD, lfo_filter=oc(-1.0), frequency=hz(1000), q=q(14.0),
      env_amount=oc(3.5)),
    v("Talking Acid", LINE, GATED, squelch(0.3), lfo_wave=L_RND, lfo_rate=rate(6.0), lfo_filter=oc(1.0),
      filter_type=BP, separation=0.3, frequency=hz(1000), q=q(10.0), env_amount=oc(2.5)),
    v("Vowel Acid", LINE, GATED, squelch(0.3), lfo_wave=L_TRI, lfo_rate=rate(0.3), lfo_filter=oc(0.8),
      filter_type=BP, separation=0.5, frequency=hz(900), q=q(12.0), env_amount=oc(2.5)),

    # ---- repeats and arpeggios
    v("Acid Repeats", LINE, vol(0.0, t(2.0), 1.0, t(0.03)), squelch(0.2), triggering=RPT2, tempo=SIXTEENTHS,
      gate_time=gate(0.05), frequency=hz(700), q=q(14.0), env_amount=oc(3.5), filter_drive=db(5.0)),
    v("Acid Gallop", LINE, vol(0.0, t(0.25), 0.0, t(0.03)), squelch(0.15), triggering=RPT12,
      tempo=pulses(130, 3), gate_time=gate(0.05), frequency=hz(800), q=q(14.0), env_amount=oc(3.5)),
    v("Synced Acid", LINE, vol(0.0, t(0.3), 0.0, t(0.03)), squelch(0.18), triggering=EXT, tempo=divide(1),
      gate_time=gate(0.06), frequency=hz(700), q=q(15.0), env_amount=oc(3.5), filter_drive=db(5.0)),
    v("Synced Acid Eighths", LINE, vol(0.0, t(0.5), 0.0, t(0.04)), squelch(0.3), triggering=EXT, tempo=divide(2),
      gate_time=gate(0.1), osc1_wave=SQR, frequency=hz(800), q=q(14.0), env_amount=oc(3.5)),
    v("Acid Steps", LINE, vol(0.0, t(2.0), 1.0, t(0.03)), squelch(0.2), function=ARP, arp_direction=UP,
      triggering=RPT2, tempo=SIXTEENTHS, gate_time=gate(0.05), glide_time=fix(0.05), frequency=hz(800), q=q(14.0),
      env_amount=oc(3.5)),
    v("Acid Memory", LINE, vol(0.0, t(0.3), 0.0, t(0.03)), squelch(0.2), function=ARP_HOLD, arp_memory=MEMORY,
      arp_direction=UP_DOWN, triggering=RPT12, tempo=SIXTEENTHS, gate_time=gate(0.06), frequency=hz(800),
      q=q(14.0), env_amount=oc(3.5)),
    v("Synced Acid Arp", LINE, vol(0.0, t(0.3), 0.0, t(0.03)), squelch(0.2), function=ARP, arp_direction=UP,
      triggering=EXT, tempo=divide(1), gate_time=gate(0.06), frequency=hz(800), q=q(14.0), env_amount=oc(3.5)),
    v("Acid Bounce", LINE, vol(0.0, t(2.0), 1.0, t(0.03)), squelch(0.25), function=ARP, arp_direction=UP_DOWN,
      triggering=RPT2, tempo=pulses(138), gate_time=gate(0.05), osc1_wave=SQR, frequency=hz(900), q=q(12.0),
      env_amount=oc(3.0)),

    # ---- higher and stranger
    v("Acid Top Line", LINE, GATED, squelch(0.4), octave=F8, frequency=hz(900), q=q(14.0), env_amount=oc(3.0),
      filter_drive=db(4.0)),
    v("High Acid", LINE, GATED, squelch(0.3), octave=F8, osc1_wave=SQR, frequency=hz(1000), q=q(16.0),
      env_amount=oc(3.0)),
    v("Acid Fifths", LINE, GATED, squelch(0.3), interval=semis(7), osc_balance=0.4, frequency=hz(900), q=q(12.0),
      env_amount=oc(3.0)),
    v("Acid Octaves", LINE, GATED, squelch(0.3), osc2_wave=SQR, osc2_octave=shift(1), osc_balance=0.35,
      frequency=hz(900), q=q(12.0), env_amount=oc(3.0)),
    v("Hollow Acid", LINE, GATED, squelch(0.3), osc1_special=WAVE_11, frequency=hz(900), q=q(12.0),
      env_amount=oc(3.0)),
    v("Duo Acid", LINE, GATED, squelch(0.3), function=DUO, osc2_wave=SQR, osc_balance=0.5, frequency=hz(900),
      q=q(12.0), env_amount=oc(3.0)),
]
