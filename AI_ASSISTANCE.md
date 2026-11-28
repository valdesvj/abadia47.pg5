# AI Assistance Policy

## How this project uses AI

This project was **developed with the help of AI** — Claude (Anthropic), Gemini (Google), and Grok (xAI) — as a cooperation. AI assisted with brainstorming, code generation, and documentation, but I reviewed all output, validated results against reference implementations, and take full responsibility for the work and any mistakes.

## Responsible use

- ✅ **I checked the results** — The disk reader and the phrase decoder are checked with `make test` (a made-up disk, and my own copy of the game); the engine against VIGASOCO, screen by screen
- ✅ **I maintained domain expertise** — I guide the AI with the design decisions: the DM42n's screen, keys, memory and buzzer, and how the game should feel on the calculator
- ✅ **I take full responsibility** — The work is mine; any errors are mine to fix
- ✅ **I'm transparent** — This file documents how AI was used

## Testing & Validation

- The disk reader and the phrase decoder: `make test` (a made-up disk; and with my own copy, `make test DSK=...`)
- The engine: `make test` runs the doors and objects on an empty abbey, and the whole game loop for 30,000 frames
  with the address and undefined-behaviour sanitizers (with my copy, on the real abbey too), and a save and a load
- Every screen checked in the PC simulator (`make shots`) before a commit
- Tested on real DM42n hardware

## License

This does not change the licences (LICENSE, LICENSE.MIT). All code remains open-source and fully accessible.

---

*For more details, see `LICENSE` and the README.*
