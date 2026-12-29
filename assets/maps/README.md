# Imported environment maps

The replacement renderer prefers one reusable modular layout per location:

- `backrooms.layout`
- `poolrooms.layout`
- `neighborhood.layout`

Each layout line is `relative-model-path x y z yaw-degrees [uniform-scale]`. Paths are resolved relative to this folder. The same model file is loaded once, then reused through per-placement transforms and shared GPU buffers. If a layout is absent, the renderer falls back to its same-named GLB scene. Place source models in `modules/` and reference them from the layout. The loader accepts GLB and JSON glTF 2.0 scenes with external or embedded buffers, triangle-list primitives, scene-node transforms, UV0, normals, tangents, metallic-roughness materials, base-color/normal/metallic-roughness/occlusion/emissive textures, and OPAQUE/MASK/BLEND alpha modes. PNG and JPEG are decoded with stb_image; WebP is decoded through libwebp.

## Coordinate contract

Use metres as glTF units, +Y as up, and put the map's gameplay origin and spawn in the same world-space coordinates used by the corresponding collision map in `src/world.hpp`. Keep the authored scene in real-world scale. Apply object transforms in the glTF scene graph rather than baking arbitrary scale into every mesh.

## Rendering and collision are separate

The imported GLB is visual geometry only. The existing native world data remains the gameplay collision and interaction layer: player blockers, basin floor queries, ladders, doors, pickups, creature spawn points and exits. Do not rely on render triangles for player collision. As authored maps are brought in, replace the placeholder collision layout with a small, explicit collision/navigation description for that map.

## Asset provenance

Only commit environment models when their licence explicitly permits redistribution in a game repository. Record the source URL, author, licence, download date, and any required attribution in this folder. Do not bundle marketplace assets whose licence does not permit redistribution.

The tiny `tests/assets/triangle.glb` file is an importer regression fixture. It is not a game environment and must never be copied into a release build.
