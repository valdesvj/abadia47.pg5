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

## To do, in this order (each step testable on the DM42n)

1. **Doors and objects**: `engine/entidades.c` (Puerta, Objeto). Done: read from the game's tables (0x2fe4 doors,
   0x3008 objects, 0x2dd9 permissions; Victor's files match VIGASOCO's copies), drawn in the rooms, the opening and
   closing code with its sounds. Left: verify a door opening in the sim (start Guillermo with
   `ABADIA47_POS=x,y,height,orientation` on the floor in front of door 3, 0x9e,0x28: find the floor height from the
   height grid first), and picking up / leaving objects (they need Logica).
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
