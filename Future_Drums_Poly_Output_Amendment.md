# Future Drums — Polyphonic Output Amendment

Agreed with the owner 2026-12-12 as companion work to the new Comp8
tape compressor module (see `/Users/studiomac/Documents/open code projects/Comp8/Comp8_Design_Spec.md`).
Append-only change; existing patches and behaviour unchanged.

## Change

- Append one output ID at the end of the OutputId enum:
  `POLY_OUTPUT` — “Polyphonic output”, 8 channels fixed in the
  constructor (`outputChannels` 8 via setChannels at construction).
- Channel *n* (1–8) carries exactly the signal of discrete voice
  output *n*: the existing per-voice output computation (dry signal
  or processed, per the global Pre/Post mode) is also written to the
  poly channels in the same block, sample for sample.
- The existing global Pre/Post output mode applies to the poly
  output exactly as to the discrete outputs (owner decision:
  mirror semantics).

## Panel

- One additional PJ301MPort jack placed in the existing outputs area
  per the suite panel audit rules: creation order equals panel
  order, scripted bounds/duplicate/overlap check, SVG label
  (“Poly out”) generated from final coordinates and verified. If no
  clean space exists in the current outputs row, the panel grows by
  the minimum needed — never by squeezing or overlapping widgets.

## Compatibility

- Append-only OutputId: existing patch JSON, presets and saved
  patches load unchanged; the new jack is silent until patched.
- No DSP, JSON, or discrete-output changes.

## Acceptance (by ear)

1. Poly channels 1–8 match discrete voice outputs audibly per voice.
2. Toggling the global Pre/Post mode switches poly identically.
3. One poly cable from Future Drums into Comp8’s poly input, routed
   per part in Comp8’s menus, processes the expected voices.
4. Old patches load unchanged; full RackAccess tab walk includes
   the new jack at its panel position with a specific spoken name.
