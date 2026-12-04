# ECHO GROOVE DNA

Native Windows-first VST3 instrument for Reason 14, built with C++17, JUCE and CMake. The existing Echo Groove Lab proof of concept is the predecessor, not a separate product.

## Routing

Use the existing loopMIDI port `EGL Notes` as the plugin's external MIDI output. In Reason assign it to External Control Bus A, then route channel 1 to chords, channel 2 to bass, and optionally channel 3 to a kick instrument. Use a silent, active instrument track for the plugin itself. Avoid routing its output back into its own MIDI input. `EGL Clock` is reserved for future fallback sync; host tempo/PPQ and transport are the primary clock.

## Status

Development source, not a released or verified Windows binary. The intended first milestone is a native VST3 build, host transport and stable external MIDI playback. Full glass UI, audio preview, persistent preference learning and direct Reason recording are separate validation milestones. Do not enable MIDI output until the receiving rack is configured.

The repository is private. Review the JUCE license applicable to your project before distributing binaries.
