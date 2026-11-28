# Architecture du pipeline GStreamer

Ce document décrit le pipeline actuellement construit par `monitor_sender`, avec la configuration de l’équipe. Le DOT complet est produit par l’application ; [`evidence/pipeline.png`](evidence/pipeline.png) est son rendu Graphviz.

## Diagramme du pipeline actuellement implémenté

<!-- mermaid-checked: no \n, no em-dash/en-dash, no {} in labels, subgraphs are id["label"], arrows are -->|"label"|, all subgraphs closed by end, ids unique -->

~~~mermaid
flowchart TD
    Source["videotestsrc pattern ball"]
    Convert["videoconvert"]
    Caps["capsfilter 800x450 10 fps"]
    Team["textoverlay team names and video settings"]
    Clock["timeoverlay elapsed time"]
    Tee["tee"]

    Source --> Convert --> Caps --> Team --> Clock --> Tee

    subgraph Preview["Local preview"]
        PQ["queue"] --> PS["autovideosink or fakesink"]
    end

    subgraph Recording["Recording branch"]
        RQ["queue"] --> RC["videoconvert"]
        RC --> RF["capsfilter I420"]
        RF --> RE["x264enc"]
        RE --> RP["h264parse"]
        RP --> RM["mpegtsmux"]
        RM --> RS["filesink"]
    end

    subgraph Network["RTP network branch"]
        NQ["queue"] --> NC["videoconvert"]
        NC --> NF["capsfilter I420"]
        NF --> NE["jpegenc"]
        NE --> NP["rtpjpegpay pt=26"]
        NP --> NS["udpsink 127.0.0.1:5102"]
    end

    subgraph Receiver["Receiver"]
        U["udpsrc port 5102"]
        U --> D["rtpjpegdepay"]
        D --> J["jpegdec"]
        J --> C["videocrop bottom=6"]
        C --> F["capsfilter 800x450"]
        F --> S["Graphical or test sink"]
    end

    Tee --> PQ
    Tee --> RQ
    Tee --> NQ
    NS -->|"RTP/JPEG over UDP"| U
~~~

## Éléments et caps

| Élément | Rôle dans le pipeline courant |
|---|---|
| `videotestsrc` | Produit le motif attribué (`ball`) comme source vidéo en direct. |
| `videoconvert` | Convertit le format vidéo pour faciliter la négociation entre les éléments. |
| `capsfilter` | Impose les caps `video/x-raw, width=800, height=450, framerate=10/1`. |
| `textoverlay` | Superpose les noms des membres, la résolution et la fréquence. L’alignement est configuré selon `OVERLAY_POSITION`. |
| `timeoverlay` | Superpose le temps écoulé du flux. |
| `tee` | Répartit le flux brut commun vers l’aperçu, l’enregistrement et le réseau. |
| `queue` | Fournit à chaque branche un tampon et un thread distinct afin qu’un sink lent ne bloque pas directement les autres branches. |

Le format de pixel brut est négocié par GStreamer selon les capacités des éléments connectés. La configuration impose la largeur, la hauteur et la fréquence, mais ne fixe pas explicitement un format de pixel.

## Branches et état d’intégration

- **Aperçu local :** `tee` → `queue` → `autovideosink`. Avec `--headless`, le sink devient `fakesink`.
- **Enregistrement :** `tee` → `queue` → `videoconvert` → `capsfilter I420` → `x264enc` → `h264parse` → `mpegtsmux` → `filesink`. La vidéo est encodée en H.264 et enregistrée dans un fichier MPEG-TS. Le réglage `zerolatency` limite la latence de l’encodeur.
- **Réseau :** `tee` → `queue` → `videoconvert` → `capsfilter I420` → `jpegenc` → `rtpjpegpay` → `udpsink`. Le flux JPEG est encapsulé en RTP avec le payload type 26 et transmis en UDP vers `127.0.0.1:5102`.

Le récepteur utilise les caps `application/x-rtp,media=video,encoding-name=JPEG,payload=26,clock-rate=90000`. Il retire l’encapsulation RTP avec `rtpjpegdepay`, décode les images avec `jpegdec` et corrige la hauteur issue de l’encapsulation RTP/JPEG avec `videocrop`. Le mode normal utilise un affichage graphique ; le mode test utilise `identity` et `fakesink` pour vérifier la réception effective des images décodées.

Chaque branche possède sa propre queue afin de permettre un traitement concurrent des flux.

À la fin de la durée configurée, l’application envoie un événement EOS, attend sa confirmation sur le bus GStreamer, puis remet le pipeline dans l’état NULL. Cette procédure permet notamment de terminer proprement l’enregistrement.

L’implémentation native en C++ permet de contrôler le cycle de vie du pipeline, les erreurs et les propriétés dynamiques. En contrepartie, elle nécessite une gestion explicite des ressources et des états GStreamer.

Les trois branches sont intégrées. La vérification automatique en mode headless a obtenu `OVERALL=PASS`.

## Exécution et vérification du graphe

Le programme appelle l’outil de diagnostic DOT de GStreamer quand il atteint l’état `PLAYING` et que `GST_DEBUG_DUMP_DOT_DIR` désigne un répertoire existant. Le graphe est ainsi extrait du pipeline réellement créé, et non reconstruit manuellement.

```bash
mkdir -p evidence
GST_DEBUG_DUMP_DOT_DIR=evidence ./build/monitor_sender \
  --pattern ball --width 800 --height 450 --fps 10 \
  --port 5102 --output build/test.ts --duration 5 --headless
```

Le DOT généré est conservé dans `evidence/` et peut contenir un horodatage ajouté par GStreamer. Avec Graphviz installé, le graphe DOT complet peut être converti ainsi :

```bash
dot -Tpng "$(ls -t evidence/*-monitor-sender.dot | head -n 1)" \
  -o evidence/pipeline.png
```

Le graphe est rendu directement depuis le DOT, avec les détails de caps et de pads. Il a été capturé en mode headless : le sink de prévisualisation est donc lui aussi un `fakesink`.
