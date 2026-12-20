# MILXROOMS: ECLIPSE ESCAPE
## Development build

The previous published releases are being retired. A new release will be published only after the next rebuild has been completed and verified.

This is a native Windows executable project. It is not a browser game and does not use CMake.

1.0.0 restores the sparse, atmospheric MILXROOMS presentation shown in the visual reference: a live liminal environment, compact title menu, simple objective text, five-slot HUD, health and FPS readouts. The 3D Backrooms and Poolrooms renderer, procedural materials, lighting, reflections, water, gameplay and entities remain part of the native game. Every doorway now has painted
casings and skirting boards. The Backrooms have ceiling cable trays, vents, exit
signs, emergency lights, office furniture, water coolers and a wall clock. The
Poolrooms add lane floats, lockers, showers and a lifeguard chair. The Neighborhood
adds two-storey houses, porches, garages, shutters, chimneys, a crosswalk, a bus
shelter, power lines, a hydrant, street signs and more detailed cars. All menus
are rebuilt around the live 3D scene, with a cinematic left column, an operation
brief, map tabs, full-screen pause and end screens, scan lines and frame bars. The build stays fully static: the game is one .exe file and needs no extra DLLs.

### Downloads
There is currently no supported release download. The next verified rebuild will be published here with a matching portable executable and installer.

The game is a Windows GUI app. It opens no terminal window. Windows 10 or 11 and
OpenGL 3.3 are required.

### Requirements
Use the **MSYS2 UCRT64** terminal. Install dependencies once:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-glfw mingw-w64-ucrt-x86_64-glew mingw-w64-ucrt-x86_64-glm mingw-w64-ucrt-x86_64-pkgconf
```

No image or audio files are needed. Textures, the pixel font, the monster meshes and
skin, the room tones and every sound effect are generated at start-up.

### Build and run
From the UCRT64 terminal, enter the project folder and run:

```bash
bash build.sh
```

The compiler command is direct `g++`; there is no CMake, Ninja, Makefile, or engine
framework involved. The output is `MILXROOMS.exe` in the project root. The exe uses
the Windows GUI subsystem, so it opens no terminal window.

The link is static (`-static -DGLEW_STATIC`) with GLFW and GLEW built into the exe.
`build.sh` prints the imported DLLs at the end. Only Windows system DLLs remain
(`KERNEL32`, `USER32`, `GDI32`, `SHELL32`, `OPENGL32`, `WINMM` and the UCRT). Copy
only `MILXROOMS.exe` to another Windows 10 or 11 PC; it runs without MSYS2, without
`libstdc++-6.dll`, and without `glfw3.dll`.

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
1. The main menu offers three locations: the Backrooms, the Poolrooms and the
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
- **Map detail:** door casings and skirting on every wall, ceiling cable trays and
  ducts, vents, exit and emergency signs, office chairs, tables, cabinets, water
  coolers, plants, wet-floor signs, pool lane floats, lockers, showers, a lifeguard
  chair and wet deck patches. The street adds a crosswalk, bus shelter, power
  poles and wires, hydrant, stop and street signs, porches, garages, shutters,
  chimneys, hedges, walkways, mailboxes, garden lamps and car glass, mirrors and
  lights.
- **Three locations:** the yellow Backrooms with an office wing, the tiled
  Poolrooms with a locker wall and shower row, and the night Neighborhood with
  detailed houses, street lamps, stars and a locked gate.
- **Real materials:** fourteen procedurally generated, seamless materials with
  albedo and normal maps.
- **Lighting:** per-fixture point lights with inverse-square falloff, warm panels in
  the Backrooms and cool panels in the pool halls, failing-tube flicker (reduced by
  the reduce-flicker setting), bounced light on ceilings and floors, a distance fade
  on the pooled lights, per-type eye glow lights from nearby monsters, distance fog
  per area and a per-map ambient tone.
- **Shadows:** the flashlight has a spot shadow map with a rotated, soft 12-tap
  filter, so penumbrae fade instead of stepping.
- **Water:** a true planar reflection pass renders the room mirrored about the
  water plane, then the water shader samples it with a ripple offset and five soft
  taps. Monsters appear in the reflection. On top: animated ripple normals, Fresnel
  mix, lamp glitter, a flashlight glint, depth tint over tiled basin floors, moving
  caustics below the surface, foam at the edges, wading rings around the player, and
  wading with reduced speed and lower eye height.
- **Sky:** a gradient sky dome with dithering over the neighborhood, drawn behind
  the stars and the street.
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
- **Entities never jam:** they steer around walls (five angled probes per step) and
  take a short detour when they stop making progress. A jammed entity that is far
  and out of view steps to a free spot near you.
- **Auto resolution:** the render scale moves between 0.55 and the preset maximum
  to hold the frame rate, and the HUD shows the current scale.

### Honest scope note
This is still a prototype. There is no save system for a run, no authored story and
no imported models. There is no global illumination; the pool reflection is a planar
mirror pass, not ray tracing. Collision is axis-aligned boxes on a flat floor. Entity
movement has no long-range path finding. Audio is not positional. Those are later
systems; this build keeps dependencies to GCC, GLFW, GLEW and GLM.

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
