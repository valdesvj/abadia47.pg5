# ABADIA47

A native port of **La Abadía del Crimen** (Opera Soft, 1987) for the SwissMicros **DM42n**, as a DMCP5 program
(`ABADIA47.pg5`). It's not an emulator. The game's engine is a C translation of Manuel Abadía's reverse engineering
of the Amstrad CPC version (VIGASOCO), running one game frame at a time on the calculator's STM32. The picture is
the game's 320×200 in four greys (dithered), and the music is the original tunes' melody on the buzzer.

**The game is not included.** You need your own copy of the Amstrad CPC disk image:

| | |
|---|---|
| file | `abadia.dsk` (EXTENDED CPC DSK) |
| size | 160,768 bytes |
| CRC-32 | `D37CF8E7` |

Copy it to the calculator's disk as `/ABADIA47/ABADIA.DSK` (USB disk mode), or pick it with **F1**. ABADIA47 reads
the graphics, screens, text and music from it at start-up. None of them are in this repository.

## Status

| step | what | state |
|---|---|---|
| 0.0.1 | the disk check: reads `abadia.dsk`, its CRC, puts the game's memory together, decodes the monks' phrases | ✅ |
| | the engine in C (characters, path finding, screens, sprites, scoreboard, manuscripts) | in progress |
| | the screen in four greys, the keys | |
| | the music on the buzzer | |
| | saving and loading a game | |

## Build

```
make                      # build/ABADIA47.pg5
make test                 # the PC tests; with your disk: make test DSK=~/abadia.dsk
make shots DSK=~/abadia.dsk   # the PC simulator's screens -> build/sim/run/*.png
```

It needs `arm-none-eabi-gcc` (newlib), and Python 3 for `tools/pg5tool.py`. It's the same base as GB47, ZX47,
HP47, Chess 47 and NAV47.

## Licence

The engine is derived from VIGASOCO, so it follows **VIGASOCO's licence**: free, non-commercial, never shipped with
the game's data, credits to VIGASOCO and Manuel Abadía. The files written new for ABADIA47 are **MIT**. See
[LICENSE](LICENSE), [LICENSE.MIT](LICENSE.MIT) and [NOTICE](NOTICE) for the credits. ABADIA47 is free: it may not
be sold.

Written with the help of AI: see [AI_ASSISTANCE.md](AI_ASSISTANCE.md).

*In memory of Paco Menéndez.*
