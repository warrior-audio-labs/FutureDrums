# Future Drums

This is Future Drums, a digital drum machine plug-in for VCV rack. I always wanted access to a few forms of drum synthesis, this being inspired by one of them. When VCV rack became accessible, and after making DigiDream drums, I thought I'd try to make this as well. This is the result of that. This plugin is 100% compatible with the Rack Access accessibility solution and should be 100% usable by those blind users using screen readers. It was vibe-coded with AI, Opencode specifically. I am not a software developer and do not claim to be. If you are a user, then feel free to enjoy the plugin and report any issues or errors you may have. And if you are a developer, then feel free to make any contributions you feel that would improve this project and submit those contributions for review.

An accessible 8-voice drum synthesizer for VCV Rack, inspired by Erica Synths
Pico Drums 2 algorithms and built RackAccess-first around a selected-voice
editor (the DigiDream Drums pattern). Each voice can select any of eight
algorithms — Pulse Drum, Fold Drum 1, Complex Pulse Drum, Complex Sine Drum,
Space Snare, Noise Crush, Fold Drum 2, and Slap — with tune, a second
algorithm parameter, decay, and level, three assignable CV slots, a master
saturation/compressor stage, and individual, mono-mix, and polyphonic outputs.

## Using Future Drums with VoiceOver and RackAccess

**Focused voice editor:** **Selected voice** (1–8) chooses the voice being
edited. Per selected voice: **Selected voice algorithm** (spoken by name),
**Selected voice tune** (percent), **Selected voice param 2** (percent),
**Selected voice decay** (percent), **Selected voice level** (percent),
**Selected voice mute**, and **Selected voice solo**.

**Assignable CV (×3 per voice):** each slot has a destination (Tune, Param 2,
Decay, or Level) and an amount (−100% to +100%, spoken percent), fed by that
voice’s assignable CV 1–3 inputs.

**Master section:** **Master saturation** and **Master compressor**
(percent), **Master output level**, and **Voice output mode** (Pre-master
(dry) / Post saturation and compressor) choosing whether the voice outputs
tap before or after the master stage. The mono mix output always passes
through the master stage.

**Ports per voice (×8):** Trigger Input, V/Oct Input, Param 2 CV Input,
Decay CV Input, Assignable CV 1–3 Inputs, Mute CV Input, and Audio Output.
Shared outputs: **Mono mix output** and **Polyphonic output** (voices on
channels).

## Controls reference

| Control | Range | Default | Spoken value |
|---|---|---|---|
| Selected voice | 1–8 | 1 | voice number |
| Selected voice algorithm | 8 algorithms | Pulse Drum | algorithm name |
| Tune / Param 2 / Decay / Level | 0–100% | mid / mid / mid / 80% | percent |
| Assignable CV destination | Tune / Param 2 / Decay / Level | Tune / Param 2 / Decay | label |
| Assignable CV amount | −100% to +100% | 0% | signed percent |
| Master saturation / compressor | 0–100% | 0% | percent |
| Master output level | 0–200% display | 100% | percent |

## Ports

Per voice (×8): Trigger, V/Oct, Param 2 CV, Decay CV, Assignable CV 1–3,
Mute CV inputs; Audio Output. Shared: Mono Mix Output, Polyphonic Output.

## Building from source

Requirements: [VCV Rack](https://vcvrack.com/) 2.x and the
[Rack SDK](https://vcvrack.com/downloads/) for your platform, plus GNU Make and a
C++11 compiler. This plugin has no extra dependencies.

```
export RACK_DIR=/path/to/Rack-SDK
make            # build plugin.dylib / plugin.dll / plugin.so
make dist       # create dist/FutureDrums-<version>-<os>-<cpu>.vcvplugin
make install    # build and install into your Rack user plugins folder
```

On Windows, build inside MSYS2 (mingw64 shell) with the Windows Rack SDK.
GitHub Actions builds all four packages (macOS x64 and ARM64, Windows x64,
Linux x64) on every push; pushing a tag such as `v2.0.0` publishes them as a
GitHub Release (the tag must match the version in `plugin.json`).

Design notes live in `Future_Drum_Design_Spec.md` with its poly-output
amendment.

## Installation

Manual install: unzip the `.vcvplugin` package into Rack’s user plugins folder
(`Documents/Rack2/plugins-mac-arm64/` on macOS ARM64, `plugins-win-x64/` on
Windows, `plugins-lin-x64/` on Linux), then restart Rack. Or use `make install`
when building from source.

## Licence and origins

Future Drums is free software under the **GNU General Public License v3.0 or
later** (see the `LICENSE` file). Original implementation inspired by Pico
Drums 2-style algorithms; no third-party code or content is included.
