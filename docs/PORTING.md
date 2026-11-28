# ABADIA47: porting status and roadmap

The engine is a C translation of VIGASOCO's Abadia driver (Manuel Abadía), from VigasocoSDL's `core/abadia`
(the original Amstrad drawing recovered from the `// CPC` comments), into `src/engine/`. Each C file says which
VIGASOCO files it translates. Rules: see `CLAUDE.md` (nothing of the game in the repo; tables of the game are read
from the player's files by address).

C "classes": one `Personaje` struct for all 8 characters (each one's own fields in it), the virtual methods as
function pointers (`run`, `ejecutaMovimiento`, `avanzaAnimacionOMueve`, `piensa`); a `Sprite` has a `tipo`
(normal, monk, the lamp's light). The height grid is a `Rejilla` struct: the camera's and the path finder's.

## Done

| C module | VIGASOCO | what | tested |
|---|---|---|---|
| `src/dsk.c` | AbadiaDriver (loading) | ABADIA.DSK (EXTENDED and standard) or ABADIA0-8.BIN | make test, DM42n |
| `src/frases.c` | GestorFrases (tables) | the 56 phrases decoded from 0xbb00/0xb580/0x38e2 | make test, DM42n |
| `src/cpc.c`, `src/screen.c` | CPC6128, Paleta | the 320x200 ink picture; 4 greys; room x1.5 / x1.2 / 1:1 | sim |
| `engine/pergamino.c` | Pergamino | the manuscript, stroke by stroke, page turns | sim |
| `engine/generador.c` | GeneradorPantallas, Comandos | a room's blocks into the tile buffer, drawn | sim (121 rooms) |
| `engine/motor.c` | MotorGrafico, RejillaPantalla, TransformacionesCamara | room, camera, heights, the dark library | sim |
| `engine/sprites.c` | Sprite, SpriteMonje, SpriteLuz, MezcladorSprites | sprites by depth; monks (face + habit); the lamp's light | sim |
| `engine/personaje.c` | Personaje, PersonajeConIA, Monje, Guillermo | walking, slopes, turning; the movement commands (bits); dying | make test (gametest) |
| `engine/entidades.c` | Puerta, Objeto, Logica (doors, objects) | the 7 doors, the 8 objects, the keys | make test (enttest) |
| `engine/buscador.c` | BuscadorRutas, FijarOrientacion | paths room to room and in a room, written as commands | make test (gametest) |
| `engine/monjes.c` | Adso, Malaquias, Abad, Berengario, Severino, Jorge, Bernardo | what each one does, hour by hour, day by day | make test (gametest) |
| `engine/logica.c` | Logica, AccionesDia | days and hours, obsequium, lamp, book, mirror, bonuses, camera, the spiral | make test (gametest) |
| `engine/marcador.c` | Marcador, GestorFrases | the scoreboard (day, hour, obsequium, objects); the phrases scrolling | sim |
| `engine/juego.c` | Juego | title, first manuscript, the frame loop, the end, the last manuscript; save / load | make test, sim |
| `src/plat.c` | (the DM42n) | keys, buzzer effects, the pause menu, the saved game | sim |

`make test` runs `test/gametest.c` with the address and undefined-behaviour sanitizers: 30,000 frames of the whole
game with random keys on an empty abbey, stepping through every hour of the 7 days, then a save and a load; with
`DSK=` the same on the real abbey (60,000 frames), checking that the characters move, and printing (as addresses
only) where the game keeps the floors' room maps.

## To check with the game's disk

None of this has been seen with the real game yet (the disk is never in the repository or in the AI's workspace).
In this order, in the sim (`make shots DSK=~/abadia.dsk`, then `make sim` and play) and on the DM42n:

1. `make test DSK=...`: the game loop on the real abbey (no crash, characters moving), and the room maps' addresses.
2. The title, the first manuscript, the start: Guillermo and Adso at the entrance, the scoreboard (day I, NONA
   scrolling in, the obsequium bar, the glasses in the first slot).
3. The abbot comes to meet Guillermo and speaks (the phrase scrolls); Adso follows; the abbot's welcome walk.
4. The monks' faces and habits in the 4 camera turns (the habit table `despAnimTraje`, the faces at 0xb103-0xb35b).
5. The doors swinging on their hinges in the 4 camera turns; the objects' graphics (VIGASOCO isn't sure the
   index-to-object order is right: lamp 7, manuscript 3).
6. The hours: the spiral, night's palette, Adso's "do we sleep?" (S:N, keys 1 and 3), mass and meals.
7. The dark library with the lamp (Adso's light), the mirror (keys 7 and 9 together for Q R), the end.
8. Speed on the DM42n (step 10).

## Still to do

1. **The room maps from the disk.** VIGASOCO has the floors' room exits (`habitaciones`, 3 x 256 bytes) as a table
   in its code; `buscador.c` translates it as a table (VIGASOCO's licence). `make test DSK=...` looks for it in the
   game's memory and prints its address: if it's found, read it from there and remove the table.
2. **The end screen's words.** The screen with the percentage solved shows only the number for now: its words
   ("... por ciento de la investigación", "pulsa espacio ...") are game text, and their address in the game's
   memory isn't known yet (find the routine in the disassembly that prints them).
3. **Music** (step 8): the effects are short buzzer phrases written for ABADIA47 (`plat.c`). The game's tunes (the
   title, the end) need the music player and its data from the disassembly: the melody on the buzzer, with
   arpeggio. `plat_music` is there for it.
4. **Speed** (step 10) on the DM42n: frame time 130 ms like Abbey; measure the mixer, the room build and the path
   finder (8 characters a frame).
5. Check against the disassembly: `Logica::compruebaCogerObjetos` leaves the loop over the characters with `return`
   when one is still picking up or leaving an object (kept, in `coger_objetos`).

## Keys

8 walk, 4 6 turn, 2 5 (and the cursor down) Adso steps aside; ENTER (or R/S) leaves an object and skips the
manuscript; 7 and 9 together are Q and R (the mirror); 1 and 3 answer Adso (S, N); ← pauses (F1 save, F2 load,
F6 quit); 0 zooms; EXIT leaves. In the menu: F2 PLAY, and 5 walks Guillermo alone (the old test).

## Notes

- Static RAM is 8 KB: every table bigger than a few hundred bytes goes on the heap (`.bss` now 5.8 KB); the
  characters, the sprites, the path finder's grid and room maps are on the heap.
- The path finder's search stack and the saved game's buffer are the sprite mixer's buffer (8 KB), as in VIGASOCO.
- The flipped graphics are written into the game's memory at +0xc000 (as the Amstrad).
- The game changes its own memory (the mirror room, the Roman numeral in the word table): a new game puts the
  mirror back, and a loaded game puts both as they were saved.
- Left out from VIGASOCO, which marks them as its own: the cheat keys 1-7 (follow a monk), the information mode, the
  menus (languages, save slots), the VGA graphics.
- Test with `make sim`, the player's files in `build/sim/run/simdisk/ABADIA47/`, and the sim's key script
  (`8 8 8 4 ...`, `SNAP:name`). Screenshots of the game stay out of the repo.
