
#!/usr/bin/env bash

set -euo pipefail

# Localiser la racine du projet
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CONFIG_FILE="$ROOT_DIR/config/team.conf"

# Afficher l'aide
usage() {
    echo "Usage: $0 [--test | --help]"
    echo "  Sans option : réception graphique"
    echo "  --test      : réception sans affichage"
    echo "  --help      : afficher cette aide"
}

# Gestion des arguments
MODE="display"

case "${1:-}" in
    "")
        ;;
    --test)
        MODE="test"
        ;;
    --help)
        usage
        exit 0
        ;;
    *)
        echo "Erreur : argument inconnu : $1" >&2
        usage
        exit 1
        ;;
esac

if (( $# > 1 )); then
    echo "Erreur : trop d'arguments." >&2
    exit 1
fi

# Vérifier la présence de la configuration
if [[ ! -f "$CONFIG_FILE" ]]; then
    echo "Erreur : configuration introuvable." >&2
    exit 1
fi

# Charger la configuration de l'équipe
source "$CONFIG_FILE"

# Vérifier les paramètres nécessaires
for var in PORT WIDTH HEIGHT NETWORK_CODEC; do
    if [[ -z "${!var:-}" ]]; then
        echo "Erreur : paramètre $var manquant." >&2
        exit 1
    fi
done

if [[ ! "$PORT" =~ ^[0-9]{4}$ ]] ||
   (( 10#$PORT < 5000 || 10#$PORT > 5999 )); then
    echo "Erreur : port UDP invalide." >&2
    exit 1
fi

if [[ ! "$WIDTH" =~ ^[1-9][0-9]{0,3}$ ||
      ! "$HEIGHT" =~ ^[1-9][0-9]{0,3}$ ]]; then
    echo "Erreur : dimensions invalides." >&2
    exit 1
fi

if [[ "${NETWORK_CODEC,,}" != "jpeg" ]]; then
    echo "Erreur : codec réseau non pris en charge." >&2
    exit 1
fi

# Calculer le recadrage nécessaire pour RTP/JPEG
CROP_RIGHT=$(( (8 - WIDTH % 8) % 8 ))
CROP_BOTTOM=$(( (8 - HEIGHT % 8) % 8 ))

# Vérifier les dépendances
if ! command -v gst-launch-1.0 >/dev/null 2>&1; then
    echo "Erreur : GStreamer non installé." >&2
    exit 1
fi

# Caps du flux RTP/JPEG
RTP_CAPS="application/x-rtp,media=video,encoding-name=JPEG,payload=26,clock-rate=90000"

# Sélectionner la sortie selon le mode
if [[ "$MODE" == "test" ]]; then
    SINK=(identity name=decoded_frames silent=false ! fakesink sync=false)
else
    SINK=(videoconvert ! autovideosink)
fi

# Informations de démarrage
echo "RECEIVER_START mode=$MODE port=$PORT"
echo "Resolution attendue : ${WIDTH}x${HEIGHT}"
echo "Correction RTP/JPEG : right=$CROP_RIGHT bottom=$CROP_BOTTOM"

# Lancer le pipeline de réception
exec gst-launch-1.0 -v \
    udpsrc address=127.0.0.1 port="$PORT" caps="$RTP_CAPS" \
    ! rtpjpegdepay \
    ! jpegdec \
    ! videocrop right="$CROP_RIGHT" bottom="$CROP_BOTTOM" \
    ! "video/x-raw,width=$WIDTH,height=$HEIGHT" \
    ! "${SINK[@]}"
