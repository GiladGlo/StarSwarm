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

## Player interceptor and Void Manta redesign

The second pass replaces the fighter's geometry with a layered interceptor: swept armor blades, forward canards, integrated rail cannons, twin engine cowls, flush glass canopy and cyan structural lighting. Its nine bank poses replace the original five. Gun, exhaust and navigation effects align to the new model; gameplay hitboxes and movement remain unchanged.

The Void Manta now has chitin plates, gill lights, a split tail, a luminous eye, and continuous membranes that deform along a travelling wave. Its 16-frame animation is used consistently in gameplay, the roster and the animated title. Other creatures retain their original frame counts. The additional uncompressed texture pixels total about 3.6 MiB before mipmaps; asset-cache generation settings include the new frame counts.

Bank angles are now thread-local so concurrent startup workers cannot corrupt one another's generated textures. A procedural art tool checks concurrent bank generation against sequential output and checks the Manta's loop seam and wing deformation. All checks pass. Regular Windows Release builds and wave, title and boss screenshots pass, including a regenerated cache followed by cached launches. Android remains unverified.

Enable `STARSWARM_ART_PREVIEW=ON` when configuring CMake to build `fleet-preview`. Run `fleet-preview --verify` for the asset checks, or `fleet-preview fleet-study.png` to export a sheet of the actual game models.

![Redesigned interceptor and animated Void Manta](fleet-study.png)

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
