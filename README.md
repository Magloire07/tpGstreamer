## Quick evaluation

Depuis la racine du dépôt, avec les dépendances décrites à la section
« Prérequis », lancer :

```bash
./scripts/clean.sh
./scripts/build.sh
./scripts/verify.sh
```

La compilation prend généralement moins d'une minute et la vérification environ
15 secondes, selon la machine. La vérification lance un récepteur RTP sans
affichage et un émetteur headless pendant 10 secondes. Elle teste aussi les
arguments, l'enregistrement MPEG-TS, son décodage, l'EOS et l'arrêt de
l'émetteur.

La configuration utilisée est définie dans `config/team.conf` : motif `ball`,
800 × 450, 10 FPS, port UDP 5102, overlay `top-center`, codec réseau JPEG,
conteneur MPEG-TS et durée normale de 60 secondes.

Les résultats de compilation et de vérification se trouvent dans `artifacts/` :
`build.log`, `verification.log`, `verification-summary.txt`, les journaux
séparés de l'émetteur et du récepteur, ainsi que l'enregistrement de test.
Les preuves conservées dans le dépôt sont dans `evidence/`, notamment le
graphe du pipeline, la capture de réception graphique et les mesures de
l'expérience.

Pour essayer manuellement le système après compilation :

```bash
# Terminal 1 : réception RTP graphique
./scripts/receiver.sh

# Terminal 2 : émission avec aperçu graphique local
./scripts/sender.sh
```

Pour lire l'enregistrement après l'exécution de l'émetteur :

```bash
./scripts/play-recording.sh artifacts/recording.ts
```

Les commandes détaillées, les modes headless et les limites sont décrits
ci-dessous.

## Présentation

Ce projet réalise un système de vidéosurveillance simulé avec GStreamer et C++.
Une source vidéo de test est habillée avec les informations de l'équipe, puis
répartie vers trois branches indépendantes : aperçu local, enregistrement
MPEG-TS et transmission RTP/JPEG sur UDP. Un récepteur permet l'affichage ou
le décodage sans affichage. Le projet est conçu pour Linux et peut être évalué
dans GitHub Codespaces.

## Configuration

Les scripts `sender.sh` et `receiver.sh` lisent les paramètres de
`config/team.conf`. L'application native reçoit les paramètres correspondants
en arguments.

| Paramètre | Valeur |
|---|---|
| Motif vidéo | `ball` |
| Résolution | `800 × 450` |
| Fréquence | `10 FPS` |
| Port RTP/UDP | `5102` |
| Position du texte | `top-center` |
| Conteneur d'enregistrement | MPEG-TS (`.ts`) |
| Codec réseau | JPEG |
| Durée normale (`RUNTIME`) | `60 secondes` |

## Prérequis

- Linux, Bash et un compilateur C++ compatible avec C++20.
- CMake et `pkg-config`.
- GStreamer avec les greffons utilisés par les pipelines : plugins base,
  good, bad et ugly, ainsi que libav.
- Un environnement graphique et les greffons vidéo X11 pour l'aperçu et le
  récepteur graphiques. Ils ne sont pas nécessaires en mode headless.

Sur Ubuntu, installer les dépendances avec :

```bash
sudo apt-get update
sudo apt-get install -y \
  build-essential cmake pkg-config \
  libgstreamer1.0-dev \
  libgstreamer-plugins-base1.0-dev \
  gstreamer1.0-tools \
  gstreamer1.0-plugins-base \
  gstreamer1.0-plugins-good \
  gstreamer1.0-plugins-bad \
  gstreamer1.0-plugins-ugly \
  gstreamer1.0-libav \
  gstreamer1.0-x
```

La compilation et les deux exécutions successives de la vérification ont été
validées avec GStreamer 1.20.3 dans l'environnement de travail. Les versions
et la durée d'exécution peuvent varier selon l'environnement.

## Compilation et nettoyage

```bash
./scripts/build.sh
```

CMake configure et compile `build/monitor_sender`. Le journal de compilation
est écrit dans `artifacts/build.log`.

Pour supprimer les sorties générées par la compilation et les tests :

```bash
./scripts/clean.sh
```

Ce script supprime `build/` et `artifacts/`. Il ne supprime pas les preuves
conservées dans `evidence/`.

## Lancement de l'émetteur

Le lancement configuré, avec aperçu graphique, est :

```bash
./scripts/sender.sh
```

Dans un environnement sans affichage graphique :

```bash
./scripts/sender.sh --headless
```

Le script lit `config/team.conf`, envoie le flux vers `127.0.0.1` sur le port
configuré et écrit l'enregistrement dans `artifacts/recording.ts`. La durée
normale est `RUNTIME` (60 secondes dans la configuration actuelle).

L'exécutable natif peut aussi être lancé directement :

```bash
./build/monitor_sender \
  --pattern ball \
  --width 800 \
  --height 450 \
  --fps 10 \
  --port 5102 \
  --output artifacts/test-recording.ts \
  --duration 10 \
  --overlay-position top-center \
  --headless
```

`--headless` remplace le sink d'aperçu par `fakesink`; l'enregistrement et
l'émission RTP restent actifs. L'option `--help` affiche les arguments
acceptés. L'application envoie EOS à l'expiration de `--duration`, traite le
message EOS du bus et arrête le pipeline. Le texte superposé est actualisé et
journalisé toutes les cinq secondes.

Pour utiliser l'aperçu et recevoir le flux dans des fenêtres séparées, lancer
le récepteur dans un terminal puis l'émetteur dans un autre. Les deux scripts
utilisent le port configuré et le récepteur attend le flux jusqu'à son
interruption :

```bash
# Terminal 1
./scripts/receiver.sh

# Terminal 2
./scripts/sender.sh
```

Le mode de réception sans affichage est également disponible :

```bash
./scripts/receiver.sh --test
```

Ce mode décode les images et les envoie vers `fakesink`. Pour arrêter le
récepteur lancé manuellement, utiliser `Ctrl+C`.

## Lecture d'un enregistrement

Lecture graphique :

```bash
./scripts/play-recording.sh artifacts/recording.ts
```

Décodage de contrôle sans fenêtre :

```bash
./scripts/play-recording.sh artifacts/recording.ts --test
```

Le script échoue si le fichier est absent, vide ou si aucun buffer décodé
n'est observé.

## Vérification automatisée

```bash
./scripts/verify.sh
```

La vérification contrôle les dépendances et éléments GStreamer requis, les
fichiers du projet, `--help` et le rejet d'arguments invalides. Elle démarre le
récepteur en mode test, lance l'émetteur headless pour une durée finie, vérifie
des buffers décodés reçus en RTP, l'EOS, le changement dynamique, la création
et le décodage de l'enregistrement ainsi que l'arrêt propre de l'émetteur.
Elle arrête le récepteur lancé par le test, y compris si une étape échoue.

Le résumé et les journaux sont écrits dans `artifacts/`. Les sorties de build
et de test sont ignorées par Git. Une deuxième exécution de la séquence
`clean.sh`, `build.sh`, `verify.sh` ne nécessite pas de nettoyage manuel
supplémentaire.

## Expérience

L'expérience compare la taille d'un enregistrement H.264/MPEG-TS à 5 et
15 FPS, en conservant les autres paramètres. Chaque mesure vise 46 secondes.
Pour la relancer :

```bash
./scripts/run-experiment.sh
```

Le script écrit les enregistrements temporaires dans `artifacts/` et met à
jour `evidence/measurements.csv`. Les résultats et les limites de l'expérience
sont décrits dans `experiment.md`. La relance remplace le contenu précédent du
CSV.

## Documentation et preuves

- `architecture.md` décrit les éléments, les branches, les caps et la
  réception.
- `debug-report.md` présente le diagnostic du problème de dimensions RTP/JPEG.
- `experiment.md` décrit la méthode, les résultats et les limites de
  l'expérience.
- `CONTRIBUTIONS.md` décrit les contributions consignées dans le dépôt.
- `AI_USAGE.md` présente l'usage d'IA déclaré et la validation humaine
  documentée.
- `evidence/pipeline.png` est le rendu du graphe du pipeline.
- `evidence/rtp-graphical-validation.png` documente la réception graphique.
- `evidence/measurements.csv` contient les mesures de l'expérience.

## Limites connues

- L'émetteur envoie actuellement vers `127.0.0.1` : le transport est configuré
  pour une réception locale, et non pour une destination réseau distante.
- L'aperçu de l'émetteur et le mode graphique du récepteur nécessitent un
  environnement graphique; utiliser les options headless ou test pour une
  exécution sans affichage.
- La vérification automatise le décodage et la réception, mais ne remplace pas
  l'inspection visuelle de l'image ni une mesure de qualité ou de perte réseau.
- L'expérience ne comporte qu'une mesure par fréquence et ne mesure ni la
  consommation CPU ni la qualité visuelle. Les résultats peuvent varier avec
  la version de GStreamer, les greffons et l'environnement d'exécution.

## Équipe

- **Kokou KOMBEDE** : application C++ et architecture.
- **Ounissa SADAOUI** : transmission RTP/UDP, réception et diagnostic.
- **Aissatou CISS** : enregistrement, automatisation, expérimentation et
  documentation.

Le détail consigné des contributions et de la validation humaine figure dans
`CONTRIBUTIONS.md` et `AI_USAGE.md`.
