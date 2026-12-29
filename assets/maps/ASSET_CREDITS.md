# Environment asset credits and provenance

## Backrooms modular architecture

The initial Backrooms layout uses pieces from the **Backrooms and Liminal Spaces Kit** by 3DAssets.dev:

- Starter scene: https://cdn.3dassets.dev/assets/25333/v1/model.glb
- Modular model IDs used by `backrooms.layout`: 25148, 25150, 25151, 25153, 25156, 25157, 25170, 25171, 25172, 25194.
- Pack details: https://3dassets.dev/packs/liminal-spaces-kit
- Licence: CC0 1.0 Universal.
- The pack page states that the models were AI-generated using Claude Fable 5.1.
- Pinned files are fetched by `tools/download_maps.sh`.

These pieces are being used to validate the architecture layout and asset-instancing workflow. They are not being represented as the final art pass.

## Poolrooms modular architecture

The Poolrooms layout uses the dedicated **Tiled Pool Room** CC0 modular kit from tevy:

- Wall: https://tevy.dev/models/tiled-pool-room-wall
- Arched wall: https://tevy.dev/models/tiled-pool-room-arched-wall
- Floor: https://tevy.dev/models/tiled-pool-room-floor
- Ceiling: https://tevy.dev/models/tiled-pool-room-ceiling
- Pillar: https://tevy.dev/models/tiled-pool-room-pillar
- Pool cell with still water: https://tevy.dev/models/tiled-pool-room-pool-cell
- Pool edge and coping: https://tevy.dev/models/tiled-pool-room-pool-edge
- Steps: https://tevy.dev/models/tiled-pool-room-pool-steps
- Vaulted ceiling: https://tevy.dev/models/tiled-pool-room-vaulted-ceiling
- Skylight ceiling: https://tevy.dev/models/tiled-pool-room-skylight-ceiling
- Water channel: https://tevy.dev/models/tiled-pool-room-water-channel
- Licence: CC0 1.0. Pinned v1 GLB URLs are used by `tools/download_maps.sh`.

The Poolrooms kit is a purpose-built modular architectural set. It replaces the temporary AI-generated pool-room module pieces used in the first importer prototype.

## Reproducibility

Every imported environment asset must have a traceable source, pinned version, and licence compatible with redistribution in the game. Do not add marketplace assets unless the licence permits redistribution inside a game product.
