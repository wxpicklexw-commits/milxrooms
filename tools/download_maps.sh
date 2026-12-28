#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p assets/maps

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
