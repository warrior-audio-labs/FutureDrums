# Memory Writes - Future Drums

Persistent project memory for Future Drums.

## 2026-12-07 - Initial concept
- New module requested: Future Drums (Warrior Audio Labs), separate plugin.
- Inspired by Erica Synths Pico Drums 2 algorithms, but RackAccess-first and expanded for VCV.
- Design decisions:
  - 8 voices, one per algorithm slot by default.
  - Each voice has separate trigger input, V/Oct input, audio output.
  - Selected-voice editor (DigiDreamDrums-style).
  - Algorithm selectable per voice (so two voices can use the same algorithm).
  - Voices named/labeled by algorithm clearly.
  - Per-voice controls: Tune (Param 1), Param 2, Decay, Level.
  - Per-voice CV: V/Oct, Param 2 CV, Decay CV, plus 3 assignable CV inputs (destinations: Tune, Param 2, Decay, Level).
  - Saturation + Compressor section (like DigiDreamDrums), Master output level.
  - Mono mix output (post-master).
  - Voice output mode control: Pre-master (dry) or Post saturation and compressor.
- Project scaffold and design spec created.
- Implementation not started yet.

## 2026-12-07 - DSP deep-dive/tightening pass
- Fixed saturation bypass: when Saturation is 0, processing is clean (no unintended tanh coloration). Compressor also bypasses cleanly at 0.
- Fixed V/Oct handling: Tune is base pitch control; V/Oct input now acts as real 1V/oct pitch offset (scaled appropriately for tonal/noise-focused algorithms).
- Improved per-algorithm DSP (stable approximations): Pulse Drum (pulse + FM/pitch env), Fold Drum 1 (folded sine), Complex Pulse Drum (pulse modulated by sine), Complex Sine Drum (sine FM), Space Snare (tone + HP/band noise), Noise Crush (filtered noise + bitcrush), Fold Drum 2 (folded sine + attack noise, pitch env amount tied to decay), Slap (resonant noisy slap).
- Added per-algorithm envelope tuning (amp decay ranges; complex pulse/sine more fixed-feeling but still usable).
- Added simple DC blocker per voice.
- Cleaned mix/output logic: mix always post sat/comp then master; individual outputs follow selected output mode.
- Build verified clean after DSP pass.

## 2026-12-07 - Name correction
- Correct name is **Future Drums** (plural), not Future Drum.
- Updated plugin.json slug/name, code identifiers/model slug, SVG filename/text, docs, and rebuilt dist.
- New test build copied to `/Users/studiomac/Desktop/test builds/mac/vcv rack plugins/Future Drums/FutureDrums-mac-arm64.vcvplugin`.
- Old test build folder `/Users/studiomac/Desktop/test builds/mac/vcv rack plugins/Future Drum/` may still exist (not deleted).

## 2026-12-09 - Tab-order review fixes (status field, editor names, panel geometry)
- Added the tabbable read-only selected-voice status text field immediately after Selected voice and before Algorithm (top-right empty panel area), announcing e.g. `Voice 3 (Space Snare)` and updating on selection change. Fixed the previously unused `voiceLabel()` helper, which passed the voice index as the algorithm index; it now reads the voice's stored algorithm.
- Editor/master param names now carry context: `Selected voice algorithm/tune/param 2/decay/level`, `Selected voice assignable CV n destination/amount`, `Master saturation`, `Master compressor` (Master output level was already specific). `Selected voice` quantity now speaks `Voice N` (underlying 0-7 range unchanged). Tune/Param 2/Decay now announce percentages like Level.
- Panel geometry: voice rows tightened (y=140+i*28 -> 136+i*26) and the master row moved 372 -> 352 so controls and labels sit inside the 380px panel instead of clipping at its bottom edge; SVG master labels repositioned.
- Tab order otherwise unchanged (editor, assignables, per-voice blocks, master, mix last). Known latent note: input enum order is function-major while widget order is per-voice; delivered tab order follows widgets (verified assumption to re-confirm in any future RackAccess enumeration change). Compiles clean with Rack SDK. Not packaged/installed in this pass.
- Voice mute/solo with CV added 2026-12-10 at user request: appended editor switches Selected voice mute / Selected voice solo (stored per voice in VoiceState and patch JSON), plus a dedicated Voice 1-8 mute CV input per voice (gate at or above 1 V mutes momentarily). Audible rule: stored mute or mute-CV gate mutes; if any voice is soloed, only soloed voices sound (a muted-plus-soloed voice silences everything, FD16-style). Panel widened 360 -> 375px for the mute CV column (existing param/input IDs unchanged, old patches default unmuted/not soloed). Compiled clean and -Wall/-Wextra syntax clean. Not packaged/installed pending user go-ahead.
- Full sweep block 2026-12-10 (debug, stability/accessibility/reliability, cleanup, refinements, then package/install) at user direction: mute/solo/CV implementation re-verified (editor sync, JSON storage, combined solo logic); refinements applied — selected-voice status field now also speaks muted/soloed state, and the write-only dataLoaded member was removed. Packaged as plain-named FutureDrums-mac-arm64.vcvplugin and clean-installed, installed dylib SHA-256 120099f4b9897ebac8e3f11dff9645562a7d2a07c0487f29f516ee0d50b7bd75 verified identical to the packaged dist build.
- Polyphonic output amendment designed 2026-12-12 (companion to new Comp8 tape compressor module, owner decision): append POLY_OUTPUT (8 ch) mirroring discrete voice outputs exactly incl. global Pre/Post mode; jack placed per panel audit (bounds/overlap script check, SVG from final coords, grow panel minimally if needed); no DSP/JSON changes, old patches unchanged. Full amendment spec in this folder: Future_Drums_Poly_Output_Amendment.md. NOT built yet - builds after Comp8 in the same pass on owner go-ahead.
- Polyphonic output BUILT 2026-12-12 (companion to Comp8, per Future_Drums_Poly_Output_Amendment.md): appended POLY_OUTPUT (8ch) after MIX_OUTPUT, mirroring discrete voice outputs exactly incl global Pre/Post mode (same voiceOut written to poly channel i); jack at master row x5 (195mm-col) before Mix out creation (panel order preserved), SVG label added; no DSP/JSON changes, old patches unchanged. Compiles clean, packaged plain-named to test builds/Future Drums, clean-installed HASH-OK SHA-256 40f1f0d5457092be167a31e6bbd7ece91e11c8b33f8fd5b7a8b19fb0c11abf7c. Restart Rack; ear test: poly ch1-8 match discrete incl Pre/Post toggle, feed Comp8 poly in.
