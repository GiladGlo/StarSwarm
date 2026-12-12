# Graphics preview

This branch introduces a first visual modernization pass for the existing procedural renderer.

- Periodic, domain-warped nebulae with broad gas structures, dust lanes, subtle light volumes and an additional slow star layer.
- Cool fill lighting and stronger rim lighting on procedural ships and creatures. Highlight compression preserves emissive colours instead of clipping them to white.
- Pearl, graphite, teal and warm metal accents on the player fighter, plus longer ion exhaust wakes.
- Tight ambient silhouettes in place of offset drop shadows in space.
- Directional photon cores, velocity-aligned sparks and paired expanding shockwave fronts.
- Consistent dark panels and cyan accents for scores, the title roster, the status bar and the pause menu.
- Self-test screenshots read actual framebuffer dimensions, avoiding raylib 5.5's extra Windows DPI scaling during capture.

Gameplay rules, weapon hitboxes, enemy patterns and balance are unchanged. New per-frame visual effects do not consume gameplay random numbers. The existing content hash invalidates the generated asset cache automatically.

## Review

Build with the usual CMake instructions in `Code/README.md`. Desktop previews can use the existing self-test options:

```powershell
starswarm.exe --selftest 240 1
starswarm.exe --selftest 240 boss
starswarm.exe --selftest 240 5
starswarm.exe --selftest 240 title
```

Set `SS_ESC=120` for a pause-menu capture. Set `STARSWARM_DATA_DIR` and `STARSWARM_CACHE_DIR` to a temporary directory to keep test saves and generated assets separate from regular play.

Windows validation: Release build with MSVC 19.50 / raylib 5.5; screenshot checks for wave, boss, meteor field, title and pause states. Two seeded bot games (7 and 8) completed normally, reaching stages 48 and 51, with no waves stuck beyond the bot's 10-second tail threshold. Final regular Release captures also cover wave, boss and title states after the silhouette change. Android has not been built or visually verified in this pass.
