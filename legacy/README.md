# ECHO GROOVE DNA / Echo Groove Lab v0.2

First runnable build. It extends the original Echo Groove Lab v0.1 HTML prototype, included unmodified as `legacy-lab-v0.1.html`. The existing voicing, rhythm and MIDI primitives are reused in `engine.js`; the UI and bass engine are new. All new UI text is English. No cloud service or subscription required.

## Quick start
1. Open `Echo-Groove-DNA-v0.2.html` in Chrome or Edge. Press PLAY to use the built-in Web Audio preview.
2. Try BOUNCE, SOUL, SPACE, DARKER or other mutation pads. The next variant is queued to a bar boundary during playback. KEEP saves a local snapshot; COMMIT exports the active groove as a Type 1 MIDI file with separate CHORDS and BASS tracks (optional KICK).
3. Navigate among PLAY, BASS LAB, HARMONY, EVOLUTION, MY DNA, CONNECT. The player keeps running across views. In EVOLUTION, set A and B and explicitly prefer one; MY DNA records choices, not a trained model.

## Reason 14 / Windows
- Extract the ZIP. Run START-WINDOWS.cmd (requires Python, uses a local-only HTTP server on port 8765), then use Chrome/Edge at http://localhost:8765/ if the default browser differs.
- Start loopMIDI and create a virtual port such as `ECHO GROOVE DNA`.
- In CONNECT, enable Web MIDI, choose the output port, set channel 1 for chords and channel 2 for bass, and send a test note. In Reason configure MIDI routing/control surfaces or External Control Bus for each instrument. Exact Reason setup must be verified on the actual computer.
- Turn on Enable MIDI output. Local preview can be turned off. The optional kick uses channel 10 by default. Use distinct channels for separate instruments; avoid duplicate local/DAW sound.
- To commit reliably, import the exported MIDI file in Reason. Direct multitrack recording and Reason MIDI Clock input are not yet implemented. ALL NOTES OFF stops active MIDI notes in a routing emergency.
- Close the local-server window when finished. The local server binds only to 127.0.0.1.

## Current scope and limitations
- This is a standalone browser prototype, not VST3 or Rack Extension.
- Glass effect, animated DNA illustration, all six surfaces, functional mutation pads, bass generation, chord editing, locks, local synthesis, history, A/B preference logging, JSON profile/log export, profile-setting import, and optional live MIDI output are implemented. The waveform is a pattern illustration, not a measured audio signal.
- Existing preference logs from the legacy app are not migrated. This build uses separate v0.2 local storage keys, and does not change the original file. Profile export includes choices, but profile import currently restores settings only. MIDI file ingestion, trained preference ranking, editable piano roll, advanced harmony, actual audio analysis, and artist packs are future work.
- Playback scheduling, real audio quality, timing jitter and multiple MIDI channels need testing with Windows/Reason 14. Visual logo is a temporary DNA mark, not the official Echo Groove logo. Changa is used when installed locally; otherwise the system font is used. Glass is implemented with CSS transparency and blur, not physically accurate optical refraction.

## Developer
`index.html`, `style.css`, `engine.js`, `app.js` are the editable sources. The single-file HTML embeds those sources. `node test-engine.js` runs nine engine checks. The 324 generated combinations test event bounds and valid MIDI notes. Chromium smoke testing used an in-memory loaded document (local navigation in the development environment was blocked); checked six views, play, bar-queued mutation, keep and A/B with no page errors. MIDI file structure was verified in Node. No physical MIDI device or Reason was available.
