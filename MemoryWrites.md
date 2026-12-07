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
