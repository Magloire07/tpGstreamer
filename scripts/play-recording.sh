
#!/bin/bash
set -euo pipefail

# Se placer à la racine du projet
cd "$(dirname "$0")/.."

usage() {
    echo "Usage: $0 [recording.ts] [--test]"
    echo "  --test : vérifier le décodage sans affichage"
    echo "  --help : afficher cette aide"
}

FILE="artifacts/test-recording.ts"
MODE="display"
FILE_SET=false

for arg in "$@"; do
    case "$arg" in
        --help)
            usage
            exit 0
            ;;
        --test)
            MODE="test"
            ;;
        -*)
            echo "Erreur : argument inconnu : $arg" >&2
            exit 1
            ;;
        *)
            if [[ "$FILE_SET" == true ]]; then
                echo "Erreur : trop de fichiers spécifiés." >&2
                exit 1
            fi
            FILE="$arg"
            FILE_SET=true
            ;;
    esac
done

# Vérifier le fichier
if [[ ! -s "$FILE" ]]; then
    echo "Erreur : fichier introuvable ou vide : $FILE" >&2
    exit 1
fi

echo "PLAYBACK_START mode=$MODE file=$FILE"

if [[ "$MODE" == "test" ]]; then

    # Décoder la vidéo sans affichage.
    # identity permet de confirmer la réception de buffers décodés.
    LOG=$(mktemp)
    trap 'rm -f "$LOG"' EXIT

    if ! timeout 30s gst-launch-1.0 -v \
        filesrc location="$FILE" ! \
        tsdemux ! h264parse ! avdec_h264 ! \
        videoconvert ! identity silent=false ! \
        fakesink sync=false > "$LOG" 2>&1; then

        cat "$LOG"
        echo "RECORDING_DECODABLE=FAIL" >&2
        exit 1
    fi

    cat "$LOG"

    if ! grep -q "last-message = chain" "$LOG"; then
        echo "Erreur : aucune image décodée." >&2
        exit 1
    fi

    echo "RECORDING_DECODABLE=PASS"

else

    # Lecture graphique normale.
    exec gst-launch-1.0 \
        filesrc location="$FILE" ! \
        tsdemux ! h264parse ! avdec_h264 ! \
        videoconvert ! autovideosink

fi
