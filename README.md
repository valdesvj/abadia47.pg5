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

Copy it to the calculator's disk as `/ABADIA47/ABADIA.DSK` (USB disk mode), or pick it with **F1**, then **F2**
PLAY. ABADIA47 reads the graphics, screens, text and music from it at start-up. None of them are in this
repository. A saved game goes to `/ABADIA47/ABADIA.SAV`.

## Status

| step | what | state |
|---|---|---|
| 0.0.1 | the disk check: reads `abadia.dsk`, its CRC, puts the game's memory together, decodes the monks' phrases | ✅ |
| 0.1.0 | the whole engine in C: the abbey, Guillermo and Adso, the six monks and what they do each hour of the 7 days, path finding, doors, objects, the lamp, the mirror, the scoreboard and the phrases, the start and the end | ✅ written and tested on the PC; to be checked with the disk and on the DM42n ([docs/PORTING.md](docs/PORTING.md)) |
| | the screen in four greys, the keys | ✅ |
| | sound on the buzzer: the effects | ✅ |
| | the game's tunes on the buzzer | to do |
| | saving and loading a game (← pauses: F1 save, F2 load) | ✅ |
| | speed on the DM42n | to measure |

## Keys

**8** walk, **4** **6** turn, **2** or **5** Adso steps aside, **ENTER** leave an object (and skip the
manuscript), **7**+**9** together are Q R (the mirror), **1** / **3** answer Adso yes / no, **←** pause (save,
load, quit), **0** zoom (the room alone, the whole picture with the scoreboard, 1:1), **EXIT** leave.

## Build

```
make                      # build/ABADIA47.pg5
make test                 # the PC tests (the whole game loop too); with your disk: make test DSK=~/abadia.dsk
make shots DSK=~/abadia.dsk   # the PC simulator's screens, the game's too -> build/sim/run/*.png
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
