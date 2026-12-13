# StarSwarm working guide

This checkout contains the ongoing graphics work. Read `docs/development.md` for
the code map and validation workflow, then open only the files relevant to the task.
`Code/README.md` describes game rules and general platform builds;
`docs/graphics-update.md` records graphics decisions and measured results.

## Established preferences

- Continue the existing code. Release deliverables are always
  `StarSwarm.exe` and `StarSwarm.apk`, without graphics/preview suffixes.
- The local delivery folder is `D:\MyGames\StarSwarm\release`.
  The active checkout may be elsewhere; build this checkout before copying.
- Photons have round white-hot cores, rotating yellow/red starburst flares and
  longer fragmented wakes that fade from yellow to red. Keep them free of missile casings.
- Shared interface panels have no bottom-left accent line.
- Keep the nebula faint, with slow subtle swirl motion behind combat.
- For presentation tasks, preserve damage, collision shapes, timing, particle
  generation and gameplay RNG. Drawing must not consume gameplay random numbers.

## Working rules

- Preserve existing uncommitted work. Do not reset the checkout or regenerate art
  merely to tidy files. Generated build/cache/output directories are not source.
- Keep changes within the owning module. Add sources to `Code/CMakeLists.txt` so
  Windows, Android and bot builds share the same source list.
- Keep the game's own code warning-free. Validate the affected behavior using
  `Code/tools/check-preview.ps1`; inspect images for visible changes. A passing
  screenshot run confirms execution and output, not visual correctness by itself.
- Isolate test saves with `STARSWARM_DATA_DIR`. Do not overwrite normal player saves.
- Record meaningful implementation decisions and verification limits in docs.
  Update the code map when moving responsibilities between files.
- Do not commit, push, publish, or run the autopush tooling unless requested.
