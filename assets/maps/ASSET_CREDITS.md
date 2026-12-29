# Environment asset credits and provenance

The first imported environment scenes are sourced from the **Backrooms and Liminal Spaces Kit** by 3DAssets.dev:

- Backrooms starter scene: https://cdn.3dassets.dev/assets/25333/v1/model.glb
- Poolroom hall: https://cdn.3dassets.dev/assets/25335/v1/model.glb
- Pack details: https://3dassets.dev/packs/liminal-spaces-kit
- Licence: CC0 1.0 Universal, no attribution required.
- Unit convention: metres, +Y up.
- Download source: pinned version 1 CDN URLs, retrieved by `tools/download_maps.sh`.

The pack page reports that all 94 models were AI-generated using Claude Fable 5.1. These two scenes are being used as initial imported-geometry integration assets, not represented as final hand-authored environment art. They should be replaced or substantially reworked if they do not meet the final visual bar.

The original pack is CC0. The project keeps this provenance record so future asset changes remain auditable.

## Modular building pieces

The authored layouts also use modular pieces from the same CC0 pack: straight and corner wallpaper walls, doorway and T-junction pieces, carpet and damp floor tiles, drop-ceiling and fluorescent panels, tiled pool walls and floors, basin coping, basin corners and pool entry steps. Their pinned model files are downloaded into `assets/maps/modules/` by the same script.

The modular layout files place these pieces on a two-metre architectural grid. Each unique model is loaded once per map and reused for each placement, sharing the same GPU mesh buffers and material textures.
