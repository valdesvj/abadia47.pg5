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

Copy it to the calculator's disk as `/ABADIA47/ABADIA.DSK` (USB disk mode), or pick it with **F1**; or the game's
AMSDOS files `ABADIA0.BIN` ... `ABADIA8.BIN` in `/ABADIA47`. ABADIA47 reads the graphics, screens, text and music
from them at start-up. None of them are in this repository.

## Playing

**F5 PLAY**: the title, the manuscript (ENTER skips it), then the abbey.

| key | |
|---|---|
| 8 (or ▲) | walk |
| 4 / 6 | turn left / right |
| ENTER, R/S | button 1 (leave or pick up objects) |
| × | button 2 |
| + / − | yes / no (Adso asks) |
| ÷ | the original's Q+R (the mirror) |
| 0 | zoom: the room ×1.5, the whole picture ×1.2, 1:1 |
| EXIT or F1 | the menu |

The menu: continue, **save** and **load** (four slots, `/ABADIA47/SLOT1.SAV` ... `SLOT4.SAV`), sound (arpeggio,
melody, off), screen, speed (normal as the CPC, fast, as fast as it goes), quit. The settings are kept in
`/ABADIA47/ABADIA47.CFG`. A save is only good for the same version of ABADIA47.

## Status

| step | what | state |
|---|---|---|
| 0.0.1 | the disk check: reads `abadia.dsk`, its CRC, puts the game's memory together, decodes the monks' phrases | ✅ |
| | the engine in C (characters, path finding, screens, sprites, scoreboard, manuscripts) | ✅ in the simulator |
| | the screen in four greys, the keys | ✅ |
| | the music on the buzzer | ✅ in the simulator |
| | saving and loading a game, the menu, the settings | ✅ in the simulator |
| | a whole game on the DM42n | to test |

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
