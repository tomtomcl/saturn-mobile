SATURN MOBILE 0.1 — LANDSCAPE MULTITRACK EDITION
Target: iPhone 16 Pro, iOS 27.2.1 (also designed to scale for iPads).
SOURCE PROJECT / UNSIGNED DEVELOPER BUILD
The portable sequencer and DSP passed the tests described in TEST-REPORT.txt.
The UIKit/AVAudioEngine/CoreMIDI integration has not been built with Apple's
SDK or tested on a physical iPhone; this is not an installable IPA or TestFlight link.

WHAT'S HERE
- The exact Saturn 0.4.3 C++ synthesis engine and 111 desktop factory patches.
- Four independent, polyphonic synth tracks with per-track patch, volume,
  mute/solo and chord settings. Track 1 starts with Prism Poly, track 2 with
  Molten Bass, track 3 with Bedroom Poly and track 4 with Glass Bass.
- Landscape touch layout, two-octave piano, glissando/multitouch, eight chord
  modifiers, voicing, spread, inversion, lock, key and scale, three effects
  and live strum/slop/harp/arp. Note, Build and Octave modes.
- Engine pages expose all 130 existing normalized parameters, 16 spectral
  frames, 48 harmonics, noise, duration and six inharmonic partials.
  Touch/drag dials; LEARN explains the last touched parameter.
- Four-track MIDI sequence with 1/2/4-bar loops, 480 PPQ, optional 1/16
  onset quantisation, step editing, overdubbing, independent track clips,
  mute/solo, BPM and saved .saturnjam projects.
- Connected CoreMIDI MIDI 1 note input (wired or already connected sources).
- Share one self-contained ZIP with session, MIDI, patches and optional WAV
  stems and mix. Offline instrument, no server calls, no API key.

JAM
1. Tap T1..T4 to select the instrument. Tap preset name to browse 111 patches.
2. Play the keyboard with multiple fingers. In Build, each held key generates
   a chord. Tap one of the four chord qualities and combine the extensions
   to change held chords. Voice/spread/invert are stepped rotary controls.
3. REC starts playback and recording if stopped. Play a phrase. Tap REC to
   stop recording without interrupting loop playback, or STOP to stop both.
   Select another track and REC to add a layer. REC overdubs into the loop;
   there is no undo yet. Held notes are closed at recording stop.
4. SEQ shows four rows and a 16-step grid per bar. Tap a key to select a root,
   then tap an empty grid step on the desired track to add that track's chord
   or note. A filled step removes all notes whose onset belongs to that step.
   M/S mutes or solos. Choose length before adding any events; bars cannot
   change once a clip has notes. BPM changes when stopped. CLEAR TRACK is
   confirmed before deleting the selected clip. Quantisation affects new notes.
5. ENGINE contains all synth controls, with 14 pages. Drag volume button
   vertically for the selected track level. Spectral edit commits on release.
   FILES imports .saturn and .saturnjam. A session is saved when the app
   moves into the background. EXPORT saves and stops the sequence before
   sharing. To reopen an exported jam, unzip it and select Saturn-Jam.saturnjam.
6. Keep the app foreground for playing; background/route interruptions stop
   playback and save. USB-C connected MIDI keyboards can play the selected
   track; MIDI 1 note-on/off is all that's implemented in this first pass.

MAC / MASCHINE
Unzip the exported Saturn-Jam.zip using Finder. It includes:
  Saturn-Jam.saturnjam (reopen on phone)
  All-Tracks.mid (SMF Type 1, tempo plus four separate tracks)
  Track-1.mid through Track-4.mid (SMF Type 0)
  Track-1.saturn through Track-4.saturn (desktop-compatible sound files)
  With WAV export: Track-1.wav through Track-4.wav and Mix.wav.
WAV is 44.1 kHz stereo PCM16 with a two-second tail; stems include all tracks,
while Mix respects mute/solo. On the Mac, load the matching .saturn sound
into Saturn VST2 on each Maschine Sound. Set desktop chord mode to NORMAL
(or PRINT) and bypass chord/Bass expansion; MIDI files already contain the
expanded pitches. Import each matching .mid as a pattern, and set the
project's tempo. The desktop VST cannot open .saturnjam directly.
WAV bounces reproduce the sequenced notes with the final sound settings.
Live chord changes are recorded as pitch changes. Strum/harp/arp and realtime
knob automation are not yet recorded, so an improvised performance using
those effects may differ from its MIDI/WAV replay. Cross-boundary notes
repeat correctly in mobile playback; one-pass MIDI/WAV exports end those
notes at the loop boundary.

BUILD / INSTALLATION
START-HERE.txt describes the intended private, zero-cost build route using
the included GitHub Actions workflow and local AltStore Classic signing.
Neither native compile nor installation is verified until the cloud run
and real iPhone test are successful. No automatic workflow is triggered.
If you have access to a newer Mac, BUILD-SIMULATOR.command compiles an
unsigned simulator build using modern Xcode. TEST.command runs portable
C++ tests without Apple's SDK. The PNG previews are illustrative renders
of the actual layout coordinates and original assets, not native screenshots.

LIMITS OF THIS FIRST DEVELOPER BUILD
- No AUv3, iCloud sync, audio-track recording, automation capture, undo,
  piano roll or audio sample reconstruction/import yet. Sequencing is MIDI.
- Desktop independent bass layer is represented by separate mobile tracks.
- The loop recorder/step grid, mobile touch targets, audio latency, Bluetooth
  route handling, battery performance and CoreMIDI on iOS require device QA.
- Do not purchase an Apple developer membership until the unsigned native
  simulator build is confirmed to compile successfully.
