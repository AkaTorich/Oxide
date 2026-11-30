// Oxide: every parameter, once. The host's parameters, the presets and the window's controls are made from this
// list; new ones go to the end of their group so saved projects keep reading.
//   OXIDE_PARAM(Name, "id", minimum, maximum, default, kind, "Name shown", "choices|for|a|switch")
// kinds: kKnob (0 ... 1 of a rotation), kSwitch (positions).
// The first group is the instrument's programmable voice, in the order of the owner's manual's section 4; from Volume
// on is what its voices did not store (FINE TUNE, TEMPO, the volume control). A preset here keeps all of them - and,
// beside them, everything else the synthesizer holds (presets.h) - so a preset can be handed to someone whole.
// TUNE / TRANSPOSE and INTERVAL are set on the instrument with a button and a key; here they are switches of fifteen
// positions, -7 ... +7 semitones. The arpeggiator's direction and mode are set with the STEP, INSERT and DELETE
// buttons, a special waveform with OSC 1 / OSC 2 and a key (section 9): each is a parameter too, so a voice keeps it
// as the instrument's did ("the PANEL voice and all the PRE-SET voices initially set the arpeggiator modes to UP/DOWN
// and HANDS-ON"). The special waveforms' last two positions are the loaded wavetables (engine/wavetable.h), which the
// instrument has not: the display's menu loads them.
// The Init sound: both oscillators sawtooth in unison through the low-pass, opened by the filter envelope.

OXIDE_PARAM (Osc1Wave,     "osc1_wave",     0.0, 5.0,  1.0,   kSwitch, "Osc 1 Waveform",     "Tri|Saw|Square|PW|PWM|Off")
OXIDE_PARAM (Osc2Wave,     "osc2_wave",     0.0, 5.0,  1.0,   kSwitch, "Osc 2 Waveform",     "Tri|Saw|Square|PW|PWM|Osc 1")
OXIDE_PARAM (PulseWidth,   "pulse_width",   0.0, 1.0,  0.0,   kKnob,   "Pulse Width",        "")
OXIDE_PARAM (Octave,       "octave",        0.0, 4.0,  2.0,   kSwitch, "Octave",             "32'|16'|8'|4'|2'")
OXIDE_PARAM (Osc2Octave,   "osc2_octave",   0.0, 5.0,  2.0,   kSwitch, "Osc 2 Octave Shift", "-2|-1|0|+1|+2|+3")
OXIDE_PARAM (Detune,       "detune",        0.0, 1.0,  0.5,   kKnob,   "Osc 2 Detune",       "")
OXIDE_PARAM (Transpose,    "transpose",     0.0, 14.0, 7.0,   kSwitch, "Transpose",          "-7|-6|-5|-4|-3|-2|-1|0|+1|+2|+3|+4|+5|+6|+7")
OXIDE_PARAM (Interval,     "interval",      0.0, 14.0, 7.0,   kSwitch, "Interval",           "-7|-6|-5|-4|-3|-2|-1|0|+1|+2|+3|+4|+5|+6|+7")
OXIDE_PARAM (GlideType,    "glide_type",    0.0, 5.0,  0.0,   kSwitch, "Glide Type",         "N|Auto|Gliss|Fix N|Fix A|Fix G")
OXIDE_PARAM (GlideTime,    "glide_time",    0.0, 1.0,  0.0,   kKnob,   "Glide Time",         "")
OXIDE_PARAM (OscBalance,   "osc_balance",   0.0, 1.0,  0.5,   kKnob,   "Osc Balance",        "")
OXIDE_PARAM (NoiseBalance, "noise_balance", 0.0, 1.0,  0.0,   kKnob,   "Noise Balance",      "")
OXIDE_PARAM (Drive,        "filter_drive",  0.0, 1.0,  0.6,   kKnob,   "Filter Drive",       "")
OXIDE_PARAM (LfoWave,      "lfo_wave",      0.0, 5.0,  0.0,   kSwitch, "LFO Waveform",       "Tri|Saw|Square|Env|Kbd|Random")
OXIDE_PARAM (LfoRate,      "lfo_rate",      0.0, 1.0,  0.6,   kKnob,   "LFO Rate",           "")
OXIDE_PARAM (Intro,        "lfo_intro",     0.0, 1.0,  0.0,   kKnob,   "Intro",              "")
OXIDE_PARAM (LfoPitch,     "lfo_pitch",     0.0, 1.0,  0.5,   kKnob,   "Pitch Mod",          "")
OXIDE_PARAM (LfoFilter,    "lfo_filter",    0.0, 1.0,  0.5,   kKnob,   "LFO Filter Amount",  "")
OXIDE_PARAM (BendAmount,   "bend_amount",   0.0, 1.0,  0.143, kKnob,   "Bend Amount",        "")
OXIDE_PARAM (ModPitch,     "mod_pitch",     0.0, 1.0,  0.62,  kKnob,   "Mod Pitch Amount",   "")
OXIDE_PARAM (ModFilter,    "mod_filter",    0.0, 1.0,  0.5,   kKnob,   "Mod Filter Amount",  "")
OXIDE_PARAM (FilterType,   "filter_type",   0.0, 5.0,  0.0,   kSwitch, "Filter Type",        "LP|HP|BP|LP No Track|HP No Track|BP No Track")
OXIDE_PARAM (Separation,   "separation",    0.0, 1.0,  0.0,   kKnob,   "Separation",         "")
OXIDE_PARAM (Frequency,    "frequency",     0.0, 1.0,  0.45,  kKnob,   "Filter Frequency",   "")
OXIDE_PARAM (Q,            "q",             0.0, 1.0,  0.15,  kKnob,   "Q",                  "")
OXIDE_PARAM (EnvAmount,    "env_amount",    0.0, 1.0,  0.75,  kKnob,   "Filter Env Amount",  "")
OXIDE_PARAM (VolAttack,    "env1_a",        0.0, 1.0,  0.0,   kKnob,   "Volume Attack",      "")
OXIDE_PARAM (VolDecay,     "env1_d",        0.0, 1.0,  0.6,   kKnob,   "Volume Decay",       "")
OXIDE_PARAM (VolSustain,   "env1_s",        0.0, 1.0,  1.0,   kKnob,   "Volume Sustain",     "")
OXIDE_PARAM (VolRelease,   "env1_r",        0.0, 1.0,  0.45,  kKnob,   "Volume Release",     "")
OXIDE_PARAM (FilterAttack, "env2_a",        0.0, 1.0,  0.0,   kKnob,   "Filter Attack",      "")
OXIDE_PARAM (FilterDecay,  "env2_d",        0.0, 1.0,  0.55,  kKnob,   "Filter Decay",       "")
OXIDE_PARAM (FilterSustain,"env2_s",        0.0, 1.0,  0.3,   kKnob,   "Filter Sustain",     "")
OXIDE_PARAM (FilterRelease,"env2_r",        0.0, 1.0,  0.45,  kKnob,   "Filter Release",     "")
OXIDE_PARAM (Triggering,   "triggering",    0.0, 5.0,  1.0,   kSwitch, "Triggering",         "SGL|MULT|RPT1|RPT2|RPT1&2|EXT")
OXIDE_PARAM (GateTime,     "gate_time",     0.0, 1.0,  0.3,   kKnob,   "Gate Time",          "")
OXIDE_PARAM (Function,     "function",      0.0, 5.0,  0.0,   kSwitch, "Function",           "Norm|Arp|Duo|Norm Hold|Arp Hold|Duo Hold")
OXIDE_PARAM (ArpDirection, "arp_direction", 0.0, 2.0,  2.0,   kSwitch, "Arp Direction",      "Up|Down|Up/Down")
OXIDE_PARAM (ArpMemory,    "arp_memory",    0.0, 1.0,  0.0,   kSwitch, "Arp Mode",           "Hands-On|Memory")
OXIDE_PARAM (Osc1Special,  "osc1_special",  0.0, 13.0, 0.0,   kSwitch, "Osc 1 Special Wave", "Switch|Full Organ|Harpsichord|Strong Lead|Double Pulse|Random|Wave -8|Wave -9|Wave -10|Wave -11|Wave -12|Edit|Wavetable 1|Wavetable 2")
OXIDE_PARAM (Osc2Special,  "osc2_special",  0.0, 13.0, 0.0,   kSwitch, "Osc 2 Special Wave", "Switch|Full Organ|Harpsichord|Strong Lead|Double Pulse|Random|Wave -8|Wave -9|Wave -10|Wave -11|Wave -12|Edit|Wavetable 1|Wavetable 2")

OXIDE_PARAM (Volume,       "volume",        0.0, 1.0,  0.5,   kKnob,   "Volume",             "")
OXIDE_PARAM (FineTune,     "fine_tune",     0.0, 1.0,  0.5,   kKnob,   "Fine Tune",          "")
OXIDE_PARAM (Tempo,        "tempo",         0.0, 1.0,  0.5,   kKnob,   "Tempo",              "")
