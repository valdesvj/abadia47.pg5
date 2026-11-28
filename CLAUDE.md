# ABADIA47: working rules

- Work on a new branch; Victor creates and merges the PRs. Never force-push or rewrite history.
- Commit author: "Victor Valdes" <valdesvj@users.noreply.github.com>.
- The same base as GB47, ZX47, HP47, Chess 47, NAV47 (dmcp/, tools/pg5tool.py, test/sim): keep them in step.
- Nothing of the game in the repo, ever: no abadia.dsk or any part of it, no graphics, no text of the game (the
  manuscripts, the phrases), no music. The program reads them from the player's disk at run time. Tests that need
  the disk take it from DSK= and print no game text.
- Licences: the engine (src/engine/, the C translation of VIGASOCO's Abadia driver) follows VIGASOCO's licence
  (LICENSE), with the credits in NOTICE; files written new say "MIT (LICENSE.MIT)" at the top. Never GPL.
- Translate the engine from VIGASOCO's C++ (VigasocoSDL's core/abadia), with the Amstrad's own drawing (mode 1 from
  the disk's graphics) worked out from the disassembly; the Java translation only to understand it.
- DMCP5: 8 KB of static RAM. Big buffers go on the heap (the game's memory 0x24000, the screen); check .bss.
- make test and make shots before committing; look at every screen. Speed is measured on the DM42n.
- Ask before anything that can't be undone. Pull requests only.
