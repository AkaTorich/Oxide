# Oxide

Oxide is a monophonic (and duophonic) synthesizer after the British instrument of 1983 that put digital oscillators in
front of an analog filter: a VST3 plugin, an Audio Unit (macOS) and a standalone app, free for everyone. Its sound is
modelled from the instrument's filter board as its schematic gives it - two filter sections of OTA integrators in a
row, their resonance, the diodes that hold it, the op-amps on their small supply, the VCA after them - and from what
the owner's manual says the instrument's processor does: the 8-bit stepped waves of its oscillators, its envelopes, its
LFO with its delayed modulation, its glide, its triggering and repeats, its arpeggiator. The front panel is the
instrument's, control for control - its 28 knobs, 8 rotary switches, 12 push buttons, the five OCTAVE lamps and BEAT;
the name is Oxide's own.

Written on JUCE 8. The decimator comes from Vital (by Matt Tytel), the ARP tab (its sequencer, piano roll and the
Melody Atoms generators) from Wanderer and Corpuscular; all are GPL v3, so Oxide is free software under the GNU GPL v3
as well: whoever is given the plugin may ask for its source. The ARP tab, the memory of presets with its PRESETS tab
and the look made of pictures are shared by the synths of the line (Lyserginum, Wanderer, Expanse, Polaris, Oxide).

Version 0.1.1. Author: AkaTorich, 2026.

## The sound

- **Oscillators.** Two digital oscillators whose waves are rows of 8-bit steps, as the instrument's DAC makes them:
  TRI, SAW, SQR, PW (from a square to a narrow pulse) and PWM (the width swung by each oscillator's own slow LFO, whose
  rate follows the note). The first can be switched OFF, the second can take the first one's wave (OSC1). The steps'
  own sound is there - on low notes their images fall in the audio band - and the folding of a digital model is not.
  OCTAVE: five registers (32' ... 2') stepped by the buttons, shown by the lamps; OCTAVE SHIFT puts the second
  oscillator two octaves down to three up; DE TUNE (a semitone either way, a dead band in the middle); FINE TUNE.
  TUNE / TRANSPOSE (both oscillators) and INTERVAL (the second) in semitones, seven either way, are set as on the
  instrument: hold the button and play a key -7 ... 7; pressed and let go without a key, back to 0.
- **Mix.** OSC BALANCE (both at full level in the middle, one of them at either end), NOISE BALANCE (the oscillators
  against the noise the same way), FILTER DRIVE: how hard the mix goes into the filter - at its right end the
  filter's op-amps and integrators run into their rails. As on the instrument it has no knob of its own: the VOLUME
  knob sets it while STORE is pressed in, the volume staying where it was.
- **Filter.** Two sections of 12 dB each in a row. LP: both low-pass (24 dB); HP: both high-pass; BP: the first
  high-pass, the second low-pass; and the same three without the filter following the note (NO TRACK). FREQUENCY
  from 16 Hz to 16 kHz; SEPARATION sets the second section up to four octaves above the first - the slope softens
  towards 12 dB, the band widens, two resonances part. Q from none to the sections singing by themselves near its
  end; the diodes of each section hold how loud they sing. AMOUNT: how far the filter envelope moves it, either way.
- **Envelopes.** The volume's: its attack rises linearly in volume, its decay and release fall evenly in decibels;
  less than a millisecond to over a minute. The filter's: all exponential; with its SUSTAIN at zero its RELEASE knob
  becomes a delay (up to a second) before its attack. A key let go in the attack or decay falls with the faster of
  the decay and the release down to the sustain level, then with the release.
- **Triggering.** SGL: the envelopes start only with a key played when no other is down (legato lines run on); MULT:
  with every key that takes effect; RPT1, RPT2, RPT1&2: the volume envelope, the filter envelope or both repeat with
  the TEMPO clock while a key is held, each repeat lasting GATE TIME; EXT: both repeat with the DAW's sixteenths,
  divided by the TEMPO knob (1, 2, 3, 4, 6, 8, 12, 16). TEMPO all the way left (EXT) runs the clock from the DAW as
  well. While the DAW stands still that clock runs on by itself at the DAW's tempo, so such a voice can be tried
  without starting the transport. BEAT lights with the pulses.
- **LFO.** TRI, SAW, SQR (one way only, for trills), ENV (the filter envelope), KBD (the key) and R (a random step
  every cycle); RATE from one cycle in 30 seconds to 30 a second. INTRO: after a new note the modulation starts from
  nothing and grows in after a delay of up to 8 seconds. PITCH MOD (up to seven semitones either way) and AMOUNT (the
  filter's whole range either way).
- **Wheels.** BEND with its AMOUNT (up to 14 semitones); MOD brings in the LFO by its own PITCH and FILTER amounts,
  free of INTRO.
- **Glide.** N (smooth), AUTO (only from a key still held), GLISS (in semitones), and the same with a fixed time for
  any leap (FIX N, FIX A, FIX G); TIME up to 6 seconds an octave, or up to a second for any leap.
- **Function.** NORM: one voice, the newest key sounding, letting it go returns to a key still held; DUO: the lowest
  key held on the first oscillator, the highest on the second; ARP: the keys stepped through with the TEMPO clock, up,
  down or up and down; the same three with HOLD, which keeps the keys after they are let go.
- **The arpeggiator** has the instrument's two modes: HANDS-ON runs through the keys actually held; MEMORY keeps
  adding notes while at least one key (or the SPACE button) is held, and once everything is let go the next key
  starts a new set - the arpeggio runs on by itself, best with ARP HOLD. Its direction and mode are set as on the
  instrument, with the buttons while the arpeggiator runs: ◀STEP down, STEP▶ up, END EDIT (both STEP buttons) up and
  down, DELETE hands-on, INSERT memory; holding a key while pressing a STEP button keeps the sequencer from starting.
  The display says what was set. A voice keeps them; the start is up and down, hands-on.

## Special waveforms

Besides the switches' waves each oscillator can play a special waveform, chosen with its button (OSC 1, OSC 2, or both
at once) and a key, as on the instrument: keys -3 to -7 the five pre-set ones - FULL ORGAN (square waves in six
octaves), HARPSICHORD (a sawtooth with high components over it), STRONG LEAD (a complex pulse), DOUBLE PULSE (two
pulses a cycle, a slightly ringing sound) and RANDOM (very high levels of high harmonics, best in the low registers);
keys -8 to -12 the five programmable ones; key 0 the edit waveform. Turning the oscillator's WAVEFORM switch lets go
of it. The display names the waveform when it is chosen and while the oscillator's button is pressed in.

The edit waveform is built from harmonics: OSC 1 (INS) + a key 1 to 24 inserts that harmonic - the fundamental at
full level, harmonic 2 at half of it, 3 at a third and so on, and each can be inserted again until it is as loud as the
fundamental; OSC 2 (DEL) + a key takes it out the same way; OSC 1 and OSC 2 let go together without a key clear it.
OSC 1 or OSC 2 + STORE + a key -8 to -12 stores it as a programmable waveform. The programmable places hold five waves
to begin with (bell-like, ring-mod-like, a gapped spectrum, a hollow one, a harsh one). A wave built from harmonics
takes a moment to make, as on the instrument: meanwhile the OCTAVE lamps blink and the oscillator plays on what it
played. The waves keep the steps of the instrument's 8-bit converter and are kept with the DAW's project and in the
presets you save.

## Wavetables

Beyond the instrument, each oscillator can play a wavetable loaded from a WAV file. The display's menu has Wavetable:
Load WAV into OSC 1 or into OSC 2 - or drop a WAV file on the window and say which oscillator takes it. Any usual WAV
is read: the wavetables of Serum, Vital, Surge, u-he and the many that follow them, with the marks they write; tables
without a mark, cut into frames of 2048, 1024, 512 or 256 samples as their length allows; single-cycle waves of any
length; 8 to 32 bits or floats, mono or stereo (the first channel). When a file should be cut another way, Frame Length
in the same menu says how long a frame is. A table holds up to 256 frames; of a longer file as many are taken, evenly.

Every frame becomes what the instrument's own waves are - a cycle of 256 8-bit steps, fewer in the upper registers -
so a loaded table sounds through the same stepped converter as the rest. PW walks through the frames: its left end is
the first frame, its right end the last, and between two frames both sound, mixed. With the oscillator's WAVEFORM
switch at PWM its own slow LFO sweeps from the first frame as far as PW says, and back. While PW moves, the display
shows the frame. A table plays as soon as it is loaded; in the menu a click on a loaded table sets its oscillator
playing it or back to its switch's wave, Clear takes it out. As a special waveform it is chosen with the buttons too:
OSC 1 or OSC 2 + key -1 for the table loaded for oscillator 1, key -2 for oscillator 2's - so either oscillator can
play either table. A preset keeps the wavetables its oscillators play, the DAW's project those that are loaded.

## The sequencer

The instrument's own sequencer, worked as it was, with its buttons and the keys (a MIDI keyboard or the DAW): a key
played while a button is held makes a command, the keys being numbered from middle C as key 0 (the instrument's three
octaves run from key -12 to key 24). There are 22 sequences: 1 to 12 hold notes, spaces and repeats; the chains 15 to
24 hold the same and voice changes and the simple sequences in any order. One sequence takes up to 255 events, all of
them together 1500. Every event is a beat of the TEMPO clock (or of the DAW's sixteenths on EXT); GATE TIME sets how
long each note is held.

- **Playing.** SEQ + a key 1 ... 12 or 15 ... 24 chooses a sequence; STEP▶ starts it, pressed again while it plays it
  repeats; ◀STEP cancels the repeat, or stops it; SEQ alone (RESET) takes it back to its start. SEQ + a key -1 ... -12
  plays a simple sequence at once, the playing sequence waiting for it.
- **Editing.** SEQ + STORE + a key starts editing that sequence at its end. A key played alone enters a note, a key
  played before the last one is let go a legato note; STEP▶ with a key held ties the note on for another beat; SPACE
  enters a space; REPEAT EVENT + a key 1 ... 24 repeats the event before it to that many in all. In a chain VOICE + a
  key enters a voice change and SEQ + a key 1 ... 12 a simple sequence. The STEP buttons move back and on through the
  sequence, playing each event (held, they run at the tempo); an entry made after a step replaces the event just
  played, INSERT + an entry puts it before it, DELETE takes out the event just entered or played, INSERT + DELETE
  clears the sequence; SEQ alone jumps to the start, REPEAT EVENT alone to the end; END EDIT leaves the edit. While a
  sequence is edited, the OCTAVE lamps show the register the other way round.
- **Voices.** VOICE + a key 1 ... 24 chooses the voice of that place in the bank in use, a key -1 ... -12 a voice of
  the User bank; VOICE + STORE + a key -1 ... -12 stores the panel's sound there.

While a button is pressed in, a sequence is edited or plays, the display shows the sequence, what it is doing, the
event and the space left, and what a held button waits for. The sequences are kept with the DAW's project and in the
presets you save.

## The window

The panel is the instrument's: a cream panel with a navy field between dark end cheeks, every knob on a cream plate
of its own, in the instrument's order - OSC 1 and OSC 2 with the OCTAVE lamps, the WHEELS' amounts, GLIDE, MIX with
VOLUME, the LFO, the FILTER, ENVELOPES AND TRIGGERING; under them the push buttons of SEMITONE, WAVEFORMS, STORE AND
RECALL and SEQUENCE EDITING and the BEAT lamp; along the bottom the strip that numbers the keys and names their
ranges. The wheels, OCTAVE's buttons and SPACE, which the instrument has beside its keyboard, stand at the left; the
name, the display and the arrows through the presets at the right. As on the instrument no button has a lamp: TUNE /
TRANSPOSE, INTERVAL, OSC 1, OSC 2, VOICE, STORE, SEQ, REPEAT EVENT and (while a sequence is edited) INSERT stay pressed
in when clicked, until a key is played or they are clicked again; OSC 1 and OSC 2 stay in while harmonics are put in
or taken out; the STEP buttons and SPACE are down while held; END EDIT - both STEP buttons at once - is a click on its
words between them. Knobs: drag up and down (Shift for fine), the mouse wheel, double click for the rest position; the
rotary switches step through their positions the same way. The display shows the voice's name and, while a control
moves, its value in seconds, hertz, octaves or decibels. A click on it opens the menu: the presets, Save Preset As,
the skin, Export Skin, and Precision (how finely the voice is computed). The window has three tabs: SYNTH (the panel),
ARP (an arpeggiator with melody generators and a piano roll) and PRESETS (every bank and its voices). It can be made
larger or smaller; skins drawn as pictures can redraw or rearrange the whole panel, and Export Skin writes a template
to start one from.

## Presets

512 factory voices in ten banks, one a kind of sound: Bass, Leads, Brass, Keys, Plucks, Pads, FX, Arp, Psytrance,
Acid. They are built into the plugin and written out as bank files the first time it starts (a new issue of them
replaces a bank you have not changed); Save Preset As keeps your own sounds in the User bank. All of them are equally
loud: each was played as its kind is played and its VOLUME turned to where it is as loud as the others. The voices
called Synced take their steps from the DAW's clock. A preset keeps everything that makes the sound and
what is played - every control of the panel with VOLUME, FINE TUNE and TEMPO, the ARP tab whole with its ON and LATCH,
the sequences, the waves built from harmonics, the arpeggiator's memory and the wavetables its oscillators play - so a
bank or a preset file handed to someone plays the same. The factory
voices carry only their controls: trying them leaves your sequences, waves and arpeggio as they are. A voice chosen
from the sequencer (VOICE and a key) brings only its sound, so a chain changing voices plays on.

## Installing

Take the package for your system from the release and copy the plugin into the system's VST3 folder (on macOS the
Audio Unit into the Components folder as well); the standalone program runs from anywhere. The macOS build is not
signed: open it once with a right click - Open, or allow it in the system's security settings. Then let the DAW scan
for new plugins and load Oxide as an instrument. The package also holds the factory banks as files and the skin
OSCar_Studio: put its Skins folder into the Oxide folder of your Documents and choose the skin in the display's menu.
The package's INSTALL.txt says the same for each system.
