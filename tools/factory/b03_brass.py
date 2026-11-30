# Oxide's factory bank Brass: 32 voices, every one set by hand (tools/factory/voice.py has the helpers' laws).
from voice import *

NAME, STEM = "Brass", "03_Brass"


def v(name, *parts, **knobs):
    return voice(name, NAME, *parts, **knobs)


# the brass player's breath: a quick swell, the filter opening a little later than the volume
BLOW = vol(a(0.02), t(2.0), 1.0, t(0.25))
HORN_VIBRATO = dict(lfo_wave=L_TRI, lfo_rate=rate(5.2), lfo_pitch=st(0.15), lfo_intro=intro(0.9))

VOICES = [
    v("Oxide Brass", BLOW, flt(t(0.12), t(0.6), 0.55, t(0.3)), detune=ct(6), frequency=hz(600), q=q(1.2),
      env_amount=oc(3.5)),
    v("Horn", vol(a(0.03), t(2.0), 1.0, t(0.3)), flt(t(0.2), t(0.8), 0.5, t(0.3)), osc2_wave=SQR, detune=ct(5),
      frequency=hz(500), q=q(1.0), env_amount=oc(3.0)),
    v("Trumpet", vol(a(0.02), t(2.0), 1.0, t(0.2)), flt(t(0.08), t(0.5), 0.5, t(0.2)), HORN_VIBRATO, osc2_wave=PW,
      pulse_width=0.5, frequency=hz(900), q=q(2.0), env_amount=oc(3.0)),
    v("Low Brass", vol(a(0.04), t(2.0), 1.0, t(0.3)), flt(t(0.15), t(0.7), 0.5, t(0.3)), octave=F16, detune=ct(7),
      frequency=hz(800), q=q(1.2), env_amount=oc(3.0)),
    v("Brass Stab", vol(0.0, t(1.0), 0.0, t(0.15)), flt(t(0.02), t(0.4), 0.0, t(0.2)), detune=ct(8),
      frequency=hz(700), q=q(1.5), env_amount=oc(4.0)),
    v("Swell Brass", vol(a(0.6), t(2.0), 1.0, t(0.6)), flt(t(1.2), t(1.5), 0.6, t(0.6)), detune=ct(6),
      frequency=hz(500), q=q(1.5), env_amount=oc(3.5)),
    v("Muted Brass", BLOW, flt(t(0.1), t(0.5), 0.4, t(0.2)), filter_type=BP, separation=0.3, frequency=hz(700),
      q=q(3.0), env_amount=oc(2.5)),
    v("Fifth Brass", vol(a(0.03), t(2.0), 1.0, t(0.3)), flt(t(0.15), t(0.7), 0.5, t(0.3)), interval=semis(7),
      osc_balance=0.4, frequency=hz(600), q=q(1.5), env_amount=oc(3.0)),
    v("Bright Brass", vol(a(0.015), t(2.0), 1.0, t(0.25)), flt(t(0.08), t(0.6), 0.6, t(0.3)), detune=ct(7),
      frequency=hz(900), q=q(1.8), env_amount=oc(4.0), filter_drive=db(6.0)),
    v("Tuba", vol(a(0.05), t(2.0), 1.0, t(0.3)), flt(t(0.2), t(0.8), 0.4, t(0.3)), octave=F32, osc2_wave=SQR,
      frequency=hz(1500), q=q(1.0), env_amount=oc(2.5)),
    v("Brass Fall", BLOW, flt(t(0.1), t(0.6), 0.5, t(0.3)), detune=ct(6), bend_amount=5.0 / 14.0, glide_type=N,
      glide_time=glide(0.15), frequency=hz(650), q=q(1.5), env_amount=oc(3.0)),
    v("Synth Horns", vol(a(0.03), t(2.0), 1.0, t(0.3)), flt(t(0.15), t(0.7), 0.5, t(0.3)), osc1_wave=PWM,
      osc2_wave=PWM, pulse_width=0.6, frequency=hz(600), q=q(1.5), env_amount=oc(3.0)),
    v("French Horn", vol(a(0.06), t(2.0), 1.0, t(0.4)), flt(t(0.25), t(1.0), 0.45, t(0.4)), HORN_VIBRATO,
      osc1_wave=TRI, osc2_wave=SAW, osc_balance=0.45, frequency=hz(450), q=q(0.9), env_amount=oc(2.5)),
    v("Trombone", vol(a(0.05), t(2.0), 1.0, t(0.3)), flt(t(0.18), t(0.8), 0.5, t(0.3)), octave=F16, glide_type=AUTO,
      glide_time=glide(0.2), triggering=SGL, detune=ct(4), frequency=hz(700), q=q(1.4), env_amount=oc(2.8)),
    v("Flugel", vol(a(0.03), t(2.0), 1.0, t(0.3)), flt(t(0.12), t(0.7), 0.4, t(0.3)), HORN_VIBRATO, osc1_wave=TRI,
      osc2_wave=SQR, osc_balance=0.4, frequency=hz(800), q=q(1.0), env_amount=oc(2.2)),
    v("Sax Section", vol(a(0.02), t(2.0), 1.0, t(0.2)), flt(t(0.05), t(0.5), 0.5, t(0.2)), HORN_VIBRATO,
      osc1_wave=PW, pulse_width=0.75, osc2_wave=SAW, detune=ct(8), filter_type=BP, separation=0.4,
      frequency=hz(900), q=q(2.5), env_amount=oc(2.0)),
    v("Brass Choir", vol(a(0.25), t(2.0), 1.0, t(0.8)), flt(t(0.5), t(1.5), 0.6, t(0.8)), detune=ct(12),
      osc2_octave=shift(-1), frequency=hz(550), q=q(1.2), env_amount=oc(3.0)),
    v("Punch Section", vol(0.0, t(0.8), vs(-10.0), t(0.15)), flt(t(0.01), t(0.3), 0.3, t(0.15)), osc1_wave=SQR,
      detune=ct(9), frequency=hz(800), q=q(2.0), env_amount=oc(3.5), filter_drive=db(4.0)),
    v("Sforzando", vol(0.0, t(0.6), vs(-14.0), t(0.3)), flt(0.0, t(0.25), 0.35, t(0.3)), detune=ct(7),
      frequency=hz(700), q=q(1.8), env_amount=oc(4.5)),
    v("Strong Brass", BLOW, flt(t(0.1), t(0.6), 0.5, t(0.3)), osc1_special=STRONG_LEAD, osc2_wave=SAW, detune=ct(6),
      frequency=hz(650), q=q(1.5), env_amount=oc(3.0)),
    v("Pulse Brass", BLOW, flt(t(0.12), t(0.6), 0.5, t(0.3)), osc1_wave=PW, pulse_width=0.35, osc2_wave=OSC1,
      detune=ct(6), frequency=hz(600), q=q(1.6), env_amount=oc(3.2)),
    v("Distant Fanfare", vol(a(0.05), t(2.0), 1.0, t(0.6)), flt(t(0.2), t(0.8), 0.4, t(0.5)), interval=semis(5),
      osc_balance=0.45, osc2_octave=shift(1), frequency=hz(500), q=q(1.0), env_amount=oc(2.5)),
    v("Bugle", vol(a(0.02), t(2.0), 1.0, t(0.2)), flt(t(0.06), t(0.4), 0.55, t(0.2)), HORN_VIBRATO, osc_balance=0.0,
      osc1_wave=PW, pulse_width=0.45, frequency=hz(1000), q=q(1.8), env_amount=oc(2.5)),
    v("Growl Brass", BLOW, flt(t(0.1), t(0.6), 0.5, t(0.3)), lfo_wave=L_TRI, lfo_rate=rate(24.0),
      lfo_filter=oc(0.4), detune=ct(7), frequency=hz(650), q=q(2.0), env_amount=oc(3.0), filter_drive=db(5.0)),
    v("Duo Brass", BLOW, flt(t(0.12), t(0.6), 0.55, t(0.3)), function=DUO, frequency=hz(650), q=q(1.3),
      env_amount=oc(3.2)),
    v("Slow Horns", vol(a(0.4), t(2.0), 1.0, t(0.7)), flt(t(0.8), t(1.2), 0.6, t(0.6)), osc1_wave=PWM,
      osc2_wave=SAW, pulse_width=0.5, detune=ct(6), frequency=hz(450), q=q(1.2), env_amount=oc(3.0)),
    v("Harmon Mute", BLOW, flt(t(0.06), t(0.5), 0.45, t(0.2)), HORN_VIBRATO, osc_balance=0.0, filter_type=BP,
      separation=0.1, frequency=hz(1100), q=q(5.0), env_amount=oc(1.8)),
    v("Brass Swell Duo", vol(a(0.5), t(2.0), 1.0, t(0.6)), flt(t(1.0), t(1.2), 0.6, t(0.6)), function=DUO,
      detune=ct(5), frequency=hz(500), q=q(1.4), env_amount=oc(3.0)),
    v("Cornet", vol(a(0.02), t(2.0), 1.0, t(0.2)), flt(t(0.07), t(0.5), 0.5, t(0.2)), osc1_wave=SQR, osc2_wave=SAW,
      osc2_octave=shift(1), osc_balance=0.35, frequency=hz(850), q=q(1.5), env_amount=oc(2.8)),
    v("Hard Brass", vol(0.0, t(2.0), 1.0, t(0.2)), flt(0.0, t(0.4), 0.55, t(0.2)), detune=ct(10), frequency=hz(900),
      q=q(2.5), env_amount=oc(4.0), filter_drive=db(9.0)),
    v("Velvet Horns", vol(a(0.08), t(2.0), 1.0, t(0.5)), flt(t(0.3), t(1.0), 0.45, t(0.4)), osc1_wave=TRI,
      osc2_wave=SAW, detune=ct(8), osc_balance=0.5, frequency=hz(420), q=q(0.9), env_amount=oc(2.4)),
    v("Eighties Brass", vol(a(0.01), t(2.0), 1.0, t(0.3)), flt(t(0.06), t(0.5), 0.45, t(0.3)), detune=ct(11),
      osc2_octave=shift(-1), frequency=hz(750), q=q(1.6), env_amount=oc(3.8)),
]
