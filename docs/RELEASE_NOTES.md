Oxide — a monophonic (and duophonic) synthesizer modelled on the circuits of the British instrument of 1983: digital
oscillators into an analog filter board. VST3 and a standalone program for Windows, macOS (also an Audio Unit) and
Linux.

- The front panel is the instrument's, control for control: its 28 knobs, 8 rotary switches and 12 push buttons, the
  five OCTAVE lamps and BEAT.
- Two digital oscillators: 8-bit stepped waves (TRI, SAW, SQR, PW, PWM with their own LFOs, OFF / OSC1), five OCTAVE
  registers, OCTAVE SHIFT, DE TUNE, FINE TUNE; TUNE / TRANSPOSE and INTERVAL set with their buttons and a key; the
  steps' own sound, without aliasing.
- The filter board after its schematic: two 12 dB sections of LM13600 integrators in a row - LP, HP or BP, with or
  without tracking, SEPARATION up to four octaves, Q up to the sections singing by themselves, their diodes holding the
  singing; FILTER DRIVE into op-amps on +-5 V; the OTA VCA after it.
- Two envelopes as the manual describes them: the volume's attack linear, the rest exponential, the filter envelope's
  delay when its SUSTAIN is zero; TRIGGERING SGL, MULT, RPT1, RPT2, RPT1&2, EXT with TEMPO and GATE TIME.
- The LFO (TRI, SAW, SQR, ENV, KBD, R) with INTRO, the wheels' own amounts, GLIDE in six types, FUNCTION NORM, ARP, DUO
  and the same with HOLD.
- The instrument's sequencer, worked with its own buttons and the keys: 22 sequences (12 simple, 10 chains with voice
  changes), 1500 events; notes, legato notes, ties, spaces, repeats; stepping, insert, delete, replace; single and
  repeated play, immediate play; on TEMPO or the DAW's clock; kept with the project.
- Special waveforms: five pre-set ones (FULL ORGAN, HARPSICHORD, STRONG LEAD, DOUBLE PULSE, RANDOM), five programmable
  ones and the edit waveform built from 24 harmonics (INS / DEL with the keys), chosen with OSC 1 / OSC 2 and a key.
- The arpeggiator's MEMORY mode (it runs on with the keys let go) beside HANDS-ON; its modes set with the STEP, INSERT
  and DELETE buttons as on the instrument.
- 512 factory voices in ten banks, one a kind of sound (Bass, Leads, Brass, Keys, Plucks, Pads, FX, Arp, Psytrance,
  Acid), built into the plugin.
- Wavetables from WAV files for either oscillator (the display's menu, or a file dropped on the window): every frame
  becomes a cycle of the instrument's 8-bit steps, PW walks through the frames, PWM sweeps them.
- The ARP tab with the Melody Atoms generators and a piano roll; the PRESETS tab.
- A look made of pictures: the skin OSCar_Studio comes with it; Export Skin writes a template to draw a skin from.

New in 0.1.1: every one of the 512 factory voices can be heard, and all are equally loud: each was played and its
VOLUME set by what was measured; some sixty that were clicks or whispers were set anew (longer notes in the short
basses and arpeggios, more level in the organ and harpsichord waves). The plugin comes out about 10 dB louder than
before; a project saved by 0.1.0 is read with its VOLUME turned down by as much, so it sounds as it was saved. A voice
that takes its clock from the DAW (TRIGGERING at EXT, TEMPO at its left end) now plays while the DAW stands still as
well: the clock runs on at the DAW's tempo.

Install: see INSTALL.txt in the package.
