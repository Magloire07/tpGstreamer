
#!/bin/bash
set -euo pipefail

# Se placer à la racine du projet
cd "$(dirname "$0")/.."

mkdir -p artifacts

LOG="artifacts/verification.log"
SUMMARY="artifacts/verification-summary.txt"
SENDER_LOG="artifacts/sender.log"
RECEIVER_LOG="artifacts/receiver.log"
RECORDING="artifacts/test-recording.ts"

RECEIVER_PID=""

# Vider les anciens résultats
> "$LOG"
> "$SUMMARY"
> "$SENDER_LOG"
> "$RECEIVER_LOG"

# Nettoyer le processus récepteur
cleanup() {
    if [[ -n "$RECEIVER_PID" ]]; then
        kill "$RECEIVER_PID" 2>/dev/null || true
        wait "$RECEIVER_PID" 2>/dev/null || true
    fi
}

trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

# Fonction pour exécuter un test
check() {
    local name="$1"
    shift

    if "$@" >> "$LOG" 2>&1; then
        echo "$name=PASS" | tee -a "$SUMMARY"
    else
        echo "$name=FAIL" | tee -a "$SUMMARY"
        echo "OVERALL=FAIL" | tee -a "$SUMMARY"
        exit 1
    fi
}

echo "=== Vérification du projet ==="

# Vérifier les dépendances
check TOOLS bash -c '
    command -v cmake &&
    command -v gst-launch-1.0 &&
    command -v gst-inspect-1.0 &&
    command -v timeout
'

# Vérifier les éléments GStreamer
check GST_ELEMENTS bash -c '
    for e in videotestsrc tee queue fakesink \
        videoconvert textoverlay timeoverlay \
        jpegenc rtpjpegpay udpsink \
        udpsrc rtpjpegdepay jpegdec videocrop identity \
        x264enc h264parse mpegtsmux filesink; do
        gst-inspect-1.0 "$e" >/dev/null || exit 1
    done
'

# Vérifier les fichiers
check CONFIG test -r config/team.conf
check SOURCE test -s src/monitor_sender.cpp
check RECEIVER_SCRIPT test -x scripts/receiver.sh

# Compiler le projet
check BUILD ./scripts/build.sh
check EXECUTABLE test -x build/monitor_sender

# Vérifier l'aide
check HELP_OPTION ./build/monitor_sender --help

# Vérifier le rejet des arguments invalides
reject_invalid() {
    ! ./build/monitor_sender --invalid-option
}

check INVALID_ARGUMENTS reject_invalid

# Lire la configuration du groupe
source config/team.conf

# Supprimer l'ancien enregistrement
rm -f "$RECORDING"

# Démarrer le récepteur avant l'émetteur
./scripts/receiver.sh --test > "$RECEIVER_LOG" 2>&1 &
RECEIVER_PID=$!

sleep 2

check RECEIVER_START kill -0 "$RECEIVER_PID"

# Lancer l'émetteur pendant 10 secondes
run_sender() {
    timeout 25s ./build/monitor_sender \
        --pattern "$PATTERN" \
        --width "$WIDTH" \
        --height "$HEIGHT" \
        --fps "$FPS" \
        --port "$PORT" \
        --output "$RECORDING" \
        --duration 10 \
        --overlay-position "$OVERLAY_POSITION" \
        --headless > "$SENDER_LOG" 2>&1
}

check SENDER_RUN run_sender

# Vérifier le démarrage de l'émetteur
check SENDER_START grep -q "SENDER_STATE=PLAYING" "$SENDER_LOG"

# Vérifier le mode headless
check HEADLESS_MODE grep -q "PREVIEW_MODE=headless" "$SENDER_LOG"

# Vérifier la réception effective des images décodées
check RTP_RECEPTION grep -q "last-message = chain" "$RECEIVER_LOG"

# Compter les images reçues
FRAMES=$(grep -c "last-message = chain" "$RECEIVER_LOG")
echo "Decoded buffers: $FRAMES" | tee -a "$LOG"

# Vérifier la gestion EOS
check EOS_HANDLING grep -q "EOS_HANDLED=PASS" "$SENDER_LOG"

# Vérifier le changement dynamique
check DYNAMIC_PROPERTY grep -q "DYNAMIC_PROPERTY" "$SENDER_LOG"

# Vérifier l'enregistrement
check RECORDING_CREATED test -s "$RECORDING"

# Vérifier que la vidéo est décodable
check RECORDING_DECODABLE ./scripts/play-recording.sh "$RECORDING" --test

# Arrêter le récepteur
cleanup
RECEIVER_PID=""

# Vérifier l'arrêt propre de l'émetteur
check CLEAN_TERMINATION grep -q "SENDER_STATE=NULL" "$SENDER_LOG"

echo "OVERALL=PASS" | tee -a "$SUMMARY"

echo "=== Vérification terminée ==="
