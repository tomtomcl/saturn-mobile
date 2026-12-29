#pragma once
#include "saturn.hpp"
namespace saturn::learn {
struct Lesson {const char* group;const char* title;const char* explanation;const char* experiment;};
enum Control { Welcome, Voicing, Spread, Strum, Slop, Harp, ArpRate, ArpDirection, ArpOctave, Pattern, Gate, Accent, Key, Scale, Lock,
    Dim, Minor, Major, Suspended, Sixth, Flat7, Major7, Ninth, Frame, Harmonic, HarmonicLevel, LowNoise, MidNoise, HighNoise, Evolution, Ratio, PartialLevel, AllFrames,
    ChordPreset, BassPreset, OrbitalMenu, EngineSwitch, Keyboard, Sample, Audition, Original, Stop, SavePatch, LoadPatch, BPMPage, Connect, ChordMode, HarmonyMode, Init, MidiRecord, MidiSave, HostKeys, Section, Count };
inline Lesson control(Control i){
    static constexpr Lesson lessons[]={
      {"EXPLORE","Learn by doing","Hover over a control to discover what it changes. Its setting stays untouched.","Hold a note and turn a knob. Click LEARN to exit."},
      {"HARMONY","Voicing","Changes how chord notes are arranged, without changing the basic chord quality.","Try Close for smooth chords or Open for more space."},
      {"HARMONY","Spread","Moves chord tones into different octaves to widen or tighten the chord.","Open it up for spacious, wide-ranging piano chords."},
      {"PERFORMANCE","Strum","Offsets chord note starts, like brushing across guitar strings.","Raise it gently for more human chord attacks."},
      {"PERFORMANCE","Slop","Adds small, consistent note-dependent timing differences to chord attacks.","Try a little for a looser, less rigid feel."},
      {"PERFORMANCE","Harp","Staggers chord notes and tapers their velocity from one note to the next.","Raise it for cascading, plucked chord attacks."},
      {"PERFORMANCE","Arpeggiator rate","Gates held chord notes in sequence at the host tempo; off, 1/8 or 1/16.","Hold a chord, then switch to 1/16 for a quicker pulse."},
      {"PERFORMANCE","Arpeggiator direction","Chooses low-to-high or high-to-low playback order of held chord voices.","Switch from Up to Down while holding a chord."},
      {"PERFORMANCE","Arpeggiator octaves","Repeats the held-note arpeggio across one or two octaves.","Choose two octaves for a wider repeating figure."},
      {"PERFORMANCE","Step pattern","Turns on the repeating 16-step audio gate and accent pattern.","Hold a chord and switch off some gates for rhythm."},
      {"PERFORMANCE","Gate step","An enabled step lets the held-note rhythm sound; a disabled step mutes it.","Turn off alternating steps to create gaps."},
      {"PERFORMANCE","Accent step","Raises the level on an enabled gate step when the pattern is active.","Accent a few steps to create a rhythmic emphasis."},
      {"HARMONY","Key","Sets the tonal center used by chord and scale tools.","Choose the key of the song you are writing."},
      {"HARMONY","Scale","Chooses the collection of notes used by the scale and harmony tools.","Compare major and minor for different moods."},
      {"HARMONY","Key lock","Snaps chord tones to the selected scale when building chords.","Turn it on to keep experiments within the chosen key."},
      {"CHORD QUALITY","Diminished","Builds a chord with a minor third and flattened fifth.","Try it for tension before a resolution."},
      {"CHORD QUALITY","Minor","Builds a minor triad with a lowered third.","Compare with Major to hear the change in character."},
      {"CHORD QUALITY","Major","Builds a major triad with a major third and perfect fifth.","Add Maj7 or 9 for a softer, richer color."},
      {"CHORD QUALITY","Suspended","Replaces the third with a fourth for an unresolved sound.","Alternate with Major to hear the suspension resolve."},
      {"CHORD COLOR","Sixth","Adds a major sixth above the chord root.","Try it on a major chord for a warm vintage sound."},
      {"CHORD COLOR","Flat seventh","Adds a minor seventh above the root.","Try it on a major triad for a dominant seventh."},
      {"CHORD COLOR","Major seventh","Adds a major seventh above the root.","Try Major plus Maj7 for mellow, dreamy harmony."},
      {"CHORD COLOR","Ninth","Adds the ninth, a note above the octave.","Combine with Maj7 for lush extended harmony."},
      {"SPECTRAL MODEL","Frame","Selects one of 16 snapshots of the evolving spectral sound; selection alone does not change audio.","Choose a later frame and edit a harmonic to change how a held note evolves."},
      {"SPECTRAL MODEL","Harmonic","Selects one of 48 whole-number multiples of the note pitch; selection alone does not change audio.","Select harmonic 2, then turn Level to hear the octave component."},
      {"SPECTRAL MODEL","Harmonic level","Sets the loudness of the selected harmonic in the chosen frame.","Raise higher harmonics for brightness. Keep Model level above zero."},
      {"SPECTRAL MODEL","Low noise","Adds low-frequency noise to the chosen spectral frame.","Raise it a little for a breathy rumble. Needs Model and Texture above zero."},
      {"SPECTRAL MODEL","Mid noise","Adds mid-frequency noise to the chosen spectral frame.","Try a little for a grainier tone. Needs Model and Texture above zero."},
      {"SPECTRAL MODEL","High noise","Adds high-frequency noise to the chosen spectral frame.","Try a small amount for airy hiss. Needs Model and Texture above zero."},
      {"SPECTRAL MODEL","Evolution","Sets the total time over which the 16 spectral frames unfold.","Lengthen it for slowly shifting pads; Motion also changes the speed."},
      {"SPECTRAL MODEL","Partial ratio","Sets an extra oscillator's frequency relative to the played note across every frame.","Set Ratio near 2, then raise its Level; noninteger ratios give bell-like tones."},
      {"SPECTRAL MODEL","Partial level","Sets this extra oscillator's amplitude in the chosen spectral frame.","Raise it gently with Ratio above zero and Model level above zero."},
      {"SPECTRAL MODEL","Edit scope","One Frame changes the selected snapshot; All Frames applies changes across the model. Ratios and Evolution are always global.","Use All Frames for a consistent tone, One Frame for evolving sounds."},
      {"SOUNDS","Chord sound","Selects the patch used for the main instrument.","Use the arrows to explore patches; click the display to browse."},
      {"SOUNDS","Bass sound","Selects the independent low-end sound used in live chord modes.","Click the bass display to switch it on or off after selecting a patch."},
      {"DISPLAY","Orbit and chord menu","Shows the current chord and live note activity; click to access playing modes.","Try Build for instant chords or Print for expanded MIDI notes."},
      {"NAVIGATION","Play / Engine","Switches between the performance surface and detailed sound editor.","Explore the Engine view, then return to Play."},
      {"PLAY","Keyboard","Plays notes or chords according to the selected playing mode.","Use the computer keys or a MIDI controller."},
      {"SAMPLE","Reconstruct sample","Analyzes a user-provided sound into an independent playable spectral patch.","Load a single note or a short sound to explore its tone."},
      {"SAMPLE","Audition patch","Hold to listen to the reconstructed sound at its estimated root.","Compare against Original if a reference is loaded."},
      {"SAMPLE","Original","Auditions the loaded reference audio, when available.","Compare it with the synthesized patch."},
      {"SAMPLE","Stop","Stops held notes and sample audition.","Use it to clear stuck notes or stop a reference."},
      {"PATCH","Save patch","Saves the current sound as a Saturn patch.","Save a new version before experimenting."},
      {"PATCH","Load patch","Opens the preset browser or loads a saved sound.","Browse original factory sounds or your own patches."},
      {"OSCILLATORS","BPM link","Opens per-oscillator rhythmic amplitude controls.","Set a pulse depth above zero to hear tempo-linked movement."},
      {"MODULATION","Connect to","Creates a route from this LFO to a sound parameter.","Choose filter cutoff with the filter enabled, or amplitude."},
      {"HARMONY","Chord mode","Chooses how incoming notes are interpreted or expanded into chords.","Try Build for live chord modifiers, Print for expanded MIDI."},
      {"HARMONY","Harmony","Opens the chord progression sketching tools.","Choose a key and audition available chords."},
      {"PATCH","Initialize patch","Resets the current sound after a second confirmation click.","Save your patch first."},
      {"MIDI","Record MIDI","Records editor note gestures to a local MIDI take.","Play a phrase, stop recording, then choose Save MIDI."},
      {"MIDI","Save MIDI","Exports the completed editor MIDI take for import into your DAW.","Import the file into a Maschine pattern."},
      {"MIDI","Host keys","Routes editor keyboard gestures through Saturn Keys to the host.","Enable Saturn Keys MIDI input and arm Maschine recording."},
      {"NAVIGATION","Editor section","Opens a section of the deeper sound editor.","Explore its controls with Learn enabled."}
    };
    static_assert(sizeof(lessons)/sizeof(*lessons)==Count,"All lessons present");
    return lessons[i>=0&&i<Count?i:Welcome];
}
inline Lesson param(int i){
    // Every host parameter gets a parameter-specific lesson, including all repeated layers.
    if(i>=Env3A&&i<=Env4R){static constexpr Lesson e[]={
        {"MOD ENVELOPE","Envelope attack","Sets how quickly the modulation envelope rises when a note starts.","Connect this envelope to a destination in MOD, then lengthen the attack."},
        {"MOD ENVELOPE","Envelope decay","Sets how long modulation takes to fall from its peak to sustain.","Connect a destination in MOD and try a short decay for a pluck."},
        {"MOD ENVELOPE","Envelope sustain","Sets the held-note modulation level after decay.","Connect a destination in MOD and compare low and high sustain."},
        {"MOD ENVELOPE","Envelope release","Sets how slowly modulation fades when a note is released.","Connect a destination in MOD; raise this for a gentler tail."}};
        return e[(i-Env3A)%4];}
    if(i>=Lfo2Rate&&i<=Lfo4Depth){static constexpr Lesson l[]={
        {"MODULATION","LFO rate","Sets how quickly the repeating movement cycles, in Hz or beat divisions.","Connect a destination in MOD; compare slow sweeps and quick pulses."},
        {"MODULATION","LFO waveform","Chooses the shape of the repeating modulation curve.","Connect a destination; compare sine and pulse."},
        {"MODULATION","LFO clock","Switches between free-running frequency and host-tempo beat divisions.","Use BPM for tempo-locked modulation."},
        {"MODULATION","LFO strength","Scales the LFO movement sent through its matrix routes.","Connect a destination, then raise strength to hear more movement."}};
        return l[(i-Lfo2Rate)%4];}
    if(i>=Mod1Source&&i<=Mod8Amount){static constexpr Lesson m[]={
        {"MODULATION","Source","Chooses the envelope, LFO or performance input that creates movement.","Pick an LFO to create repeating movement."},
        {"MODULATION","Destination","Chooses the sound parameter the modulation moves.","Try cutoff with an active filter, or volume."},
        {"MODULATION","Route depth","Controls the size and direction of the modulation. Center means zero.","Drag positive for more movement; negative reverses the direction."}};
        return m[(i-Mod1Source)%3];}
    if(i>=PulseWidthA&&i<=PulseWidthD)return {"ANALOG","Pulse width","Changes the duty cycle of a square-wave oscillator in Analog mode.","Set its wave to Square, then move away from 50% for a nasal tone."};
    if(i>=OscABeat&&i<BeatParamCount){static constexpr Lesson b[]={
        {"OSC PULSE","Beat division","Sets the tempo-linked cycle length for this oscillator's amplitude pulse.","Enable BPM sync and raise Pulse Depth, then compare divisions."},
        {"OSC PULSE","Pulse depth","Sets the amount of rhythmic amplitude movement on this oscillator.","Raise it for a pulsing sound; zero disables the pulse."},
        {"OSC PULSE","Pulse shape","Chooses the shape used to modulate oscillator amplitude.","Raise Pulse Depth and compare sine with pulse."}};return b[(i-OscABeat)%3];}
    if(i>=OscAClock&&i<ParamCount)return (i-OscAClock)%2==0?Lesson{"OSC PULSE","Clock","Switches this oscillator's pulse between host tempo and free rate.","Choose BPM for repeating rhythms in time with the song."}:Lesson{"OSC PULSE","Free rate","Sets the speed of this oscillator's amplitude pulse in Hz.","Choose Free clock and raise Pulse Depth to hear it."};
    if(i>=OscASemi&&i<=OscDSemi)return {"OSCILLATORS","Semitone","Transposes this oscillator by semitones relative to the played note.","Try +7 for a fifth above the main oscillator."};
    switch(i){
    case Gain:return {"SOUND SHAPING","Gain","Sets the main instrument's overall loudness before the effects.","Turn it down to leave headroom when layering voices."};
    case Attack:return {"AMPLITUDE ENVELOPE","Attack","Controls how long a note takes to reach full volume after you press a key.","Raise it for a slow, soft pad. Lower it for plucks."};
    case Decay:return {"AMPLITUDE ENVELOPE","Decay","Controls how quickly volume falls from its initial peak to Sustain.","Short decay with low Sustain gives a percussive pluck."};
    case Sustain:return {"AMPLITUDE ENVELOPE","Sustain","Sets the volume level reached after Decay while a key stays held.","Lower it for a fading piano-like sound."};
    case Release:return {"AMPLITUDE ENVELOPE","Release","Controls how long a note fades after you release the key.","Raise it for a longer, floating tail."};
    case Brightness:return {"SOUND SHAPING","Brightness","Sets the cutoff of the legacy tone filter; higher values retain more high frequencies.","Use Legacy filter mode and turn it down for a mellow tone."};
    case Texture:return {"SOUND SHAPING","Texture","Scales the noise bands in the reconstructed spectral model.","Raise it for grit or air when the model contains noise."};
    case Motion:return {"SOUND SHAPING","Motion","Changes how quickly the spectral model moves through its 16 frames.","Lower it to stretch a changing sound; raise it for faster evolution."};
    case Drift:return {"SOUND SHAPING","Drift","Adds small periodic pitch movement to the spectral model.","Increase slightly for a tape-like wavering tone, with Model audible."};
    case LfoRate:return {"MODULATION","LFO 1 rate","Sets the speed of the first repeating movement, in Hz or beat divisions.","Raise Direct Wobble or connect a matrix route, then change the rate."};
    case LfoDepth:return {"MODULATION","Direct wobble","Controls the amount of LFO 1 movement applied to the selected filter or amplitude target.","Raise it while holding a note for wobble or tremolo."};
    case LfoShape:return {"MODULATION","LFO 1 shape","Chooses the repeating curve used for wobble and matrix routes.","Try sine for smooth movement or pulse for sharper changes."};
    case LfoSync:return {"MODULATION","LFO clock","Changes LFO 1 between free rate and host-synced beat divisions.","Use BPM for rhythmic wobble."};
    case LfoTarget:return {"MODULATION","Wobble target","Chooses whether direct wobble changes filter, volume or both.","Choose Amp for tremolo or Filter for wah-like movement."};
    case SubLevel:return {"OSCILLATORS","Protected sub","Adds a clean sine wave one octave below each played note, bypassing the filters.","Raise it gently for deep bass without bright harmonics."};
    case OscALevel:case OscBLevel:case OscCLevel:case OscDLevel:return {"OSCILLATORS","Oscillator level","Controls this oscillator's contribution. In FM, B and D set modulator strength rather than direct audio level.","Blend layers in Analog mode or raise a carrier and modulator in FM."};
    case OscAWave:case OscBWave:case OscCWave:case OscDWave:return {"OSCILLATORS","Waveform","Chooses the oscillator's wave shape in Analog mode: sine, triangle, square or saw.","Try sine for a soft tone and saw for a brighter one."};
    case OscAOctave:case OscBOctave:case OscCOctave:case OscDOctave:return {"OSCILLATORS","Octave","Transposes this oscillator in whole octaves.","Try -1 for a lower layer, with its level raised."};
    case OscAFine:case OscBFine:case OscCFine:case OscDFine:return {"OSCILLATORS","Fine tuning","Offsets this oscillator's pitch slightly in cents.","Detune two audible oscillators by a few cents for a thicker tone."};
    case ModelLevel:return {"SPECTRAL MODEL","Spectral model","Controls how much reconstructed spectral sound is mixed in with the oscillators.","Turn it down for pure oscillator synthesis; raise it to hear Internals edits."};
    case FilterMode:return {"FILTER","Filter mode","Chooses the Legacy tone filter or a resonant low-pass, high-pass, band-pass or notch filter.","Choose LP12 for classic analogue subtractive synthesis."};
    case FilterCutoff:return {"FILTER","Cutoff","Sets the frequency at which the resonant filter shapes the sound.","Select LP12; turn down for warmth and up for brightness."};
    case FilterResonance:return {"FILTER","Resonance","Emphasizes frequencies near the resonant filter's cutoff.","Enable LP12 and raise gently for a pronounced sweep."};
    case FilterEnvAmount:return {"FILTER","Envelope amount","Controls how far and in which direction the filter envelope moves cutoff.","Enable a resonant filter; try positive amount and short decay for a pluck."};
    case FilterAttack:return {"FILTER ENVELOPE","Filter attack","Sets how quickly the filter envelope rises after a note starts.","Enable a resonant filter and nonzero Envelope Amount; raise for a slow sweep."};
    case FilterHold:return {"FILTER ENVELOPE","Filter hold","Sets how long the filter envelope holds its peak before Decay.","Enable a resonant filter and nonzero Envelope Amount; try a short Hold."};
    case FilterDecay:return {"FILTER ENVELOPE","Filter decay","Sets how quickly the filter envelope falls from its peak to sustain.","Enable a resonant filter and nonzero Envelope Amount; shorten for a snappy sweep."};
    case FilterSustain:return {"FILTER ENVELOPE","Filter sustain","Sets the filter envelope's level while a note remains held.","Enable a resonant filter and nonzero Envelope Amount; lower for a closing filter."};
    case FilterRelease:return {"FILTER ENVELOPE","Filter release","Sets how long the filter envelope fades after releasing a note.","Enable a resonant filter and nonzero Envelope Amount; use with a longer amp release."};
    case FilterKeyTrack:return {"FILTER","Key tracking","Raises resonant filter cutoff on higher notes and lowers it on lower notes.","Enable a resonant filter; raise for more consistent brightness across the keyboard."};
    case SynthMode:return {"ENGINE","Synthesis engine","Selects Analog oscillators, FM pairs, or electric-piano resonators.","Compare engines with audible oscillator levels and Model turned down."};
    case FmIndex:return {"FM ENGINE","FM index","Scales frequency modulation in FM mode. Higher index adds sidebands and brighter or metallic tones.","Select FM, raise A and B levels, then turn up Index."};
    case EPDecay:return {"E PIANO","Piano decay","Sets how long the modeled piano resonators ring in E Piano mode.","Select E Piano and lengthen for a sustaining tine sound."};
    case EPHardness:return {"E PIANO","Hammer hardness","Changes the strength of higher resonant modes in the modeled electric piano.","Select E Piano; raise for a brighter strike."};
    case EPPickup:return {"E PIANO","Pickup","Shapes the nonlinear pickup response of the modeled electric piano.","Experiment in E Piano mode for different tine character."};
    case AnalogDrift:return {"ANALOG","Analog drift","Adds independent pitch wandering to the Analog oscillators.","Try a little for a vintage analogue feel."};
    case AnalogDrive:return {"ANALOG","Pre-filter drive","Adds soft nonlinear shaping to the Analog oscillator mix before filtering.","In Analog mode, raise to round the tone before the filter."};
    case FxDrive:return {"EFFECTS","Drive","Adds nonlinear saturation to the mixed instrument output.","Raise gently for a rounded, fuzzy sound."};
    case ChorusMix:return {"EFFECTS","Chorus","Blends in modulated delayed copies of the sound.","Raise for a wider, shimmering vintage synth sound."};
    case ChorusRate:return {"EFFECTS","Chorus rate","Sets the speed of the chorus modulation.","Raise Chorus Mix first; use slow rates for gentle shimmer."};
    case ChorusDepth:return {"EFFECTS","Chorus depth","Sets how far chorus delay modulation moves.","Raise Chorus Mix first; increase Depth for more pronounced movement."};
    case DelayMix:return {"EFFECTS","Delay","Blends in repeated echoes of the sound.","Raise for space and rhythmic repeats."};
    case DelayTime:return {"EFFECTS","Delay time","Sets the spacing between echoes.","Raise Delay Mix first, then adjust the echo spacing."};
    case DelayFeedback:return {"EFFECTS","Delay feedback","Controls how much delayed sound returns to the delay line.","Raise Delay Mix first; higher feedback produces more repeats."};
    case ReverbMix:return {"EFFECTS","Reverb","Blends in a simulated reverberating space.","Raise for a distant, dreamy or spacious sound."};
    case ReverbDecay:return {"EFFECTS","Reverb decay","Controls how long the reverberation continues.","Raise Reverb Mix first; increase Decay for a long tail."};
    default:return control(Welcome);
    }
}
}
