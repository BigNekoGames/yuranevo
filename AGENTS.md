# Yuranevo · composing with an agent

Use the same [agent guide](docs/agent-guide.md) from any shell-capable coding agent. This repository has no agent SDK or provider-specific installation step.

## Avoid accidental repeats

For requests for **distinct songs**, do not rely on a different seed, a temperature change or a new preset. Those controls explore takes of a brief. They can produce the same music, especially when the brief fixes the material. A random seed cannot guarantee originality.

1. Write a musical plan for each song before calling the engine. Give each an identifiable hook with its own interval shape, accents and rests. Choose a harmonic route and a contrasting section. Decide where the bass and drums enter and how the piece ends.
2. Compare the opening, chorus and cadence against other tracks in the set and available earlier scores with `compare`. Listen to the transitions. A transposed hook can still sound like the same tune. A low overall score can hide a repeated hook.
3. When overlap is unintended, rewrite notes, groove or harmony in the affected passage. Recheck it. Keep shared themes when requested. For a controlled seed or temperature demo, preserve all other inputs and label the results as takes of the same brief.
4. Save the numeric seed, actual brief, engine version and selected score. Record any manual edits. Never substitute a fresh random draw for a saved take.

## Working with Yuranevo

- For Python tasks, see the [Python guide](docs/python.en.md). Use `Song` to build scores or `Engine` to access the full JSON protocol. The local `lac` executable is required.
- Start with `build/lac.exe help` on Windows or `build/lac help` on other platforms. Use `styles` and `compose` to turn a [brief](schema/brief.v1.schema.json) into a [score](schema/score.v1.schema.json). Use `sounds` for part fields, `catalog` for controls and `fit` for duration. Preserve the original brief or MIDI when editing.
- Keep source scores intact. Put new user work and rendered files in a fresh directory such as `out/take-01/`. Use `validate` before rendering and inspect the returned JSON.
- Choose a workflow to match the request. For a quick unedited demo use `compose` or `candidates` and keep its notes intact. For a finished piece, write a hook, a contrasting section and a planned ending. Put exact pitches and rests into the score. Preserve a user-supplied melody. See [the writing workflow](docs/agent-guide.md#write-a-piece).
- Use numeric seeds for repeatable choices. Use `seed: "random"` for an exploratory take and save `composition.seed`. With `--vary temperature`, hold the seed and sweep the global temperature over 0–1. For distinct songs change the musical material, meter or phrasing, harmony, shape and instrumentation. Avoid reusing a stock brief with only the seed changed. A short explicit progression repeats. Omit it for automatic harmony or supply the intended full sequence. Check `composition.progression_repeats`.
- On v0.4 try `candidates` (2–12 takes) with `--vary melody`, `harmony`, `rhythm` or `arrangement` for one controlled change. Compare each score against earlier work with `compare` and listen. Keep the selected brief and score. Use `generator: "develop03"` for v0.3 or `"classic"` for v0.2 briefs.
- With v0.4.1, read `warnings`, `unique_scores` and `duplicate_groups` before presenting takes. Report repeated scores using the one-based take numbers. A similarity of 1 alone does not prove equality. For a temperature sweep, leave at least one relevant individual temperature unset. Preserve any controls the user fixed and explain conflicts.
- With v0.5 use [revise](docs/revision.en.md) on a copy to change only requested bars or parts. Keep a supplied melody locked. Check `revision.changed_parts`, `revision.frozen_parts` and `omitted_gestures` when present. Run `diagnose` and search only an explicitly supplied library. Preserve intentional repetitions and audition the boundaries.
- Edit the source score to change harmony. For a note-level revision, expand once with `arrange`, edit the score it emits, then compare the result by listening.
- For changes to the engine, keep the CLI usable offline. Build and run `python -B -m unittest discover -s tests -v`. Check [the signal path](docs/engine.md) and [provenance](docs/provenance.md) when adding a sound.
- Keep generated audio, binaries, credentials, machine-specific paths and private user material out of source control. Follow the [MIT License](LICENSE) when redistributing Yuranevo. A local render does not authorize publication of user material. Never treat validation or rendering as proof of originality or rights clearance. Flag unresolved input and output rights at handoff. See the [disclaimer](DISCLAIMER.md#english).
