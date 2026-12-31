# MILXROOMS
## Rendering, performance and systems roadmap

This document captures the rendering and gameplay techniques proposed for the project. It is a technical direction and implementation backlog, not a claim that these systems are already implemented. Features should be integrated into the existing native C++ / OpenGL renderer, tested on the target hardware, and kept behind scalable quality settings where appropriate.

## Implemented in the current codebase

The following items have moved from proposal to code:

- Poolrooms water combines animated multi-scale surface normals, procedural flow noise, Fresnel reflection, basin depth tint, edge foam, caustics and player movement ripples.
- Direct fixture lighting uses a GGX microfacet BRDF with roughness and metalness response; existing material normal maps feed the lighting normal.
- Scene fog uses height-weighted extinction, animated low-frequency variation and analytical Henyey-Greenstein-style scattering around nearby fixtures. This is an inexpensive approximation, not ray-marched volumetrics.
- The neighborhood sky has a horizon haze layer and restrained moonlight halo.
- Conservative frustum culling runs separately for the flashlight shadow, planar reflection and main camera passes. Boxes use rotated bounds; cylinders and spheres use conservative bounding spheres.
- Static world boxes are GPU-instanced in the main scene, reflection and shadow passes. Dynamic objects retain their per-object draw path.
- Nearest-light selection uses a fixed-size buffer instead of allocating and sorting a vector every frame. Bloom extraction and blur are skipped when bloom is disabled.
- Creature AI backs away and attempts a flank detour when blocked. The self-test verifies that it can navigate around a short divider.
- Backrooms Level 0 now uses a deterministic connected 8×8 cell layout with guaranteed doorway connections, a wider central hub, procedural fixture variation, scattered environmental dressing and authored workstation, storage, damaged-ceiling and seating landmarks. The run seed is stored on the world for reproducibility.
- The self-test exits nonzero on rule failure and checks culling, game rules, maps, menu states, creature rigs and render output.

These changes are committed and the current Windows build plus the Linux/Xvfb self-test and screenshot pass have succeeded. Target-PC visual quality and performance still need hands-on review. The remaining sections are future work, not features claimed as complete.

## 1. Visual fidelity and atmosphere

### Environment and materials
- **Material extension:** the current scene shader uses GGX direct-light response with albedo, roughness, metallic and normal-map inputs. Future work is to calibrate per-material values and add a more complete image-based ambient response.
- **Normal mapping:** add fine surface relief to walls, floors, grout, water and damaged surfaces without requiring dense geometry.
- **Procedural noise:** use layered, scale-aware noise for dirt, stains, mold, wear and material breakup. Avoid obvious tiling and repeated patterns.
- **Ambient occlusion:** improve contact shading where walls meet floors, around props, in corners and beneath objects.
- **Image-based lighting (IBL):** use an environment representation to provide coherent ambient reflections and material response.
- **Soft shadows:** improve contact and penumbra quality while retaining a performance fallback.
- **Color grading and filmic tone mapping:** unify exposure, contrast and color response to reinforce the found-footage look.
- **Subsurface scattering:** optional treatment for suitable translucent materials, not a blanket effect.
- **Trim sheets / texture atlases:** reuse carefully authored surface details across architecture and props to reduce material changes and texture memory.

### Water and wet spaces
- The Poolrooms shader already has layered moving normals, Fresnel reflection, depth tint, broken edge foam and player-generated ripples. Further work is to improve depth reconstruction and refraction rather than duplicating those effects.
- Investigate Gerstner-style waves for larger water surfaces where appropriate. Preserve stable player and entity movement over the water.
- Use depth-based color absorption so deeper water obscures the floor naturally.
- Improve foam breakup with crest or edge masks and particles; avoid expensive simulation when a shader approximation is sufficient.
- Keep the existing Poolrooms water as the first priority. Ocean-scale waves, ship buoyancy and naval destruction are not core Milxrooms features.

### Lighting, sky and weather
- Investigate volumetric fog and ray-marched light shafts for selected scenes, with a cheaper fog / billboard fallback.
- Improve sky lighting and atmospheric scattering where outdoor views need it.
- Add rain and environmental GPU particles with bounded spawn counts and reusable particle storage.
- Explore lightning flashes and brief exposure response for storm scenes, only where the map design supports weather.
- Use baked or precomputed lighting for static fixtures and scenery when it gives a clear performance win; retain dynamic flashlight and monster lighting.
- Avoid treating every light as a fully dynamic light. Prioritize the lights that affect the player's immediate experience.

### Camera and presentation
- Build on the existing bodycam / found-footage camera profiles with restrained motion blur, exposure adaptation, autofocus behavior, lens artifacts and grain.
- Keep visual effects configurable and avoid effects that reduce readability or cause discomfort.
- Use reflections, shadows and particles to support atmosphere rather than layering effects without purpose.

## 2. Geometry, world building and animation

- **Procedural generation:** use deterministic seeds for repeatable layouts and variation. Generated spaces must remain navigable and avoid impossible or repetitive layouts.
- **Wave Function Collapse (WFC):** investigate constraint-based room / street layout generation for coherent neighborhoods and connected interiors.
- **Interior mapping:** consider shader-based room depth behind selected windows in the Neighborhood, as a low-cost alternative to modeling every interior.
- **Level of detail (LOD):** simplify distant props and architecture based on projected screen size.
- **Billboard impostors:** use for distant objects only when they remain visually convincing; never substitute close-up gameplay geometry.
- **Mesh quantization:** reduce vertex memory and bandwidth where precision permits.
- **Frustum culling:** the shadow, reflection and main camera passes already reject off-screen bounds.
- **Occlusion culling:** skip hidden objects when the query or hierarchy cost is lower than drawing them.
- **Draw-call batching / GPU instancing:** static world boxes are already instanced across scene, reflection and shadow passes. Extend batching to additional geometry only when profiling justifies it.
- **Object pooling:** reuse transient particles, decals and effects rather than allocating and freeing them continuously.
- **Procedural terrain / erosion:** potentially useful for future outdoor maps, but not a priority for the current indoor Backrooms and Poolrooms.
- **Cloth simulation:** optional for flags, hanging fabric or other authored props if they materially improve a scene.
- **Inverse kinematics (IK):** improve creature foot placement, hand contact and grab interactions.
- **Voronoi fracture:** optional destruction system for breakable props or set pieces. Destruction should be selective and budgeted.
- **GPU skinning / instancing:** continue using GPU-side animation and shared meshes where it reduces per-entity cost.

## 3. Performance and scalability

- Profile CPU and GPU time before optimizing. Track frame time, draw calls, visible objects, triangle counts, memory use and resolution scale.
- Add frustum culling, then evaluate occlusion culling against real scene costs.
- Batch compatible geometry and use instancing for repeated objects.
- Add distance-based LOD and impostors for genuinely distant scenery.
- Reduce vertex bandwidth with mesh quantization where it is visually safe.
- Use light baking / light maps for static lighting and keep dynamic lights selective.
- Pool short-lived particles and effects.
- Use texture atlases and trim sheets to reduce state changes and memory pressure.
- Preserve dynamic resolution and quality presets. Every expensive effect needs a lower-cost fallback.
- Avoid optimizing by simply lowering visual quality. The goal is stable frame pacing and consistent image quality at a range of hardware levels.

## 4. Audio

- Expand the current procedural audio system with synthesized environmental layers, spatial positioning, occlusion / muffling and distance-based attenuation.
- Use procedural engine / machinery tones only where they suit the environment; preserve distinctive location ambience and monster cues.
- Profile audio mixing and avoid unnecessary per-frame allocations.

## 5. Multiplayer concepts (optional future direction)

The current game is a single-player experience. These networking concepts are recorded as a possible future multiplayer architecture, not a commitment to add multiplayer before the core game is complete:

- **WebSocket or equivalent live transport:** maintain a connection between clients and a game session.
- **Authoritative server:** the server validates movement, interactions, damage and match state.
- **Client-side prediction:** make local movement responsive while awaiting server confirmation.
- **Interpolation:** smooth remote player movement between received snapshots.
- **Clock synchronization:** align simulation timestamps across clients.
- **Lag compensation:** validate time-sensitive actions against a bounded historical state.
- **Matchmaking:** place players into appropriate sessions.
- **Spectator mode:** allow eliminated players to observe the remaining session.
- **Server-side validation:** never trust a client to decide authoritative outcomes.

Networking should be considered only after the single-player game loop, AI, maps and performance are stable.

## 6. Priority order for MILXROOMS

1. **Core visual materials:** PBR response, normal detail, roughness variation, procedural wear and contact shading.
2. **Poolrooms water:** depth absorption, improved foam, reflection quality and stable wading behavior.
3. **Performance foundations:** profiling, frustum culling, batching / instancing, LOD and particle pooling.
4. **Atmosphere:** volumetric fog / light shafts, better sky response, selective particles and camera finishing.
5. **World detail:** seeded layout variation, interior mapping and more convincing prop / surface detail.
6. **Creature interactions:** IK for contact and grabs; selective breakable props if gameplay benefits.
7. **Optional systems:** broader outdoor terrain, advanced destruction and multiplayer only when justified by the game's direction.

## Implementation rules

- Keep the project native C++ and OpenGL; do not introduce a browser runtime or CMake.
- Prefer custom implementations that fit the existing renderer and build workflow.
- Do not add a costly effect solely because it sounds advanced. Measure it and compare its visual benefit.
- Maintain a scalable fallback for mid-range hardware.
- Update the self-test when a system changes rendering, map generation, animation or gameplay.
- Update the README only after the implementation has been built and verified.
