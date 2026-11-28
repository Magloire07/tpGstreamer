
#!/bin/bash
set -euo pipefail

# Move to the project root.
cd "$(dirname "$0")/.."

usage() {
    echo "Usage: $0 [--headless | --help]"
    echo "  No option : graphical preview"
    echo "  --headless : run without graphical display"
    echo "  --help     : display this help"
}

MODE=()

if (( $# > 1 )); then
    echo "Error: too many arguments." >&2
    exit 1
fi

case "${1:-}" in
    "")
        ;;
    --headless)
        MODE=(--headless)
        ;;
    --help)
        usage
        exit 0
        ;;
    *)
        echo "Error: unknown argument: $1" >&2
        usage
        exit 1
        ;;
esac

# Load team configuration.
if [[ ! -r config/team.conf ]]; then
    echo "Error: configuration file not found." >&2
    exit 1
fi

source config/team.conf

# Check required configuration values.
for var in PATTERN WIDTH HEIGHT FPS PORT OVERLAY_POSITION RUNTIME; do
    if [[ -z "${!var:-}" ]]; then
        echo "Error: missing configuration value: $var" >&2
        exit 1
    fi
done

# Check that the native executable exists.
if [[ ! -x build/monitor_sender ]]; then
    echo "Error: executable not found. Run ./scripts/build.sh first." >&2
    exit 1
fi

mkdir -p artifacts

echo "Starting video monitoring system..."
echo "Pattern: $PATTERN"
echo "Resolution: ${WIDTH}x${HEIGHT}"
echo "FPS: $FPS"
echo "UDP port: $PORT"
echo "Duration: ${RUNTIME}s"

exec ./build/monitor_sender \
    --pattern "$PATTERN" \
    --width "$WIDTH" \
    --height "$HEIGHT" \
    --fps "$FPS" \
    --port "$PORT" \
    --overlay-position "$OVERLAY_POSITION" \
    --output artifacts/recording.ts \
    --duration "$RUNTIME" \
    "${MODE[@]}"
