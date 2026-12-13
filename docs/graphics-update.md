# Graphics preview

This branch modernizes the existing procedural renderer. The Windows review build always uses `StarSwarm-Graphics-Preview.exe`, with the playable copy in `D:\MyGames\StarSwarm\newrelase`; updates replace that file without numbered filenames.

- Periodic, domain-warped nebulae with broad gas structures, dust lanes, subtle light volumes and an additional slow star layer.
- Cool fill lighting and stronger rim lighting on procedural ships and creatures. Highlight compression preserves emissive colours instead of clipping them to white.
- Pearl, graphite, teal and warm metal accents on the player fighter, plus longer ion exhaust wakes.
- Tight ambient silhouettes in place of offset drop shadows in space.
- Directional photon cores, velocity-aligned sparks and paired expanding shockwave fronts.
- Consistent dark panels and cyan accents for scores, the title roster, the status bar and the pause menu.
- Self-test screenshots read actual framebuffer dimensions, avoiding raylib 5.5's extra Windows DPI scaling during capture.

Gameplay rules, weapon hitboxes, enemy patterns and balance are unchanged. New per-frame visual effects do not consume gameplay random numbers. The existing content hash invalidates the generated asset cache automatically.

## Player interceptor and Void Manta redesign

The fighter uses a layered interceptor design: swept armor blades, forward canards, integrated rail cannons, twin engine cowls, flush glass canopy and cyan structural lighting. Its nine bank poses replace the original five. Gun, exhaust and navigation effects align to the new model; gameplay hitboxes and movement remain unchanged.

The Void Manta now has chitin plates, gill lights, a split tail, a luminous eye, and continuous membranes that deform along a travelling wave. Its 16-frame animation is used consistently in gameplay, the roster and the animated title. Other creatures retain their original frame counts. The additional uncompressed texture pixels total about 3.6 MiB before mipmaps; asset-cache generation settings include the new frame counts.

Bank angles are now thread-local so concurrent startup workers cannot corrupt one another's generated textures. A procedural art tool checks concurrent bank generation against sequential output and checks the Manta's loop seam and wing deformation. All checks pass. Regular Windows Release builds and wave, title and boss screenshots pass, including a regenerated cache followed by cached launches.

Enable `STARSWARM_ART_PREVIEW=ON` when configuring CMake to build `fleet-preview`. Run `fleet-preview --verify` for the asset checks, or `fleet-preview fleet-study.png` to export a sheet of the actual game models.

The remaining adult creatures now share the more structured material treatment: mineral spines and a raised eye socket on the Nova Urchin, radial canals in the Jelly's bell, obsidian cheek plates and travelling plasma filaments on the Comet Imp, raised basalt brows on the Asteroid Brute, and a segmented orbital crown on the Cosmic Leviathan. Their existing texture sizes, frame counts and gameplay rules are retained. The Brute's distinct shards now oscillate back to their own starting poses instead of jumping between mismatched shards at the animation seam. The Imp canonicalizes its phase to avoid floating-point differences in tentacle segment selection at the seam.

`fleet-preview --verify` also checks loop endpoints, motion and visible coverage for every other creature, including the damaged Jelly and Leviathan Spawn. `fleet-preview --creatures docs/creature-study.png` exports large and gameplay-size examples. Windows Release builds, all asset checks, and wave, title and boss captures pass with regenerated and subsequently reused asset caches.

![Creature materials and gameplay-size silhouettes](creature-study.png)

![Redesigned interceptor and animated Void Manta](fleet-study.png)

## Capital ships and mining

Capital ships use broader armor panels, stepped hull plates, recessed cooling slots, more restrained bridge glass and color-preserving reactor highlights. The organic Hive Mother has larger raised chitin scales. Ship outlines, weapon mount coordinates and reactor positions retain their existing geometry.

Tumbling meteors have object-space mineral layers, cooler fill and rim lighting, and compressed molten highlights. Crack shading uses defined ascending GLSL `smoothstep` edges on desktop and GLES. The static fallback has matching mineral coloring. Mining outposts use brushed service panels and reflected bands on solar cells and the command dome. Rocks use tight ambient silhouettes in place of offset shadows.

Boss collision masks now come from solid hull coverage before bloom. Previously the glow could slightly expand the collision area; this corrects those edge pixels and prevents lighting changes from affecting collisions. Comparing old and new solid geometry at the gameplay resolution of 512 pixels found zero changed collision pixels across all ten bosses. A regression check verifies that changing emission changes the image without changing the mask.

`fleet-preview --industrial docs/industrial-study.png` exports all ten capital ships, all seven GPU meteor variants at two orientations, and the mining overlay. `fleet-preview --verify-industrial` checks boss mask coverage and visible tumbling geometry in all 64 frames of each meteor atlas. Windows Release, asset checks, first/final boss captures and a meteor-field capture pass.

![Capital ships and mining materials](industrial-study.png)

## Combat effects

The nebula now draws at half its previous tint alpha, with lower ambient-light
volumes, slower vertical drift (2 logical pixels/second) and a gentle two-degree
rotation over a roughly four-minute cycle. A shared overscanned transform keeps
the playfield and tall-screen extensions aligned. Stars and combat effects keep
their existing brightness. Windows wave, meteor and title checks pass; a 600x1400
capture after 1,800 frames shows no exposed texture edges or band seams. Both
Android ABIs compile and the APK signature verifies; this background-only change
has not been separately exercised on an Android device/emulator.

Photon torpedoes have round white-hot cores, golden inner light and rotating red/yellow starburst flares. Their longer wakes use separated streaks that cool from yellow to red. Spread bolts retain their tapered wakes. Homing missiles and drone rounds have opaque metallic bodies, fins, green seekers and separate exhaust light. Ion rounds have luminous spherical cores, tilted orbital arcs and orbiting nodes. The pulse beam has two braided filaments and travelling energy packets; its focusing collar warms with the existing heat value. Muzzle flashes match the equipped weapon.

The player shield projects its honeycomb onto a hemisphere, compressing cells toward a thinner rim. Broken shields shed translucent triangular shards. Explosion clouds use soft overlapping lobes, flashes fade faster, sparks cool as they age, and opaque debris has highlighted edges. The additive light pass is explicitly restored after ion crackle so subsequent effects render consistently.

These changes affect drawing only: weapon rules, movement, collisions, particle generation and gameplay random calls are untouched. The Windows Release build passes without compiler warnings. Captures cover all five weapons at maximum level, shield break and pulse fire against a boss.

![Pulse fire and the curved shield](combat-preview.png)

Photon, Pulse and Ion effects gain richer layers with weapon level. Photon impacts use a brief expanding golden plasma corona. Pulse contact effects track the actual nearest target even when the maximum-level beam pierces through it. Ion impacts have an electric corona, and its existing chain-lightning paths gain short decorative forks. The forks do not select or damage additional targets. Tagged impact and trail particles reuse the existing particle counts, lifetimes and random calls. Photon streaks are deterministic draw layers clipped to the distance travelled since launch; existing plasma particles supply faint embers without filling their gaps. The photon silhouette has no missile casing, pointed nose or elongated bright core.

Windows Release builds without warnings. Captures cover levels 0 and 3 for all three weapons, real Photon/Ion impacts and a maximum-level beam hitting the final boss. Thirty-second fixed-step stress scenes with automatic boss aiming, maximum weapon level and four refreshed lighting sources recorded 95th-percentile frame times of 3.039 ms (Photon), 2.782 ms (Pulse) and 3.292 ms (Ion), on the Windows test PC at 960x1100. `SS_AIM_BOSS=1` affects only `--selftest` and keeps the player aligned with the boss for impact checks.

Both Android ABIs compile successfully. A Pixel 8 emulator smoke test covers the revised Photon effect, touch movement/fire and Back-to-pause without runtime or shader errors. The final non-debuggable APK passes signature verification and installs successfully. Physical-phone performance remains unverified.

The approved radiant-core revision combines red outer flares with yellow inner rays and seven fragmented wake streaks. Windows captures cover levels 0 and 3 and boss combat. The 200-frame wave/boss comparisons retain identical peak enemy, projectile and particle counts against the preceding build. The game's own Windows code and both Android ABIs compile without warnings; the APK passes signature verification. An isolated Pixel 8 emulator verifies touch movement/fire and the new photon effect without logged runtime errors. Physical-phone performance remains unverified. Earlier 30-second Photon timing results above describe the previous swirling design.

![Red and yellow photon torpedoes with fragmented wakes](photon-preview.png)

![Braided pulse beam and contact corona](pulse-preview.png)

![Ion orbital arcs and chain lightning](ion-preview.png)

## Interface

The title screen keeps its animated creature lettering and now has a continuously visible start prompt, quieter control hints and a separate personal-best label. Pause and stage-select menus use consistent inset buttons with a clear selection rail. The pause menu also shows the current stage and weapon. Boss health, meteor progress and shield recharge share a restrained segmented meter; stage introductions have translucent backplates.

Medal cards show subdued glyphs and padlocks for locked awards, with a distinct selection outline and separate name and description lines. Sector summaries have aligned values and row dividers. Victory and game-over screens use matching panels and persistent continue prompts after the existing input delay.

Windows Release builds without warnings. Screenshot review covers title, medals, sector summary, stage select, pause, victory, game over, boss HUD and meteor HUD. Additional captures cover a 1200x800 title, a 600x1200 boss HUD and an 800x600 pause menu. `--selftest` accepts `medals`, `summary`, `victory` and `gameover` in addition to the existing scenes; `SS_WIDTH` and `SS_HEIGHT` optionally override its window dimensions. These fixture states and overrides apply only to self-tests. Physical controller input remains unverified.

![Title and start prompt](ui-preview.png)

![Medal collection](medals-preview.png)

## Review

### Lighting and armor depth

The generated art now uses a key-light-matched shadow elevation, distance-softened shadows beneath raised parts, and ambient occlusion on reflected light as well as diffuse light. Gloss controls highlight width through roughness; metallic highlights inherit more hull color while rough surfaces retain a broader, softer response. These changes rebuild the existing art cache automatically and do not add runtime shadow maps or extra sprite textures.

Short-lived flash particles supply up to four local lights. Nearby flashes are grouped, weak candidates are discarded when the budget is full, and sprites outside every light's range skip the lighting shader. The shader adds a limited, directional color wash to nearby hulls while preserving their baked surface detail and alpha. It infers a convex surface from sprite UVs and follows rotation through derivatives; it is deliberately not a normal-map renderer. Fine geometry shadows remain baked. The HUD, projectiles, particle glows and menu panels retain their own colors. Shader failure falls back to the baked artwork.

`fleet-preview --verify-lighting` checks the four-light budget and grouping, then renders a near and far ship through the GPU shader. The warm light changes 25,253 nearby pixels with more red than blue gain; all distant pixels and every alpha value remain unchanged. All existing asset/animation checks pass, and the ten boss collision masks match the pre-lighting build byte for byte.

At 960x1100 on the same Windows PC, 1,800-frame uncapped tests with four continuously refreshed test lights measured 95th-percentile frame times of 0.659 ms for stage 52 and 2.804 ms for stage 60. The respective maxima were 0.919 ms and 3.149 ms. These stress lights are enabled only by `SS_LIGHT_STRESS=1` during `--selftest`; `SS_PROFILE=1` writes the timing report. The `lighting` self-test scene creates a reproducible blast beside the first capital ship, and `SS_NO_LIGHTS=1` disables the surface response for comparison.

Both Android ABIs compile successfully. The GLES lighting shader loads on the Pixel 8 emulator without shader or runtime errors; title, touch movement/fire and pause captures pass. The final non-debuggable APK passes signature verification and installs successfully. Physical-phone performance remains unverified.

![Explosion light beside a capital ship](lighting-preview.png)

### Motion and platform validation

Enemy heading and bank use exponential easing. A slight narrowing and turn lean suggest banking; species-specific body flex ranges from subtle mineral-shell movement to stronger Jelly bell contractions. Animation time is integrated with a smoothed activity rate, so entering a dive accelerates the existing wing/tentacle cycle without jumping frames. These presentation fields do not affect paths, damage, collisions or attack timing. Boss entrances add stronger exhaust and a fading induction wake without changing their trajectory or combat start time. The shared interface panels retain the requested removal of the bottom-left accent line.

Windows Release builds without warnings; a twelve-frame dive sequence and early/late arrival captures pass. Uncapped self-tests at 960x1100 with MSAA, a fixed seed, invulnerability and player firing disabled measured the following on this PC (NVIDIA RTX 4070 Ti SUPER). Each scene ran for 1,800 simulation frames; the first 30 frames and screenshot readback are excluded. These are local update/render/present wall times, not phone performance measurements.

| Scene | Mean | 95th percentile | Maximum | Peak enemies / shots / particles |
|---|---:|---:|---:|---:|
| Stage 52 crowded wave | 0.346 ms | 0.429 ms | 0.847 ms | 36 / 7 / 24 |
| Stage 60 final boss | 2.609 ms | 2.813 ms | 3.301 ms | 5 / 67 / 306 |

Set `SS_PROFILE=1` with `--selftest` to disable its frame limiter and write `frame-profile.csv` in the test working directory. Scene generation is seeded after asset loading, isolating the scenario from loader timing. Normal launches retain their existing frame pacing.

Android arm64-v8a and x86_64 Release libraries compile with NDK 30; raylib emits dependency deprecation warnings, while the game code compiles without warnings. The signed Preview APK contains both ABIs. A read-only Pixel 8 emulator verified initial asset generation, all seven meteor shaders under GLES, title layout, touch movement and hold-to-fire, Back-to-pause, background/resume, and a relaunch using the generated 37 MiB cache. No runtime or shader errors were found. The final non-debuggable APK also passes signature verification and installs successfully. Physical phones, ARM runtime performance, and physical controllers remain unverified.

![Capital ship arrival](arrival-preview.png)

![Android touch gameplay](android-preview.png)

Build with the usual CMake instructions in `Code/README.md`. Desktop previews can use the existing self-test options:

```powershell
starswarm.exe --selftest 240 1
starswarm.exe --selftest 240 boss
starswarm.exe --selftest 240 5
starswarm.exe --selftest 240 title
```

Set `SS_ESC=120` for a pause-menu capture. Set `STARSWARM_DATA_DIR` and `STARSWARM_CACHE_DIR` to a temporary directory to keep test saves and generated assets separate from regular play.

Windows validation: Release build with MSVC 19.50 / raylib 5.5; screenshot checks for wave, boss, meteor field, title and pause states. Two seeded bot games (7 and 8) completed normally, reaching stages 48 and 51, with no waves stuck beyond the bot's 10-second tail threshold. Final regular Release captures also cover wave, boss and title states after the silhouette change.
