# Future Drums - Design Spec (v1)

## Overview
- **Plugin name:** Future Drums
- **Brand:** Warrior Audio Labs
- **Module:** Future Drums
- **Purpose:** Accessible 8-voice drum synthesizer for VCV Rack, inspired by Erica Synths Pico Drums 2 algorithms. RackAccess-first.

## Core concept
- 8 separate drum voices.
- Each voice has its own trigger input, V/Oct input, CV inputs, and audio output.
- Each voice can select any algorithm (so multiple voices can use the same algorithm).
- Voice selector/editor shows the selected voice and its current algorithm name clearly.
- DigiDreamDrums-style selected-voice editor (one voice edited at a time).

## Algorithms (selectable per voice)
1. Pulse Drum
2. Fold Drum 1
3. Complex Pulse Drum
4. Complex Sine Drum
5. Space Snare
6. Noise Crush
7. Fold Drum 2
8. Slap

(Algorithm parameter meanings follow Pico Drum 2-style behavior; labels should remain clear in RackAccess.)

## Per-voice controls (editor)
- Selected voice
- Algorithm
- Tune (Param 1)
- Param 2
- Decay
- Level
- Assignable CV slot 1 destination
- Assignable CV slot 1 amount
- Assignable CV slot 2 destination
- Assignable CV slot 2 amount
- Assignable CV slot 3 destination
- Assignable CV slot 3 amount

### Assignable CV destinations
- Tune
- Param 2
- Decay
- Level

## Per-voice inputs/outputs
For each voice (1-8):
- Trigger input
- V/Oct input
- Param 2 CV input
- Decay CV input
- Assignable CV 1 input
- Assignable CV 2 input
- Assignable CV 3 input
- Audio output

## Master / processing
- Saturation amount
- Compressor amount
- Master output level
- Voice output mode: Pre-master (dry) / Post saturation and compressor
- Mono mix output (post-master)

## RackAccess / accessibility requirements
- Standard VCV Rack params/inputs/outputs/menus only.
- Clear, specific names for every param/port/menu item.
- Contiguous functional groups in panel layout and RackAccess tab order.
- No mouse-only or hidden-gesture-only important actions.
- Selected-voice editor pattern (like DigiDreamDrums) for compact, accessible control.
- A read-only status text field sits immediately after `Selected voice` and before `Algorithm` in tab order, announcing the selected voice and its algorithm (for example `Voice 3 (Space Snare)`). Editor parameter names are prefixed with their context (Selected voice ...) so announcements identify the edited voice even when jumped to directly; the per-voice `Level` is distinguished from `Master output level`.
- Save/load all state in patch JSON; stable across machines.

## Suggested layout groups (contiguous)
1. Voice selection / voice editor (selected voice, algorithm, tune, param 2, decay, level)
2. Assignable CV controls (slot 1-3 destination/amount)
3. Voice 1 I/O block (trigger, V/Oct, Param2 CV, Decay CV, Assign CV1-3, output)
4. Voice 2 I/O block
5. Voice 3 I/O block
6. Voice 4 I/O block
7. Voice 5 I/O block
8. Voice 6 I/O block
9. Voice 7 I/O block
10. Voice 8 I/O block
11. Master/processing (saturation, compressor, master level, voice output mode)
12. Mix output

## Save/load
- Per-voice algorithm and all per-voice settings saved.
- Selected voice/editor state saved as needed.
- Master/processing settings saved.
- Use Rack params as source of truth where appropriate; JSON for full state backup (learned from DigiDreamDrums save/load fix).

## Open implementation notes
- Keep DSP simple/stable and CPU-safe for 8 voices.
- Default voice algorithms can map 1:1 to voices initially (Voice 1 Pulse Drum ... Voice 8 Slap) but remain selectable.
- Voice output mode applies to individual voice outputs; mix remains post-master.
