# ECHO GROOVE DNA

Native Windows-first VST3 instrument for Reason 14, built with C++17, JUCE 8.0.6 and CMake. The previous Echo Groove Lab is the predecessor, not a second product. Version 0.4.1 is development source, not a released Windows binary.

## Build on Windows

Install Git, CMake >= 3.22 and Visual Studio 2022 Build Tools with Desktop development with C++. Run `powershell -NoProfile -File .\START-WINDOWS.ps1` in the repo. JUCE is fetched by CMake unless `-DJUCE_DIR=...` is supplied. The script configures x64 Release, builds, runs the tests and prints the VST3 bundle path. Copy the entire bundle into the system VST3 directory with administrator permission if required. Close Reason before installation.

## Reason 14 / loopMIDI

Keep loopMIDI running with existing `EGL Notes` port. In Reason Settings > Other Controls assign External Control Bus A to `EGL Notes`; map Advanced MIDI channels 1 (chords), 2 (bass) and optionally 3 (kick). Add the VST3 to an active instrument track, open Settings to select the port if necessary, then click GENERATE or PREVIEW on PLAY. Test MIDI while Reason is stopped. Start Reason transport. Avoid routing its output back into its own MIDI input or sharing channels with other generators. `EGL Clock` is reserved for later fallback sync. Host tempo, PPQ and transport are primary. Stop/disarm sends note-offs; use PANIC if necessary.

## Validation status

- Portable C++ engine: 432 key/style/progression/voicing configurations, deterministic generation, locks, note pairs, kick space and block/loop boundaries tested.
- Native JUCE interface: six workspaces; PLAY, BASS LAB, HARMONY, EVOLUTION, MY DNA, CONNECT. It uses a first-pass translucent neon design, not final concept fidelity.
- VST3 build/scan, external MIDI, actual host timing, plugin suspension and routing in Reason: not verified yet. Host playback must provide valid 4/4 PPQ and tempo. No internal audio preview; external synths produce the sound. MIDI bridge uses a worker thread, not a sample-accurate virtual driver.
- MIDI file export is implemented in source; export/drag-and-drop and direct Reason recording require host validation. Session history is not persistent; project state saves the current pattern. Preference training, MIDI import, independent per-chord lock and automatic clock fallback are not implemented.

## Core tests without JUCE

`cmake -S . -B build-core -DEGDNA_CORE_ONLY=ON && cmake --build build-core && ctest --test-dir build-core --output-on-failure`

Review the applicable JUCE license before distributing binaries. The repo is private; no credentials or personal recordings are required.

## v0.3.1 - Quick Start / Crystal Glass

QUICK START selects a different four-bar harmonic progression from 12 curated minor-key patterns, changes voicing and bass phrasing, and preserves key, genre, host tempo and locks. If chords are locked, the harmony is retained. It does not arm an external MIDI port automatically. The UI now renders layered glass materials and a dimensional DNA helix using JUCE graphics. Visual and host validation on Windows remains required.

## v0.3.2 - Chameleon Glass

All six native workspaces use a shared animated candy palette. Page navigation eases between local color themes. Quick Start, Generate, Evolve, Keep, mutations, editing and history restore temporarily tint the glass, helix, highlights and controls; successful MIDI export triggers Commit. The look returns to the page palette. Host phase drives a restrained beat-linked light pulse, not audio amplitude analysis. FX: CALM disables decorative motion and uses static page palettes, preserving transport/data/status displays. FX mode is editor-local for this release. The existing music engine and MIDI bridge are unchanged.

Portable Chameleon tests cover 96 page/action pairs, easing, return to page, valid colors, beat response and calm mode. The JUCE editor requires Windows compilation and visual verification in Reason; optical effects are simulated 2D rendering, not physical refraction.

## v0.3.3 - Automotive Candy Coat

The user-supplied automotive candy paint chart is the visual reference: silver, smoke, gold, yellow, copper, red, burgundy, magenta, violet, green, emerald, teal, sky blue, cobalt and sapphire. RGB values are visual approximations, not calibrated manufacturer specifications. All six workspaces and action palettes now use these richer tones. Clearcoat gradients, metallic shadow bands and restrained silver highlights add dimensionality while leaving the glass translucent. Text, note-lane colors, connection state, musical logic and MIDI routing stay unchanged. FX: CALM remains available. Native editor visuals require validation on Windows.

## v0.3.4 - Genre-aware harmony

GENRE is available on PLAY, BASS LAB and HARMONY: Tech House, Deep House and Melodic Techno. Each has 12 curated minor-key progression presets, distinct rhythmic phrasing and genre-aware Quick Start. Selecting a different genre applies suitable defaults without changing the selected tonic, host tempo or locks. Harmony uses a four-bar cyclic voice-leading optimizer with register and spacing costs, including the return to bar one. Chord symbols now include the appropriate seventh, triad, suspended, add9 and extended qualities. Bass uses a root-anchored repeated motif with occasional chord-tone movement rather than independent random pitch choices. Rhythm Lock retains onsets while remapping pitches by the actual bar; Bass Lock preserves exact notes and can conflict with a newly selected harmony until unlocked.

Existing state restores stored notes; regenerating applies the new genre-specific bank. Old preset indices are interpreted within the new banks. The VST3 identity, external MIDI bridge and candy UI are unchanged. Portable tests verify note content, note pairing, register, root anchors, relative voice-leading cost and genre-specific generation; they do not establish listening preference. Windows compilation and listening in Reason are required.

## v0.4.0 - Neon Studio Noir

PLAY is now a single creation surface: choose genre/key, press the central champagne-gold GENERATE button (genre-aware Quick Start), see actual chord/bass MIDI notes and optional kick with a host-position playhead, then drag the cyan MIDI tile to Reason. If kick output is off, a labelled reference kick grid is shown rather than fake MIDI events. A queued pattern is visibly marked and its playhead is withheld until it becomes active. Click the drag tile to save a Standard MIDI File instead. The export has named chord, bass and optional kick tracks, 4/4 metadata and explicit four-bar end-of-track markers. A drag starts a native OS file drag from a temporary MIDI file; host acceptance and placement on existing instrument tracks are not confirmed. Reason's File > Import MIDI File remains the fallback.

ADVANCED FX opens the eight original mutation actions, Energy, Movement and Evolve without crowding PLAY. SETTINGS is the former CONNECT workspace, including explicit MIDI arm, test and panic plus the FULL/CALM switch. No automatic MIDI arming or changed VST identity. Genre engine, locks, history, project state and loopMIDI routing are retained. Dark obsidian/navy, champagne gold and cyan define the hierarchy; the existing candy colors remain as restrained action reflections. Changa SemiBold, Inter and JetBrains Mono are used when locally installed, otherwise native font fallbacks are used. Glass depth is simulated by gradients/reflections; no physical refraction or system blur.

Portable tests cover 6,216 editor layout combinations and the normalized coordinates of 31,500 generated MIDI notes, alongside the existing core and chameleon tests. The native JUCE rendering, external drag/drop, MIDI metadata and live playback must be compiled and tested on Windows/Reason. The 30-second onboarding criterion still requires real-user validation.

## v0.4.1 - Reason Live Preview

- GENERATE explicitly enables the preview and opens the configured MIDI output; PREVIEW ON/OFF on PLAY enables or stops auditioning without navigating to Settings. Project restore remains disarmed to prevent double-triggering imported tracks.
- Route `EGL Notes` to Reason External Control Bus A, CH 1 chords and CH 2 bass (CH 3 optional kick). Start Reason transport; the plugin uses host BPM and PPQ in 4/4, not its own clock. New ideas switch on the next host bar, and starting/seeking/looping/reconnecting chases held notes and clears obsolete notes. External MIDI still depends on OS and host input latency.
- While auditioning, PLAY shows the active pattern even if a new groove is queued; drag/save exports that same active pattern. Turn preview off after dropping MIDI clips to avoid doubling. MIDI drag uses the host's existing file-import support.
- No internal sound engine. A receiving instrument, working virtual MIDI port and active host audio callbacks are required. Windows/Reason interoperability, end-to-end latency and drag/drop remain to be verified on the actual host.

## v0.5.0 - Neon Reactive Instrument

PLAY keeps the existing genre-aware GENERATE, host-synced audition and native MIDI drag workflow. The PDF's visual design is implemented natively: cached anodized grain and recessed OLED cavity, champagne-gold chord tubes, electric-cyan bass tubes, white held-note cores, velocity/energy-dependent strike glow, and a clipped radar trail. Movement changes the underlying generated notes, not an artificial animation. A compact gear opens the existing Settings workspace; Advanced FX remains separate.

A bounded atomic transport stamp lets the UI interpolate actual host position between audio callbacks, including wrap and seek. Interpolation is capped at 100 ms if callbacks stall; only the visual display is interpolated, never the MIDI scheduler. FULL targets 60 Hz for the live sequencer, alternating local repaint with the existing 30 Hz UI refresh. CALM keeps note/playhead information but suppresses decorative glow/trail at 15 Hz. The screen and grain are cached on the UI side; actual frame rate and audio CPU impact depend on the host.

Portable tests cover note-boundary lighting, interpolation, loop wrap, stale callbacks and calm mode alongside the existing engine/layout/sync tests. The glow describes scheduled MIDI notes, not measured synth audio. Windows JUCE compilation, actual visual performance, listening and Reason drag acceptance remain unverified. Native file drag is retained instead of Chromium DownloadURL.

## v0.5.1 - Instrument surface

The prior Neon Reactive release was still visually too close to a flat control panel in the actual Reason screenshot. PLAY now uses a left-to-right create/audition/export deck: compact genre and key controls, a raised circular gold GENERATE control with a separate knurled bezel and press state, a dedicated preview switch and MIDI drag tile on the right, and a larger full-width recessed sequencer. Chord cells and brighter coloured MIDI tubes are visible even while preview is off; white note cores and the radar remain tied to live transport. The separate workspaces remain accessible through a single menu; Settings stays behind the gear, Advanced FX and Keep are subordinate text actions. The initial window is 1040 x 650 with a visible 0.5.1 label.

No musical generation, transport scheduling or MIDI export logic was altered. Portable layout checks verify a square main control, a left-to-right sequence, non-overlap, and minimum score height. Native Windows rendering, user perception and real Reason playback/drop require local validation. This is an intentional geometry and control redesign, not just a palette update.

## v0.5.2 - Layer audition and octave controls

The PLAY footer now has independent CHORDS and BASS on/off controls and per-layer OCT -/+ controls, from -2 through +2 octaves. Both start enabled at the original register in new projects. Disabling either layer also suppresses optional kick output for a true solo audition; restoring both re-enables the configured kick. Disabled notes remain visible as dim guides. Layer and octave changes are non-destructive: they do not change the generated pattern, chord/bass locks, key or host transport. The mix is saved with project state, not individual history snapshots.

The audio callback applies the requested mix at a block boundary, releases tracked notes on affected channels only and chases held notes in the selected register. The scheduler and MIDI file export share the same channel/pitch mapping; out-of-range MIDI pitches are omitted consistently rather than clipped. Export contains only enabled, valid notes at their auditioned octaves; it refuses an empty mix. MIDI output remains disarmed on project restore. Changes to the live layer mix do not advance pending new grooves ahead of their scheduled bar.

The portable mix tests cover 43,200 configurations, 2,804,400 transformed events, octave range, note-on/off pairing, muted/kick behavior and selective mid-bar chase. The layout checks cover 6,216 sizes including the new controls. Native Windows compilation, real loopMIDI note release and audible audition/export in Reason still require host verification.
