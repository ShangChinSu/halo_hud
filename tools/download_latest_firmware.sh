#!/usr/bin/env bash

set -euo pipefail

ENV_NAME="${1:-drone_hud}"
OUTPUT_DIR="${2:-dist}"
PORT="${ESP32_PORT:-}"

if ! command -v gh >/dev/null 2>&1; then
    echo "GitHub CLI (gh) is required." >&2
    exit 1
fi

if ! gh auth status >/dev/null 2>&1; then
    echo "Run 'gh auth login' before downloading firmware." >&2
    exit 1
fi

RUN_ID="$(
    gh run list \
        --workflow build-firmware.yml \
        --branch main \
        --status success \
        --limit 1 \
        --json databaseId \
        --jq '.[0].databaseId'
)"

if [[ -z "${RUN_ID}" || "${RUN_ID}" == "null" ]]; then
    echo "No successful main-branch firmware build found." >&2
    exit 1
fi

rm -rf "${OUTPUT_DIR}"
mkdir -p "${OUTPUT_DIR}"

echo "Downloading firmware from GitHub Actions run ${RUN_ID}..."
gh run download "${RUN_ID}" \
    --name halo-hud-firmware \
    --dir "${OUTPUT_DIR}"

FIRMWARE="$(
    find "${OUTPUT_DIR}" -type f \
        -name "${ENV_NAME}-merged.bin" \
        -print -quit
)"

if [[ -z "${FIRMWARE}" ]]; then
    echo "No merged firmware found for environment '${ENV_NAME}'." >&2
    exit 1
fi

echo "Downloaded: ${FIRMWARE}"

if [[ -n "${PORT}" ]]; then
    if ! python3 -m esptool --help >/dev/null 2>&1; then
        echo "Install esptool with 'python3 -m pip install esptool' before flashing." >&2
        exit 1
    fi

    python3 -m esptool \
        --chip esp32c3 \
        --port "${PORT}" \
        --baud 460800 \
        write_flash 0x0 "${FIRMWARE}"
fi
