# Oxide's factory bank Arp: 64 voices, every one set by hand (tools/factory/voice.py has the helpers' laws). Hold a
# chord: the arpeggiator steps through its keys at TEMPO. The arpeggiator only moves the pitch ("it does not trigger the
# envelope generators"): the repeats (RPT1, RPT2, RPT1&2) strike the steps, MULT leaves one long note gliding over
# them. The MEMORY voices go on with the keys let go; the Synced ones step with the DAW's sixteenths while it plays.
from voice import *

NAME, STEM = "Arp", "08_Arp"


def v(name, *parts, **knobs):
    return voice(name, NAME, *parts, **knobs)


# sixteenths at 125 beats a minute, each struck by both envelopes, the gate half the step
STEPS = dict(function=ARP, arp_direction=UP, triggering=RPT12, tempo=pulses(125), gate_time=gate(0.06))
TICK = vol(0.0, t(0.5), 0.0, t(0.08))
NIP = flt(0.0, t(0.18), 0.0, 0.0)
REMEMBERS = dict(function=ARP_HOLD, arp_memory=MEMORY)
SYNCED = dict(triggering=EXT, tempo=divide(1))

VOICES = [
    # ---- steps up, down and both ways
    v("Oxide Arp", STEPS, TICK, NIP, osc1_wave=PW, pulse_width=0.6, detune=ct(7), frequency=hz(900), q=q(4.0),
      env_amount=oc(3.0)),
    v("Rising Steps", STEPS, TICK, NIP, osc1_wave=SQR, osc2_wave=SQR, osc2_octave=shift(1), osc_balance=0.4,
      frequency=hz(1200), q=q(3.0), env_amount=oc(2.5)),
    v("Falling Steps", STEPS, TICK, NIP, arp_direction=DOWN, detune=ct(6), frequency=hz(1000), q=q(3.5),
      env_amount=oc(3.0)),
    v("Up And Down", STEPS, TICK, NIP, arp_direction=UP_DOWN, osc2_wave=PW, pulse_width=0.4, frequency=hz(1100),
      q=q(2.5), env_amount=oc(3.0)),
    v("Bright Sixteenths", STEPS, vol(0.0, t(0.45), 0.0, t(0.06)), flt(0.0, t(0.12), 0.0, 0.0), tempo=pulses(132),
      octave=F4, osc1_wave=TRI, osc2_wave=SQR, osc_balance=0.4, frequency=hz(2500), q=q(2.0), env_amount=oc(2.0)),
    v("Triplet Arp", STEPS, TICK, NIP, tempo=pulses(110, 3), gate_time=gate(0.08), osc1_wave=PW, pulse_width=0.5,
      frequency=hz(1000), q=q(3.0), env_amount=oc(3.0)),
    v("Eighth Note Arp", STEPS, vol(0.0, t(0.8), vs(-12.0), t(0.25)), flt(0.0, t(0.4), 0.2, t(0.2)),
      tempo=pulses(120, 2), gate_time=gate(0.2), detune=ct(9), frequency=hz(800), q=q(2.0), env_amount=oc(2.5)),
    v("Thirty-Second Run", STEPS, vol(0.0, t(0.3), 0.0, t(0.03)), flt(0.0, t(0.08), 0.0, 0.0), tempo=pulses(100, 8),
      gate_time=gate(0.03), osc1_wave=SQR, osc_balance=0.0, frequency=hz(1500), q=q(3.0), env_amount=oc(2.5)),
    v("Glass Arp", STEPS, vol(0.0, t(1.2), 0.0, t(0.4)), gate_time=gate(0.1), octave=F4, osc1_special=WAVE_8,
      osc2_wave=TRI, osc_balance=0.4, frequency=hz(4000), q=q(1.0), env_amount=0.5),
    v("Pulse Width Arp", STEPS, TICK, NIP, osc1_wave=PWM, osc2_wave=PWM, pulse_width=0.7, detune=ct(5),
      frequency=hz(1300), q=q(2.0), env_amount=oc(2.0)),
    v("Fifths Arp", STEPS, TICK, NIP, interval=semis(7), osc_balance=0.45, frequency=hz(1000), q=q(3.0),
      env_amount=oc(3.0)),
    v("Octave Arp", STEPS, TICK, NIP, arp_direction=UP_DOWN, osc1_wave=SQR, osc2_octave=shift(1), osc_balance=0.45,
      frequency=hz(1100), q=q(2.5), env_amount=oc(3.0)),

    # ---- legato and gliding: one note walking over the steps
    v("Legato Arp", HELD, function=ARP, arp_direction=UP, triggering=MULT, tempo=pulses(125), detune=ct(7),
      frequency=hz(1500), q=q(2.0), env_amount=0.5, lfo_wave=L_TRI, lfo_rate=rate(0.2), lfo_filter=oc(1.0)),
    v("Gliss Arp", HELD, function=ARP, arp_direction=UP_DOWN, triggering=MULT, tempo=pulses(120, 2),
      glide_type=GLISS, glide_time=glide(0.4), osc1_wave=SQR, osc2_wave=TRI, osc2_octave=shift(1),
      frequency=hz(2500), q=q(1.0), env_amount=0.5),
    v("Portamento Arp", HELD, NIP, function=ARP, arp_direction=UP, triggering=RPT2, tempo=pulses(125),
      gate_time=gate(0.06), glide_type=N, glide_time=glide(0.12), detune=ct(6), frequency=hz(700), q=q(6.0),
      env_amount=oc(3.0)),
    v("Filter Pulse Arp", HELD, flt(0.0, t(0.2), 0.0, 0.0), function=ARP, arp_direction=UP, triggering=RPT2,
      tempo=pulses(125), gate_time=gate(0.06), osc1_wave=PW, pulse_width=0.5, frequency=hz(500), q=q(8.0),
      env_amount=oc(4.0)),
    v("Volume Pulse Arp", TICK, function=ARP, arp_direction=UP_DOWN, triggering=RPT1, tempo=pulses(125),
      gate_time=gate(0.05), lfo_wave=L_TRI, lfo_rate=rate(0.15), lfo_filter=oc(2.0), frequency=hz(800), q=q(5.0),
      env_amount=0.5),
    v("Smooth Runner", STEPS, vol(0.0, t(0.6), vs(-10.0), t(0.15)), flt(0.0, t(0.3), 0.3, t(0.15)),
      gate_time=gate(0.11), osc1_wave=TRI, detune=ct(8), frequency=hz(1200), q=q(1.5), env_amount=oc(2.0)),
    v("Slide Ladder", STEPS, TICK, NIP, glide_type=FIX_N, glide_time=fix(0.05), osc1_wave=SQR, frequency=hz(900),
      q=q(5.0), env_amount=oc(3.0)),
    v("Wobble Arp", STEPS, TICK, NIP, lfo_wave=L_TRI, lfo_rate=rate(0.5), lfo_filter=oc(1.5), frequency=hz(700),
      q=q(7.0), env_amount=oc(2.5)),

    # ---- memory and hold: the arpeggio runs on with the keys let go
    v("Memory Arp", STEPS, REMEMBERS, TICK, NIP, detune=ct(6), frequency=hz(1000), q=q(4.0), env_amount=oc(3.0)),
    v("Memory Down", STEPS, REMEMBERS, TICK, NIP, arp_direction=DOWN, osc1_wave=SQR, frequency=hz(1100), q=q(3.0),
      env_amount=oc(3.0)),
    v("Memory Bounce", STEPS, REMEMBERS, TICK, NIP, arp_direction=UP_DOWN, osc1_wave=PW, pulse_width=0.65,
      frequency=hz(900), q=q(5.0), env_amount=oc(3.0)),
    v("Held Arp", STEPS, TICK, NIP, function=ARP_HOLD, osc1_wave=TRI, frequency=hz(1300), q=q(2.0),
      env_amount=oc(3.0)),
    v("Endless Arp", STEPS, REMEMBERS, vol(0.0, t(0.5), 0.0, t(0.15)), NIP, lfo_wave=L_TRI, lfo_rate=rate(0.07),
      lfo_filter=oc(2.0), frequency=hz(700), q=q(6.0), env_amount=oc(2.5)),
    v("Memory Bells", STEPS, REMEMBERS, vol(0.0, t(1.5), 0.0, t(0.5)), gate_time=gate(0.1), octave=F4,
      osc1_special=WAVE_8, osc2_wave=OSC1, detune=ct(5), frequency=hz(4000), q=q(1.0), env_amount=0.5),
    v("Memory Bass", STEPS, REMEMBERS, vol(0.0, t(0.25), 0.0, t(0.05)), flt(0.0, t(0.12), 0.0, 0.0), octave=F16,
      frequency=hz(1600), q=q(3.0), env_amount=oc(3.0)),
    v("Memory Glide", STEPS, REMEMBERS, TICK, NIP, glide_type=AUTO, glide_time=glide(0.1), osc1_wave=SQR,
      osc2_wave=SQR, interval=semis(-5), frequency=hz(800), q=q(6.0), env_amount=oc(3.0)),

    # ---- bass arpeggios
    v("Bass Arp", STEPS, vol(0.0, t(0.3), 0.0, t(0.06)), flt(0.0, t(0.15), 0.0, 0.0), octave=F16, frequency=hz(1400),
      q=q(2.5), env_amount=oc(3.0)),
    v("Rolling Arp Bass", STEPS, vol(0.0, t(0.4), 0.0, t(0.04)), flt(0.0, t(0.08), 0.0, 0.0), tempo=pulses(140),
      gate_time=gate(0.05), octave=F16, osc1_wave=PW, pulse_width=0.6, osc_balance=0.0, frequency=hz(1800), q=q(2.0),
      env_amount=oc(3.5)),
    v("Sub Arp", STEPS, vol(0.0, t(0.4), 0.0, t(0.08)), octave=F32, osc1_wave=TRI, osc2_wave=SQR, osc_balance=0.4,
      frequency=hz(2000), q=q(1.0), env_amount=0.5, filter_drive=db(5.0)),
    v("Octave Bass Arp", STEPS, vol(0.0, t(0.3), 0.0, t(0.06)), flt(0.0, t(0.15), 0.0, 0.0), octave=F16,
      osc2_octave=shift(1), osc_balance=0.4, frequency=hz(1500), q=q(3.0), env_amount=oc(3.0)),
    v("Pulse Bass Arp", STEPS, vol(0.0, t(0.3), 0.0, t(0.06)), flt(0.0, t(0.15), 0.0, 0.0), octave=F16,
      osc1_wave=PW, pulse_width=0.8, osc2_wave=OSC1, detune=ct(8), frequency=hz(1300), q=q(3.0), env_amount=oc(3.0)),
    v("Squelch Arp", vol(0.0, t(2.0), 1.0, t(0.05)), flt(0.0, t(0.25), 0.0, 0.0), function=ARP, arp_direction=UP,
      triggering=RPT2, tempo=pulses(125), gate_time=gate(0.07), octave=F16, osc_balance=0.0, glide_type=AUTO,
      glide_time=glide(0.08), frequency=hz(1200), q=q(14.0), env_amount=oc(3.5), filter_drive=db(6.0)),
    v("Deep Arp", STEPS, vol(0.0, t(0.5), 0.0, t(0.1)), flt(0.0, t(0.25), 0.0, 0.0), octave=F16, detune=ct(10),
      frequency=hz(600), q=q(4.0), env_amount=oc(2.5)),
    v("Funky Arp", STEPS, vol(0.0, t(0.45), 0.0, t(0.05)), flt(0.0, t(0.1), 0.0, 0.0), tempo=pulses(110), octave=F16,
      osc1_wave=SQR, osc_balance=0.0, filter_type=BP, separation=0.2, frequency=hz(900), q=q(5.0),
      env_amount=oc(2.5)),

    # ---- bells, keys and strings
    v("Music Box Arp", STEPS, vol(0.0, t(1.2), 0.0, t(0.4)), tempo=pulses(100), gate_time=gate(0.1), octave=F4,
      osc1_wave=TRI, osc2_wave=TRI, osc2_octave=shift(1), osc_balance=0.25, frequency=hz(5000), q=q(1.0),
      env_amount=0.5),
    v("Harp Arp", STEPS, vol(0.0, t(1.4), 0.0, t(0.5)), flt(0.0, t(0.4), 0.0, 0.0), tempo=pulses(96, 3),
      osc1_wave=PW, pulse_width=0.55, osc2_wave=TRI, osc2_octave=shift(1), frequency=hz(1600), q=q(1.5),
      env_amount=oc(2.0)),
    v("Marimba Arp", STEPS, vol(0.0, t(0.6), 0.0, t(0.2)), flt(0.0, t(0.1), 0.0, 0.0), osc1_wave=SQR, osc_balance=0.0,
      filter_type=BP, separation=0.1, frequency=hz(700), q=q(3.0), env_amount=oc(2.0)),
    v("Harpsichord Arp", STEPS, vol(0.0, t(1.0), 0.0, t(0.2)), flt(0.0, t(0.5), 0.0, 0.0), osc1_special=HARPSICHORD,
      osc2_wave=OSC1, osc2_octave=shift(1), osc_balance=0.4, frequency=hz(2500), q=q(1.5), env_amount=oc(2.0)),
    v("Organ Arp", vol(0.0, t(2.0), 1.0, t(0.05)), function=ARP, arp_direction=UP_DOWN, triggering=MULT,
      tempo=pulses(125), osc1_special=FULL_ORGAN, osc_balance=0.0, frequency=hz(5000), q=0.0, env_amount=0.5,
      filter_drive=db(8.0)),
    v("Celesta Arp", STEPS, vol(0.0, t(0.9), 0.0, t(0.3)), gate_time=gate(0.08), octave=F2, osc1_wave=TRI,
      osc_balance=0.0, frequency=hz(6000), q=q(1.0), env_amount=0.5),
    v("Steel Arp", STEPS, vol(0.0, t(0.8), 0.0, t(0.3)), flt(0.0, t(0.2), 0.0, 0.0), osc1_special=WAVE_11,
      osc2_wave=TRI, osc2_octave=shift(1), osc_balance=0.3, frequency=hz(2500), q=q(3.0), env_amount=oc(1.5)),
    v("String Arp", vol(a(0.05), t(1.0), vs(-6.0), t(0.3)), VIBRATO, function=ARP, arp_direction=UP,
      triggering=RPT1, tempo=pulses(120, 2), gate_time=gate(0.2), detune=ct(12), frequency=hz(2000), q=q(1.0),
      env_amount=0.5),

    # ---- odd waves and colours
    v("Random Filter Arp", STEPS, TICK, NIP, lfo_wave=L_RND, lfo_rate=rate(8.33), lfo_filter=oc(1.5),
      frequency=hz(900), q=q(6.0), env_amount=oc(2.0)),
    v("Ring Arp", STEPS, TICK, osc1_special=WAVE_9, osc2_wave=OSC1, interval=semis(7), osc_balance=0.4,
      frequency=hz(3000), q=q(1.5), env_amount=0.5),
    v("Strong Arp", STEPS, TICK, NIP, osc1_special=STRONG_LEAD, detune=ct(6), frequency=hz(1200), q=q(3.0),
      env_amount=oc(2.5)),
    v("Double Pulse Arp", STEPS, TICK, NIP, osc1_special=DOUBLE_PULSE, osc2_wave=OSC1, osc2_octave=shift(-1),
      osc_balance=0.4, frequency=hz(1300), q=q(2.5), env_amount=oc(2.5)),
    v("Random Wave Arp", STEPS, TICK, osc1_special=RANDOM_WAVE, osc_balance=0.0, frequency=hz(3000), q=q(1.5),
      env_amount=0.5, filter_drive=db(7.0)),
    v("Gapped Arp", STEPS, TICK, NIP, osc1_special=WAVE_10, osc2_wave=OSC1, detune=ct(7), frequency=hz(1800),
      q=q(2.0), env_amount=oc(2.0)),
    v("Harsh Arp", STEPS, TICK, NIP, osc1_special=WAVE_12, osc_balance=0.0, frequency=hz(1500), q=q(4.0),
      env_amount=oc(2.5), filter_drive=db(8.0)),
    v("Tick Arp", STEPS, vol(0.0, t(0.25), 0.0, t(0.02)), gate_time=gate(0.04), noise_balance=0.35, octave=F4,
      osc1_wave=SQR, filter_type=HP, frequency=hz(1500), q=q(3.0), env_amount=0.5),
    v("Trill Arp", STEPS, vol(0.0, t(0.5), 0.0, t(0.1)), NIP, tempo=pulses(100, 2), gate_time=gate(0.2),
      lfo_wave=L_SQR, lfo_rate=rate(14.0), lfo_pitch=st(2.0), osc1_wave=PW, pulse_width=0.5, frequency=hz(1500),
      q=q(2.0), env_amount=oc(2.0)),
    v("Vibrato Arp", vol(0.0, t(0.8), vs(-8.0), t(0.3)), flt(0.0, t(0.5), 0.3, t(0.3)),
      dict(lfo_wave=L_TRI, lfo_rate=rate(5.5), lfo_pitch=st(0.3), lfo_intro=intro(0.15)), function=ARP,
      arp_direction=UP, triggering=RPT12, tempo=pulses(90, 2), gate_time=gate(0.25), osc1_wave=TRI,
      frequency=hz(1600), q=q(1.5), env_amount=oc(2.0)),
    # the sections ring an octave over each step; the volume strikes them
    v("Singing Arp", STEPS, vol(0.0, t(0.4), 0.0, t(0.1)), osc1_wave=TRI, osc_balance=0.0, filter_drive=db(-16.0),
      q=SINGS, frequency=hz(523.25), env_amount=0.5),
    v("Laser Arp", STEPS, SHORT, flt(0.0, t(0.1), 0.0, 0.0), lfo_wave=L_ENV, lfo_pitch=st(7.0), octave=F4,
      osc1_wave=SQR, osc_balance=0.0, frequency=hz(2000), q=q(5.0), env_amount=oc(2.5)),

    # ---- synced: the steps are the DAW's while it plays
    v("Synced Arp", STEPS, SYNCED, TICK, NIP, detune=ct(7), frequency=hz(1000), q=q(4.0), env_amount=oc(3.0)),
    v("Synced Eighths", STEPS, SYNCED, vol(0.0, t(0.5), 0.0, t(0.12)), flt(0.0, t(0.25), 0.0, 0.0),
      tempo=divide(2), gate_time=gate(0.12), osc1_wave=PW, pulse_width=0.6, frequency=hz(900), q=q(3.5),
      env_amount=oc(3.0)),
    v("Synced Dotted", STEPS, SYNCED, TICK, NIP, tempo=divide(3), gate_time=gate(0.08), osc1_wave=SQR,
      osc2_octave=shift(1), osc_balance=0.4, frequency=hz(1100), q=q(3.0), env_amount=oc(3.0)),
    v("Synced Quarters", STEPS, SYNCED, vol(0.0, t(0.8), 0.0, t(0.2)), flt(0.0, t(0.4), 0.0, 0.0), tempo=divide(4),
      gate_time=gate(0.2), detune=ct(9), frequency=hz(800), q=q(2.5), env_amount=oc(3.0)),
    v("Synced Memory", STEPS, SYNCED, REMEMBERS, TICK, NIP, arp_direction=UP_DOWN, osc1_wave=PW, pulse_width=0.7,
      frequency=hz(1000), q=q(4.0), env_amount=oc(3.0)),
    v("Synced Bass Arp", STEPS, SYNCED, vol(0.0, t(0.45), 0.0, t(0.05)), flt(0.0, t(0.1), 0.0, 0.0), octave=F16,
      frequency=hz(1600), q=q(2.5), env_amount=oc(3.5)),
    v("Synced Filter Steps", HELD, NIP, function=ARP, arp_direction=UP, triggering=RPT2, tempo=EXT_CLOCK,
      gate_time=gate(0.06), osc2_wave=PW, pulse_width=0.5, frequency=hz(600), q=q(9.0), env_amount=oc(3.5)),
    v("Synced Legato", HELD, function=ARP, arp_direction=UP_DOWN, triggering=MULT, tempo=EXT_CLOCK, detune=ct(6),
      frequency=hz(1400), q=q(2.0), env_amount=0.5, lfo_wave=L_TRI, lfo_rate=rate(0.25), lfo_filter=oc(0.8)),
]
