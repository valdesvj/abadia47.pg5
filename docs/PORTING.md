# ABADIA47: porting status and roadmap

The engine is a C translation of VIGASOCO's Abadia driver (Manuel Abadía), from VigasocoSDL's `core/abadia`
(the original Amstrad drawing recovered from the `// CPC` comments), into `src/engine/`. Each C file says which
VIGASOCO files it translates. Rules: see `CLAUDE.md` (nothing of the game in the repo; tables of the game are read
from the player's files by address).

## Done

| C module | VIGASOCO | what | tested |
|---|---|---|---|
| `src/dsk.c` | AbadiaDriver (loading) | ABADIA.DSK (EXTENDED and standard) or ABADIA0-8.BIN | make test, DM42n |
| `src/frases.c` | GestorFrases (tables) | the 56 phrases decoded from 0xbb00/0xb580/0x38e2 | make test, DM42n |
| `src/cpc.c`, `src/screen.c` | CPC6128, Paleta | the 320x200 ink picture; 4 greys; room x1.5 / x1.2 / 1:1 | sim |
| `engine/pergamino.c` | Pergamino | the manuscript, stroke by stroke, page turns | sim |
| `engine/generador.c` | GeneradorPantallas, Comandos | a room's blocks into the tile buffer, drawn | sim (121 rooms) |
| `engine/motor.c` | MotorGrafico, RejillaPantalla, TransformacionesCamara | room, camera, heights (floors at 0x2255/0x22e5/0x22ed) | sim |
| `engine/sprites.c` | Sprite, MezcladorSprites | sprites mixed with tiles by depth | sim |
| `engine/personaje.c` | Personaje, Guillermo | walking, slopes, turning | sim (F5 WALK) |
| `engine/juego.c` | Juego (part) | mirrored graphics, the walk loop | sim |
| `engine/musica.c` | the Amstrad's 0x0f96-0x1378 (disassembly) | the music and effects player, 300 Hz, 3 channels | PC (both tunes, 11 effects) |
| `src/sound.c` | (new) | the 3 channels on the buzzer: arpeggio / melody / off | DM42n (to do) |

## The game skeleton (runs in the sim)

`engine/juego.c` runs the whole frame in the game's order: time and hours (logica.c), the hour's events and the
spiral (acciones.c), the scoreboard with the day, the hour's name, objects, obsequium and the phrases (marcador.c),
the camera, objects picked up / left, doors, all 8 characters, the room and the sprites. Every table is read from
the player's files (characters 0x3036, places 0x3cab-0x3d14, rooms 0x05cd/0x067d/0x0685, doors 0x2fe4/0x3c67,
objects 0x3008, permissions 0x2dd9, scoreboard 0x1e328, font 0xb400, hours 0x4fbc).

State, from the sim with Victor's files:
- works: the start screen (Guillermo and Adso in the courtyard, the scoreboard), Guillermo walking
- Adso follows Guillermo (fixed: a step that goes through sets logica.hayMovimiento, as Personaje's
  actualizaAnimacion / actualizaSprite do; without it every IA step was undone)
- the six monks think and walk (engine/monjes_ia.c: Severino, Bernardo, Jorge, Berengario, Malaquias, the Abbot):
  in the sim on day 1 Malaquias and Berengario walk to their places, Severino along his route, the Abbot waits at
  the entrance. `ABADIA47_TRACE=1` (sim) prints every character's position, state and destination.
- still to do: the light in the library (SpriteLuz), the mirror (Logica: compruebaAbreEspejo, realizaReflejoEspejo,
  the Q+R keys), the camera following other monks (actualizaBonusYCamara), the bonus and the end percentage,
  Guillermo's death and falls (Guillermo.cpp's estado), the title and first manuscript before the game, the end,
  save / load, speed on the DM42n.

## To do, in this order (each step testable on the DM42n)

1. **Doors and objects**: `engine/entidades.c` (Puerta, Objeto). Done: read from the game's tables (0x2fe4 doors,
   0x3008 objects, 0x2dd9 permissions; Victor's files match VIGASOCO's copies), drawn in the rooms, the opening and
   closing code with its sounds. Verified in the sim: Guillermo walks through door 3 (from
   `ABADIA47_POS=96,2a,2,0`, the corridor's floor). Left: picking up / leaving objects (they need Logica).
   Old notes:
   - Door sprite: CPC `despGfx = 0xaa49 + 0xc000 * despOrientacion[ori][7]`, 6 x 0x28.
   - Object sprites, 4 x 0x0c, CPC graphics: `0x88f0, 0x9fb0, 0x9f80, 0xa010, 0x9fe0, 0x9fe0, 0x9fe0, 0x88c0`.
   - Positions, ids, orientation: Logica::inicia (Logica.cpp ~1000-1100).
   - motor_cambio_pantalla must update doors and objects as MotorGrafico::actualizaPuertas/Objetos do.
2. **The monks' sprites**: SpriteMonje (face + habit, 174), SpriteLuz (the lamp in the dark library, 174).
3. **Characters with AI**: PersonajeConIA (440), Monje (83), then Adso (585), Malaquias (366), Abad (987),
   Berengario (315), Severino (181), Jorge (272), Bernardo (187). C "classes": a struct with function pointers for
   the virtual methods (run, piensa, ...), the Personaje as its first member.
4. **Path finding**: BuscadorRutas (1189). Needs the abbey's map of rooms and their exits (read from the game's data
   by address, as the floors).
5. **The game's logic**: Logica (1115, minus what's done), AccionesDia (351): the hours, the obsequium, Guillermo's
   death, the mirror, picking up and leaving objects, opening doors, the end.
6. **The scoreboard**: Marcador (622): the day and hour, obsequium bar, objects carried, and GestorFrases's scroll
   (the C++ version adapted in the first session is in git history; redo it in C on `frases.c`).
7. **The full game loop**: Juego::run's frame order (Juego.cpp ~1745-1900): logic, characters, doors, objects,
   screen change, drawing; the start (title, manuscript), the end (the last manuscript, `manuscrito_final`).
8. **Sound**: done (musica.c, sound.c). Left: the game's calls (doors 0x0da6/0x0daa, objects 0x508c/0x5090,
   bells 0x5f8f, mirror 0x3361, speech 0x3b73, the main loop's 0x41ab) as those parts are ported.
9. **Save / load** to the calculator's disk; the setup menu (music mode, zoom).
10. **Speed** on the DM42n: frame time 130 ms like Abbey; measure the mixer and the room build.

## Notes

- The final manuscript: the game copies ABADIA8's 0x2b28-0x403f to 0x8000 (0x38a7): the final tune at 0x8000, the
  text at 0x8330, the parchment's edges at 0x8ed8 (copied on to 0x788a). musica_tune(TUNE_FINAL) does the same,
  which overwrites the tiles: the game is loaded again after it.

- Static RAM is 8 KB: every table bigger than a few hundred bytes goes on the heap (`.bss` now 4.4 KB).
- The flipped graphics are written into the game's memory at +0xc000 (as the Amstrad); juego.c's list must grow
  with the monks and doors (already in it).
- Test with `make sim`, the player's files in `build/sim/run/simdisk/ABADIA47/`, and the sim's key script
  (`8 8 8 4 ...`, `SNAP:name`). Screenshots of the game stay out of the repo.

## The mirror (done)

The mirror room (0x72): Guillermo and Adso are reflected (two extra sprites). The original's Q+R is the
**÷** key: standing on one of the three steps in front of the mirror, the right one (the numeral from the
manuscript) opens it; a wrong one opens a trap and Guillermo falls. Checked in the sim with
`ABADIA47_POS=22,69,1a,2` and `DIV`: the trap opens, he falls, the game ends.

## The lamp's light (done)

In a dark room (the library) only a round patch around Adso is drawn, when he carries the lamp; without it the
room is black (VIGASOCO's SpriteLuz, the CPC's dark ink). Checked in the sim: `ABADIA47_LAMP=1
ABADIA47_POS=2a,7a,1a,0` (room 0x7e) shows the light; without `ABADIA47_LAMP` the screen is dark.

## PLAY (done)

F5 is now PLAY: the title (any key), the first manuscript (ENTER skips it) and the game, as the original.
When the game ends: failed, the percentage and ENTER plays again; solved, the final manuscript.

## The menu, saving and loading (done)

EXIT or F1 in the game opens the menu (src/menu.c): continue, save, load (4 slots), sound, screen, speed, quit;
the settings in /ABADIA47/ABADIA47.CFG. A save (engine/partida.c) is the engine's state as it is in memory plus the
few bytes of the game's memory the game changes (the room connections, the mirror); pointers are moved to where
their blocks are when it's loaded, so a save made in one run loads in another. Checked in the sim across two
runs. The frame is now timed from its start (120 ms, 80 ms, or no wait).

Still to do: a long play-through on the calculator, and the speed there.
