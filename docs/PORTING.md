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
| `engine/entidades.c` | Puerta, Objeto, Personaje::puedeDejarObjeto, MotorGrafico::actualizaPuertas/Objetos, Logica (iniciaPuertas/Objetos, compruebaCogerDejarObjetos, compruebaAbrirCerrarPuertas) | the 7 doors (open near a character allowed through, swing, blocked by a character, the keys) and the 8 objects (picked up 2 ahead, left with button 1) | make test (enttest) |
| `engine/juego.c` | Juego (part) | mirrored graphics, the walk loop with doors and objects | sim |

## To check with the game's disk (step 1)

`make test` checks the doors' and objects' logic on an empty abbey; how they look needs the player's disk:
in the sim and on the DM42n (F5 WALK), the doors' sprites on their hinges in the 4 camera turns, the church door
(0x9e,0x28) opening as Guillermo comes and closing behind him, the abbot's door staying shut, and the objects'
graphics (the CPC addresses in `entidades.c`, `despObjetos`; VIGASOCO isn't sure the index-to-object order is right: lamp 7, manuscript 3).
Until Adso and the monks walk (steps 2-3), only Guillermo opens doors and picks up objects.

## To do, in this order (each step testable on the DM42n)

1. *(done: the doors and objects, above)*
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
8. **Sound**: the music player from the disassembly, on the buzzer with arpeggio (C64FX tricks); the effects.
9. **Save / load** to the calculator's disk; the setup menu (music mode, zoom).
10. **Speed** on the DM42n: frame time 130 ms like Abbey; measure the mixer and the room build.

## Notes

- Static RAM is 8 KB: every table bigger than a few hundred bytes goes on the heap (`.bss` now 4.9 KB, the doors
  and objects 0.6 of it).
- `Logica::compruebaCogerObjetos` leaves the loop over the characters with `return` when one is still picking up
  or leaving an object (kept, in `coger_objetos`): check it against the disassembly when the monks pick up objects.
- The scoreboard's objects (step 6) and the mirror's number from the glasses and the manuscript (step 5) are not
  done yet in `ent_coger_dejar`.
- Sounds: `plat_sound` takes VIGASOCO's effect numbers (`SND_*` in plat.h); silent until step 8.
- The flipped graphics are written into the game's memory at +0xc000 (as the Amstrad); juego.c's list must grow
  with the monks and doors (already in it).
- Test with `make sim`, the player's files in `build/sim/run/simdisk/ABADIA47/`, and the sim's key script
  (`8 8 8 4 ...`, `SNAP:name`). Screenshots of the game stay out of the repo.
