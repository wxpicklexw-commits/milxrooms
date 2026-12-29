#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p assets/maps/modules/tevy

download() {
    local url="$1"
    local destination="$2"
    local minimum_bytes="$3"
    if [ -s "$destination" ] && [ "$(wc -c < "$destination")" -ge "$minimum_bytes" ]; then
        echo "[assets] keeping $destination"
        return
    fi
    echo "[assets] downloading $(basename "$destination")"
    curl --fail --location --retry 3 --retry-all-errors --connect-timeout 20 \
        "$url" --output "$destination"
    local actual
    actual="$(wc -c < "$destination")"
    if [ "$actual" -lt "$minimum_bytes" ]; then
        echo "ERROR: $destination is unexpectedly small ($actual bytes)" >&2
        rm -f "$destination"
        exit 1
    fi
}

download "https://cdn.3dassets.dev/assets/25333/v1/model.glb" "assets/maps/backrooms.glb" 100000
download "https://cdn.3dassets.dev/assets/25335/v1/model.glb" "assets/maps/poolrooms.glb" 200000

download "https://cdn.3dassets.dev/assets/25153/v1/model.glb" "assets/maps/modules/backrooms-wall-straight.glb" 60000
download "https://cdn.3dassets.dev/assets/25148/v1/model.glb" "assets/maps/modules/backrooms-wall-corner-out.glb" 100000
download "https://cdn.3dassets.dev/assets/25151/v1/model.glb" "assets/maps/modules/backrooms-wall-corner-in.glb" 100000
download "https://cdn.3dassets.dev/assets/25150/v1/model.glb" "assets/maps/modules/backrooms-doorway-open.glb" 60000
download "https://cdn.3dassets.dev/assets/25194/v1/model.glb" "assets/maps/modules/backrooms-wall-t.glb" 100000
download "https://cdn.3dassets.dev/assets/25157/v1/model.glb" "assets/maps/modules/backrooms-pillar.glb" 10000
download "https://cdn.3dassets.dev/assets/25156/v1/model.glb" "assets/maps/modules/backrooms-ceiling-plain.glb" 40000
download "https://cdn.3dassets.dev/assets/25170/v1/model.glb" "assets/maps/modules/backrooms-ceiling-fluorescent.glb" 60000
download "https://cdn.3dassets.dev/assets/25171/v1/model.glb" "assets/maps/modules/backrooms-floor-carpet.glb" 20000
download "https://cdn.3dassets.dev/assets/25172/v1/model.glb" "assets/maps/modules/backrooms-floor-damp.glb" 40000

download "https://cdn.3dassets.dev/assets/25201/v1/model.glb" "assets/maps/modules/pool-wall-tiled.glb" 180000
download "https://cdn.3dassets.dev/assets/25202/v1/model.glb" "assets/maps/modules/pool-wall-corner.glb" 300000
download "https://cdn.3dassets.dev/assets/25203/v1/model.glb" "assets/maps/modules/pool-floor-deck.glb" 100000
download "https://cdn.3dassets.dev/assets/25204/v1/model.glb" "assets/maps/modules/pool-basin-edge.glb" 120000
download "https://cdn.3dassets.dev/assets/25205/v1/model.glb" "assets/maps/modules/pool-basin-corner.glb" 30000
download "https://cdn.3dassets.dev/assets/25207/v1/model.glb" "assets/maps/modules/pool-entry-step.glb" 60000
download "https://cdn.3dassets.dev/assets/25209/v1/model.glb" "assets/maps/modules/pool-basin-floor.glb" 40000

download "https://tevy.dev/models/tiled-pool-room-wall/v1/lod0.glb" "assets/maps/modules/tevy/wall.glb" 800000
download "https://tevy.dev/models/tiled-pool-room-arched-wall/v1/lod0.glb" "assets/maps/modules/tevy/arched-wall.glb" 800000
download "https://tevy.dev/models/tiled-pool-room-floor/v1/lod0.glb" "assets/maps/modules/tevy/floor.glb" 250000
download "https://tevy.dev/models/tiled-pool-room-ceiling/v1/lod0.glb" "assets/maps/modules/tevy/ceiling.glb" 200000
download "https://tevy.dev/models/tiled-pool-room-pillar/v1/lod0.glb" "assets/maps/modules/tevy/pillar.glb" 300000
download "https://tevy.dev/models/tiled-pool-room-pool-cell/v1/lod0.glb" "assets/maps/modules/tevy/pool-cell.glb" 200000
download "https://tevy.dev/models/tiled-pool-room-pool-edge/v1/lod0.glb" "assets/maps/modules/tevy/pool-edge.glb" 300000
download "https://tevy.dev/models/tiled-pool-room-pool-steps/v1/lod0.glb" "assets/maps/modules/tevy/pool-steps.glb" 400000
download "https://tevy.dev/models/tiled-pool-room-vaulted-ceiling/v1/lod0.glb" "assets/maps/modules/tevy/vaulted-ceiling.glb" 400000
download "https://tevy.dev/models/tiled-pool-room-skylight-ceiling/v1/lod0.glb" "assets/maps/modules/tevy/skylight-ceiling.glb" 250000
download "https://tevy.dev/models/tiled-pool-room-water-channel/v1/lod0.glb" "assets/maps/modules/tevy/water-channel.glb" 400000
