# ArpeSynthVST Pro User Manual

ArpeSynthVST Pro 1.0.0 is a wavetable synthesizer with an arpeggiator, 5,000 factory presets and a VST3 and Standalone version.

![Main window](images/main_window.png)

## Using the controls

- Drag a knob or fader up or down to change it. Double-click it to restore its default value.
- Hover a knob to read its value under it.
- Press `Tab` to move between controls and use the arrow keys to change the focused one.
- Every control can be automated by the host in the VST3 version.
- The window can be resized from 75 % to 200 % with its corner. The size is saved with your project.

## Header

| Control | Action |
|---|---|
| Logo | Opens the About panel |
| Preset name | Shows the loaded preset, or `Init` |
| Previous, Next | Step through the presets of the current browser filter |
| Random | Loads a random preset inside the current browser filter, avoiding the last twenty |
| Favorite | Adds or removes the loaded preset from your favorites |
| Save | Opens the Save dialog |
| Volume | Master volume |
| Tempo | Standalone only: tempo used by the arpeggiator, synced LFOs and delay |
| Panic | Stops every sound |
| Meter | Output level. It turns magenta close to full scale |

## Synth page

### Oscillators A and B

| Control | Action |
|---|---|
| On | Enables the oscillator |
| Table | One of 32 wavetables |
| Warp | Off, FM (modulated by the other oscillator), Sync, Phase Distortion or Bend |
| Position | Position inside the wavetable |
| Warp Amt | Strength of the warp |
| Octave, Semi, Fine | Tuning |
| Level, Pan | Volume and stereo position |
| Unison | 1 to 16 stacked voices |
| Detune | Pitch spread of the unison voices |
| Spread | Stereo width of the unison voices |
| Blend | Balance between the centre and the side voices |
| Phase | Start phase |
| Random | Amount of random start phase |

### Sub

| Control | Action |
|---|---|
| On | Enables the sub oscillator |
| Shape | Sine, Triangle or Square |
| Octave | 0, 1 or 2 octaves below the note |
| Level | Volume |
| Direct | Sends the sub past the filters |

### Noise

| Control | Action |
|---|---|
| On | Enables the noise source |
| Type | White, Pink, Click (very short transient) or Burst |
| Level | Volume |
| Tone | Darker to the left, brighter to the right |

### Filters 1 and 2

| Control | Action |
|---|---|
| On | Enables the filter |
| Type | LP12, LP24, HP12, HP24, BP12, Notch, Comb+, Comb-, Formant |
| Cutoff | Corner frequency |
| Resonance | Emphasis at the corner frequency |
| Drive | Saturation |
| Key Track | How much the cutoff follows the note |
| Mix | Balance between dry and filtered signal |
| Routing | Serial or Parallel (shown in Filter 1) |

### Envelopes

`Amp` shapes the volume of every voice. `Env 2` and `Env 3` are free modulation sources.

| Control | Action |
|---|---|
| Attack, Decay, Release | Times up to 10 seconds |
| Sustain | Level held while the key is down |
| Curve | Bends the segments from logarithmic to exponential |

### Voice

| Control | Action |
|---|---|
| Mode | Poly, Mono or Legato |
| Voices | Maximum number of voices, up to 32 |
| Glide | Time to slide between two notes |
| Bend | Pitch wheel range in semitones |

## Mod page

![Mod page](images/modulation.png)

### LFO 1 to 4

| Control | Action |
|---|---|
| Preview | Draws the shape and the current value |
| Shape | Sine, Triangle, Saw Up, Saw Down, Square, Sample&Hold or Smooth Random |
| Mode | Free, Retrigger on each note, or One Shot |
| Sync | Locks the speed to the tempo |
| Division | Speed when Sync is on, from 8 bars to 1/64, straight, dotted or triplet |
| Rate | Speed in hertz when Sync is off |
| Phase | Start position |
| Delay | Fade-in time |

### Modulation Matrix

Sixteen slots. Each slot has a **source** (envelopes, LFOs, velocity, key track, mod wheel, aftertouch, pitch bend, macros or random), a **destination** and a bipolar **amount**.

### Macros

Four knobs that you can assign in the matrix. Factory presets use slots 13 to 16 for them.

## FX page

![FX page](images/effects.png)

The effects run in this order: distortion, chorus, delay, reverb. Each one has an `On` button.

| Effect | Controls |
|---|---|
| Distortion | Mode (Soft, Hard, Tube, Fold, Bit Crush), Drive, Tone, Mix |
| Chorus | Mode (Chorus, Dimension), Rate, Depth, Feedback, Width, Mix |
| Delay | Sync, Ping Pong, Division (when synced), Time ms (when not synced), Feedback, Low Cut, High Cut, Mix |
| Reverb | Size, Damping, Pre-delay, Width, Mix |

## Arp page

![Arp page](images/arpeggiator.png)

| Control | Action |
|---|---|
| On | Enables the arpeggiator |
| Latch | Keeps the pattern running after the keys are released |
| Mode | Up, Down, Up Down, As Played, Random or Chord |
| Division | Length of one step |
| Gate | Length of the notes inside a step |
| Octaves | 1 to 4 |
| Swing | Delays every second step |
| Steps | Pattern length, 1 to 16 |
| Tempo | Tempo of the Standalone version. In a DAW the project tempo is used |
| Step On | Plays or skips the step |
| Step fader | Velocity of the step |
| Step Tie | Extends the previous note |

## Browser page

![Browser page](images/browser.png)

| Control | Action |
|---|---|
| Categories | Bass, Lead, Pad, Pluck, Keys, Arp, FX, Atmosphere, Drum, or All |
| Search | Every word must match the name or a tag |
| Subcategory | Narrows the category |
| Favorites only | Shows your favorites |
| Minimum rating | Hides presets rated below the choice |
| Tag buttons | Keep presets that carry every selected tag |
| Preset list | Click a preset to load it. Click its star to toggle the favorite |
| Rating | 0 to 5 stars for the selected preset |
| Preview | Plays a short phrase suited to the category |
| Smart Random | Loads a random preset inside the current filter |
| Save | Opens the Save dialog |

## View page

![View page](images/wavetable_view.png)

Shows the wavetables of both oscillators, with the current position in amber, and a scope of the output. It needs OpenGL 3.2. Without it the page shows `Visual engine unavailable` and the synthesizer keeps working.

## Save dialog

Enter a name, a category, a subcategory and tags separated by commas. If a preset of yours already has this name, the dialog asks before replacing it. Factory presets are never modified.

Your files are in `Documents\ArpeSynthVST Pro`:

- `Presets\*.preset`: your presets
- `library.json`: favorites and ratings

Uninstalling the application keeps them.

## Keyboard and wheels

- Click the on-screen keyboard to play.
- Play with the computer keyboard: on a QWERTY layout, the row starting with `A` plays from C2.
- The left wheel bends the pitch and springs back. The right wheel is the modulation wheel.

## Standalone settings

Click **Options**, then **Audio/MIDI Settings**, to choose the audio device type (Windows Audio or DirectSound), the output device, the sample rate, the buffer size and the MIDI inputs. The choices are remembered.
