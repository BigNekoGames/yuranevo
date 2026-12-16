# Local Agent Composer

Use the same [agent guide](docs/agent-guide.md) from any shell-capable coding agent. This repository has no agent SDK or provider-specific installation step.

- For Python tasks, see the [Python guide](docs/python.en.md). Use `Song` to build scores or `Engine` to access the full JSON protocol. The local `lac` executable is required.
- Start with `build/lac.exe help` on Windows or `build/lac help` on other platforms. Use `styles` and `compose` to turn a [brief](schema/brief.v1.schema.json) into a [score](schema/score.v1.schema.json). Use `sounds` for part fields, `catalog` for controls and `fit` for duration. Preserve the original brief or MIDI when editing.
- Keep source scores intact. Put new user work and rendered files in a fresh directory such as `out/take-01/`. Use `validate` before rendering and inspect the returned JSON.
- With the 0.3 engine, omit `progression` for automatic harmony. A short explicit list repeats. Check `composition.progression_repeats` and use the [structured example](docs/after-hours.json) for longer pieces. Change `arrangement` to compare backing with a fixed lead. Inspect `composition.ensemble` before selecting stems. Use `generator: "classic"` alone with the original v0.2 fields for reproduction.
- Edit the source score to change harmony. For a note-level revision, expand once with `arrange`, edit the score it emits, then compare the result by listening.
- For changes to the engine, keep the CLI usable offline. Build and run `python -B -m unittest discover -s tests -v`. Check [the signal path](docs/engine.md) and [provenance](docs/provenance.md) when adding a sound.
- Keep generated audio, binaries, credentials, machine-specific paths and private user material out of source control. Follow the [MIT License](LICENSE) when redistributing Yuranevo. A local render does not authorize publication of user material. Never treat validation or rendering as proof of originality or rights clearance. Flag unresolved input and output rights at handoff. See the [disclaimer](DISCLAIMER.md#english).
