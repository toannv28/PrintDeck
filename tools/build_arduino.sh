#!/usr/bin/env bash
# Uses the installed Arduino ESP32 core and libraries. No installs or upload.
set -euo pipefail
cd "$(dirname "$0")/.."
: "${PRINTDECK_FQBN:?Set PRINTDECK_FQBN to the complete FQBN of the working V9.0.1 build (including board options)}"
command -v arduino-cli >/dev/null || { echo "arduino-cli is not installed" >&2; exit 1; }
python3 tools/embed_web.py
arduino-cli compile --fqbn "$PRINTDECK_FQBN" --output-dir build firmware/PrintDeck_V10_0_Alpha1 "$@"
