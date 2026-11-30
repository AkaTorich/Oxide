# Oxide's factory bank Keys: 32 voices, every one set by hand (tools/factory/voice.py has the helpers' laws). The
# instrument plays one note (two in DUO): these are keyboard sounds for lines and two-part playing.
from voice import *

NAME, STEM = "Keys", "04_Keys"


def v(name, *parts, **knobs):
    return voice(name, NAME, *parts, **knobs)


ORGAN = vol(0.0, t(2.0), 1.0, t(0.05))
LESLIE = dict(lfo_wave=L_TRI, lfo_rate=rate(6.5), lfo_pitch=st(0.08), lfo_filter=oc(0.15))

VOICES = [
    # ---- organs
    v("Full Organ", ORGAN, osc1_special=FULL_ORGAN, osc_balance=0.0, frequency=hz(6000), q=0.0, env_amount=0.5,
      filter_drive=db(8.0)),
    v("Organ", ORGAN, osc1_wave=SQR, osc2_wave=SQR, osc2_octave=shift(1), frequency=hz(6000), q=0.0,
      env_amount=0.5),
    v("Organ Sixteen", ORGAN, octave=F16, osc1_wave=SQR, osc2_wave=TRI, osc2_octave=shift(2), frequency=hz(5000),
      q=0.0, env_amount=0.5),
    v("Rotary Organ", ORGAN, LESLIE, osc1_special=FULL_ORGAN, osc2_wave=TRI, osc2_octave=shift(1), osc_balance=0.35,
      frequency=hz(5000), q=q(0.8), env_amount=0.5),
    v("Chapel Organ", vol(a(0.05), t(2.0), 1.0, t(0.6)), octave=F16, osc1_special=FULL_ORGAN, osc2_wave=TRI,
      osc2_octave=shift(1), osc_balance=0.3, frequency=hz(3500), q=q(0.6), env_amount=0.5, filter_drive=db(7.0)),
    v("Percussive Organ", vol(0.0, t(2.0), 1.0, t(0.05)), flt(0.0, t(0.25), 0.4, t(0.05)), osc1_wave=SQR,
      osc2_wave=SQR, osc2_octave=shift(2), interval=semis(7), osc_balance=0.35, frequency=hz(2500), q=q(1.0),
      env_amount=oc(2.0)),
    v("Combo Organ", ORGAN, osc1_wave=PW, pulse_width=0.6, osc2_wave=SQR, osc2_octave=shift(1), osc_balance=0.4,
      lfo_wave=L_TRI, lfo_rate=rate(6.0), lfo_pitch=st(0.1), frequency=hz(4500), q=q(1.2), env_amount=0.5),
    v("Reed Organ", vol(a(0.02), t(2.0), 1.0, t(0.15)), osc1_wave=PW, pulse_width=0.85, osc2_wave=OSC1,
      detune=ct(3), frequency=hz(2500), q=q(1.0), env_amount=0.5),

    # ---- struck and plucked keys
    v("Clav", vol(0.0, t(1.2), 0.0, t(0.1)), flt(0.0, t(0.3), 0.0, t(0.1)), osc1_wave=PW, pulse_width=0.75,
      osc2_wave=OSC1, osc2_octave=shift(1), filter_type=HP, frequency=hz(300), q=q(2.0), env_amount=oc(2.0)),
    v("Funk Clav", vol(0.0, t(0.9), vs(-18.0), t(0.08)), flt(0.0, t(0.18), 0.0, t(0.08)), osc1_wave=PW,
      pulse_width=0.85, osc_balance=0.0, filter_type=BP, separation=0.1, frequency=hz(900), q=q(4.0),
      env_amount=oc(3.0)),
    v("Electric Piano", vol(0.0, t(3.0), vs(-24.0), t(0.4)), flt(0.0, t(1.0), 0.2, t(0.4)), osc1_wave=TRI,
      osc2_wave=SQR, osc2_octave=shift(1), osc_balance=0.35, frequency=hz(1500), q=q(1.0), env_amount=oc(2.0)),
    v("Tine Piano", vol(0.0, t(3.5), vs(-30.0), t(0.5)), osc1_wave=TRI, osc2_special=WAVE_8, osc2_octave=shift(1),
      osc_balance=0.3, frequency=hz(2500), q=q(1.0), env_amount=0.5),
    v("Harpsichord", vol(0.0, t(2.0), 0.0, t(0.15)), flt(0.0, t(0.8), 0.0, t(0.2)), osc1_special=HARPSICHORD,
      osc2_wave=OSC1, osc2_octave=shift(1), osc_balance=0.4, frequency=hz(2500), q=q(1.5), env_amount=oc(2.0)),
    v("Lute Keys", vol(0.0, t(2.5), 0.0, t(0.3)), flt(0.0, t(0.4), 0.0, t(0.2)), osc1_special=HARPSICHORD,
      osc_balance=0.0, filter_type=BP, separation=0.3, frequency=hz(1200), q=q(2.0), env_amount=oc(2.0),
      filter_drive=db(7.0)),
    v("Toy Piano", vol(0.0, t(1.5), 0.0, t(0.2)), octave=F4, osc1_wave=TRI, osc2_wave=SQR, interval=semis(7),
      osc_balance=0.3, frequency=hz(4000), q=q(1.0), env_amount=oc(1.0)),
    v("Upright Synth", vol(0.0, t(2.5), vs(-20.0), t(0.4)), flt(0.0, t(0.7), 0.2, t(0.4)), detune=ct(5),
      frequency=hz(900), q=q(1.0), env_amount=oc(2.5)),
    v("Honky Keys", vol(0.0, t(2.2), vs(-24.0), t(0.3)), flt(0.0, t(0.6), 0.15, t(0.3)), detune=ct(22),
      osc1_wave=SQR, osc2_wave=SAW, frequency=hz(1100), q=q(1.2), env_amount=oc(2.2)),
    v("Dulcimer", vol(0.0, t(1.8), 0.0, t(0.5)), flt(0.0, t(0.5), 0.0, t(0.2)), osc1_wave=PW, pulse_width=0.65,
      osc2_wave=TRI, osc2_octave=shift(1), detune=ct(6), frequency=hz(1600), q=q(2.5), env_amount=oc(2.5)),

    # ---- bells and mallets
    v("Vibes", vol(0.0, t(3.0), 0.0, t(1.0)), osc1_wave=TRI, osc2_wave=TRI, osc2_octave=shift(2), osc_balance=0.25,
      lfo_wave=L_TRI, lfo_rate=rate(5.0), lfo_filter=oc(0.5), frequency=hz(2000), q=q(1.0), env_amount=0.5),
    v("Bell Keys", vol(0.0, t(4.0), 0.0, t(1.5)), osc1_special=WAVE_8, osc2_wave=OSC1, detune=ct(4),
      osc_balance=0.5, octave=F16, frequency=hz(3000), q=q(2.0), env_amount=oc(1.0)),
    v("Celesta", vol(0.0, t(2.0), 0.0, t(0.6)), octave=F2, osc1_wave=TRI, osc2_wave=TRI, osc_balance=0.2,
      frequency=hz(6000), q=q(1.0), env_amount=0.5),
    v("Glockenspiel", vol(0.0, t(2.5), 0.0, t(0.8)), octave=F4, osc1_wave=TRI, osc2_special=WAVE_8,
      osc2_octave=shift(1), osc_balance=0.4, frequency=hz(6000), q=q(0.8), env_amount=0.5),
    v("Music Box", vol(0.0, t(1.8), 0.0, t(0.6)), octave=F4, osc1_wave=TRI, osc2_wave=TRI, interval=semis(7),
      osc2_octave=shift(1), osc_balance=0.25, frequency=hz(5000), q=q(1.0), env_amount=0.5),
    v("Ring Mallet", vol(0.0, t(1.5), 0.0, t(0.4)), osc1_special=WAVE_9, osc2_wave=TRI, osc_balance=0.3,
      frequency=hz(3500), q=q(1.0), env_amount=0.5),
    v("Wood Mallet", vol(0.0, t(1.2), 0.0, t(0.2)), flt(0.0, t(0.12), 0.0, t(0.1)), osc1_wave=SQR, osc_balance=0.0,
      filter_type=BP, separation=0.15, frequency=hz(700), q=q(3.0), env_amount=oc(2.0)),
    v("Steel Drum", vol(0.0, t(1.6), 0.0, t(0.4)), flt(0.0, t(0.3), 0.0, t(0.2)), osc1_special=WAVE_11,
      osc2_wave=TRI, osc2_octave=shift(1), interval=semis(7), osc_balance=0.3, frequency=hz(2500), q=q(3.0),
      env_amount=oc(1.5)),

    # ---- reeds and pipes
    v("Reed", vol(a(0.01), t(2.0), 1.0, t(0.1)), osc1_wave=PW, pulse_width=0.85, osc2_wave=OSC1, detune=ct(3),
      frequency=hz(2500), q=q(1.0), env_amount=0.5),
    v("Pipe", vol(a(0.03), t(2.0), 1.0, t(0.15)), osc1_wave=TRI, osc2_wave=TRI, osc2_octave=shift(1),
      noise_balance=0.15, frequency=hz(3000), q=q(0.8), env_amount=0.5),
    v("Accordion", vol(a(0.03), t(2.0), 1.0, t(0.15)), osc1_wave=PW, pulse_width=0.7, osc2_wave=OSC1, detune=ct(14),
      frequency=hz(3000), q=q(1.2), env_amount=0.5),
    v("Harmonium", vol(a(0.08), t(2.0), 1.0, t(0.3)), osc1_wave=PW, pulse_width=0.8, osc2_wave=SQR,
      osc2_octave=shift(-1), osc_balance=0.4, detune=ct(4), frequency=hz(2200), q=q(1.0), env_amount=0.5),
    v("Duo Organ", ORGAN, function=DUO, osc1_special=FULL_ORGAN, osc2_special=FULL_ORGAN, frequency=hz(5000),
      q=0.0, env_amount=0.5),
    v("Duo Piano", vol(0.0, t(3.0), vs(-24.0), t(0.4)), flt(0.0, t(0.9), 0.2, t(0.4)), function=DUO, osc1_wave=TRI,
      osc2_wave=TRI, frequency=hz(1600), q=q(1.0), env_amount=oc(2.0)),
]
