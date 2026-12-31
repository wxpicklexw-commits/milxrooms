# MILXROOMS
## Development build

The previous published releases are being retired. A new release will be published only after the next rebuild has been completed and verified.

This is a native Windows executable project. It is not a browser game and does not use CMake.

Visual target: photoreal, found-footage liminal horror in the direction of Bodycam, The Pools and Backrooms photography. The project currently contains a custom OpenGL renderer, three procedural locations, procedural materials, dynamic lighting, flashlight shadows, planar water reflections, post-processing, gameplay and animated entities. This is an in-progress reconstruction, not a claim that the current procedural geometry already matches the reference photographs. The next build must be checked before it is offered as a download.

### Downloads
There is currently no supported release download. The next verified rebuild will be published here with a matching portable executable and installer.

The game is a Windows GUI app. It opens no terminal window. Windows 10 or 11 and
OpenGL 3.3 are required.

### Requirements
- **Storage:** 6 GB minimum installed game footprint. The current development executable is not the final content-complete package and does not yet satisfy this release requirement; the full environment, texture, model, animation and audio asset bundle must be included before release.
- **Operating system:** Windows 10 or 11, 64-bit.
- **Graphics:** OpenGL 3.3-compatible GPU and driver.

Use the **MSYS2 UCRT64** terminal to build from source. Install dependencies once:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-glfw mingw-w64-ucrt-x86_64-glew mingw-w64-ucrt-x86_64-glm mingw-w64-ucrt-x86_64-pkgconf
```

The current prototype generates its textures, font, monster meshes, skin, room tones and sound effects at start-up. External reference assets are not yet integrated.

### Build and run
From the UCRT64 terminal, enter the project folder and run:

```bash
bash build.sh
```

The compiler command is direct `g++`; there is no CMake, Ninja, Makefile, or engine
framework involved. The output is `MILXROOMS.exe` in the project root. The exe uses
the Windows GUI subsystem, so it opens no terminal window.

`build.sh` prints the imported DLLs at the end. If the static link succeeds, the exe can run alone. If it falls back to a dynamic link, keep the copied runtime DLLs beside the exe.

If the static link is not possible on your machine, `build.sh` prints a warning and
copies the five needed DLLs next to the exe instead.

### Installer
Build the game and the Windows installer:

```bash
bash build.sh --installer
```

This writes the installer to `dist/` using the version configured by the project. The installer needs NSIS
(`pacman -S --needed mingw-w64-ucrt-x86_64-nsis`). It installs for the current user
in `%LOCALAPPDATA%\Programs\MILXROOMS`, adds a Start Menu shortcut and an uninstaller,
and needs no administrator rights.

### Self-test
Headless self-test (renders the rooms, the pool, the neighborhood, the menu and the
settings screen offscreen, writes PNGs to `%TEMP%` - or the current folder when `TEMP`
is not a Windows path - prints frame timing and checks the game rules: pickup, contact
damage, pool exit, deep basin seal, exit reach, wall slide, the monster mesh, rig and
animation, all three maps, and the menu layout):

```bash
bash build.sh --selftest
```

The self-test builds a separate console exe, so the game itself stays GUI-only.

### Controls
- W A S D: move
- Mouse: look
- Left Shift: sprint (uses stamina)
- Left Ctrl or C: crouch (slower, lower eye line)
- E: use the exit door when it is open
- F: flashlight on/off (the flashlight casts real shadows and drains its battery)
- M: mute or unmute the audio
- R: restart the run
- `-` and `=`: lower or raise the internal render resolution
- Escape: pause, or release the mouse
- Arrow keys and Enter: move through the menus; the mouse also works

### How a run works
1. The main menu offers one playable location: the Backrooms, the Poolrooms and the
   Neighborhood. Each has its own look, fog, lights and monster pair.
2. You start with 8 fuse parts hidden across the location.
3. Walk over a part to collect it. Batteries restore 50% flashlight charge.
4. The exit stays locked and red until all 8 parts are in. Then it opens. Walk
   through to end the run.
5. Two 3D creatures roam each map: the Wailer (tall, thin, tendrils) and the
   Grappler (heavy, long arms). **They freeze while you look at them** and close in
   when you look away. Walls block the gaze. They turn to face you, track you with
   the head, open the jaw and scream when held by your gaze, and lunge when they
   reach you. Contact drains health; health slowly recovers after you break away.
6. Death and victory show a summary. R restarts.

### What is in this build
- **Main menu:** the live 3D level behind a cinematic left column. The operation
  brief names the site, objective, threat and exit state. Three selectable location
  tabs load the chosen level as the backdrop. A REC frame bar, scan lines and a
  field-note panel finish the bodycam look.
- **Settings:** graphics preset (low, medium, high), camera profile (bodycam,
  handheld, clean, custom), head sway, head bob, breathing, camera shake, lens
  distortion, chromatic aberration, film grain, vignette, look sensitivity, volume,
  field of view, difficulty (calm, standard, hard), auto resolution and reduce
  flicker. Saved to `milxrooms.ini` next to the exe.
- **Screens:** a full-screen pause with a run-status card, a death screen with a
  run report, and a victory screen with location, difficulty and stats. Every
  screen uses the field-monitor frame and corner brackets.
- **Map detail:** separate Backrooms and Poolrooms layouts, a second Backrooms
  wing, a filter annex and service corridor, ceiling cable trays, ducts, vents,
  lockers, service cabinets, pool ladders, drains, mold bloom, rubber flooring,
  stained glass and wet surfaces. The street adds a crosswalk, bus shelter, power
  poles and wires, hydrant, stop and street signs, porches, garages, shutters,
  chimneys, hedges, walkways, mailboxes, garden lamps and car glass, mirrors and
  lights.
- **Three locations:** the yellow Backrooms with an office wing, the tiled
  Poolrooms with a locker wall and shower row, and the night Neighborhood with
  detailed houses, street lamps, stars and a locked gate.
- **Real materials:** fourteen procedurally generated, seamless materials with
  albedo and normal maps.
- **Lighting:** roughness- and metalness-aware GGX direct lighting, material-specific
  diffuse response, warm panels in the Backrooms and cool panels in the pool halls,
  failing-tube flicker, bounced light, per-type monster eye glow, height-weighted
  distance fog and analytical light scattering around nearby fixtures.
- **Shadows and visibility:** the flashlight uses a rotated 12-tap soft shadow
  filter. Frustum culling is applied independently to the flashlight shadow pass,
  planar reflection pass and main scene pass, including conservative bounds for
  rotated boxes, cylinders and spheres. Static world boxes are GPU-instanced in all
  three passes, while dynamic objects keep their per-object path.
- **Water:** a planar room-reflection pass with ripple distortion, animated layered
  surface normals, procedural flow detail, Fresnel response, lamp and flashlight
  glints, depth-based basin color absorption, moving caustics, broken edge foam and
  player-generated wading rings. Underwater view tint and wading movement remain
  tied to the map's basin geometry.
- **Sky:** a gradient night sky with horizon haze, moonlight halo and dithering
  over the neighborhood, drawn behind the stars and street.
- **Post-processing:** FXAA, SSAO from the depth buffer, bloom, lens distortion and
  edge chromatic split, ACES tone mapping, film grain and vignette.
- **Viewmodel:** a procedural flashlight body, lens and two hands, lit by the room
  and animated with the camera bob and sway.
- **HUD:** pixel font drawn from a generated atlas; compass, objective and parts pips,
  health and stamina bars, battery bar, timer, dynamic crosshair, damage flash, wet
  overlay, danger edge pulse, pause, death and victory screens.
- **World text:** graffiti reads TURN BACK, IT LISTENS, NO EXIT, IT SEES YOU,
  DONT LOOK AWAY and LEVEL 0. Pool signs read NO RUNNING, SHALLOW, DEEP END and
  LANE 01 / 02. The street has STOP, ELM ST, BUS and NO WAY OUT signs, plus the
  changing EXIT sign.
- **Audio:** a software mixer on winmm. Three looping beds (fluorescent hum, pool
  ambience, night street) and one-shot sounds for pickup, battery, door, hurt,
  scream, death and win. No sound files.
- **Camera feel:** head bob, walking roll and idle breathing sway, scaled by the
  camera profile and the FX sliders, plus crouch, landing dip and a sprint FOV kick.
- **3D monsters:** one mesh per kind, one draw call per monster. Vertices carry a
  part index and the vertex shader applies 32 joint matrices, so the rig animates on
  the GPU. Procedural skin texture, glowing eyes, dark maw and teeth. They cast
  flashlight shadows through a second shadow program.
- **Entity navigation:** five angled movement probes, a timed back-off/flank detour
  when blocked, and a last-resort relocation for a distant unseen entity. The
  self-test checks that an entity can get around a short divider wall. This is local
  obstacle avoidance, not long-range pathfinding.
- **Auto resolution:** the render scale moves between 0.55 and the preset maximum
  to hold the frame rate, and the HUD shows the current scale.

### Honest scope note
This is still a prototype. The current environment and creature meshes are procedural rather than the detailed scanned or authored assets in the visual references. There is no global illumination; the pool reflection is a planar mirror pass, not ray tracing. Fog scattering is an analytical per-light approximation, not a full ray-marched volume. Creature avoidance is local and does not provide long-range pathfinding. Audio is not positional. Performance has not yet been benchmarked on the target PC, so CI timing on a software renderer is not representative. The EXE should not be considered a finished visual match until those gaps are addressed and the build is tested.

### Source layout
- `src/main.cpp` - window, render pipeline, gameplay wiring, input, self-test
- `src/version.hpp` - version and title constants used by the window and menus
- `src/menu.hpp` - main menu, settings, controls, credits, pause, death and victory
- `src/settings.hpp` - settings values, camera profiles and the `milxrooms.ini` file
- `src/game.hpp` - objective, pickups, health, battery, entities, line of sight
- `src/world.hpp` - map system, level geometry, materials, lights, floor and water queries
- `src/neighborhood.hpp` - the third map: street, houses, lamps, stars and gate
- `src/shaders.hpp` - all GLSL sources
- `src/textures.hpp` - seamless procedural albedo and normal map generation
- `src/font.hpp` - 5x7 pixel font and glyph atlas
- `src/monsters.hpp` - 3D monster meshes, 32-joint rig, animation, skin texture
- `src/sprites.hpp` - procedural pickup glow
- `src/gfx2d.hpp` - HUD, world text and billboard quad builder
- `src/audio.hpp` - software mixer and procedural beds and one-shots via winmm
- `src/screenshot.hpp` - minimal PNG writer for the headless self-test
