# Contributions au projet GStreamer

## 1. Présentation de l'équipe

Nous avons réalisé ce projet en groupe de trois :

- Kokou KOMBEDE
- Ounissa SADAOUI
- Aissatou CISS

Nous avons réparti les tâches dès le début afin de pouvoir avancer sur différentes parties du système en parallèle.

Chaque membre avait une partie principale, mais certaines fonctionnalités ont nécessité de reprendre et de compléter le travail des autres au moment de l'intégration.

## 2. Kokou KOMBEDE — Application C++ et architecture

Kokou s'est principalement occupé du développement de l'application native `monitor_sender` et de l'architecture du système.

Ses principales contributions sont :

- Mise en place du programme C++.
- Développement et validation des arguments en ligne de commande.
- Création de la source vidéo et du traitement commun.
- Mise en place du `tee` et des différentes branches du pipeline.
- Gestion de l'aperçu local et du mode headless.
- Gestion de la boucle GLib et des messages du bus GStreamer.
- Gestion des erreurs, de la durée d'exécution et de l'arrêt avec EOS.
- Mise en place du changement dynamique d'une propriété vidéo.
- Rédaction des premières explications de l'architecture du pipeline.

Son travail a constitué la base de l'application sur laquelle les autres fonctionnalités ont été intégrées.

## 3. Ounissa SADAOUI — Transmission réseau et diagnostic

Ounissa s'est principalement occupée de la transmission et de la réception du flux vidéo avec RTP/UDP.

Ses principales contributions sont :

- Développement de la transmission vidéo en RTP/JPEG.
- Création du script `receiver.sh`.
- Mise en place des modes graphique et sans affichage du récepteur.
- Vérification de la réception et du décodage des images.
- Recherche et correction d'un problème de résolution sur le flux RTP/JPEG.
- Rédaction du rapport `debug-report.md`.
- Intégration de la branche réseau dans l'application C++.

Ounissa a également participé à l'intégration finale du projet. Elle a notamment complété la branche d'enregistrement H.264/MPEG-TS, adapté les scripts de lecture et de vérification et mis à jour certains documents techniques.

Elle a effectué les derniers tests d'intégration documentés, notamment sur la réception réseau, l'enregistrement, l'EOS et l'arrêt du programme.

## 4. Aissatou CISS — Enregistrement, automatisation et expérimentation

Je me suis principalement occupée des scripts d'automatisation, des premiers tests d'enregistrement et de l'expérimentation.

J'ai commencé par développer les scripts suivants :

- `build.sh` pour compiler automatiquement l'application avec CMake.
- `clean.sh` pour supprimer les fichiers générés.
- `play-recording.sh` pour lire les enregistrements MPEG-TS.
- `verify.sh` pour mettre en place les premiers tests automatiques.

J'ai ensuite testé séparément la création d'un enregistrement MPEG-TS avec GStreamer, en utilisant les éléments `x264enc`, `h264parse` et `mpegtsmux`.

J'ai vérifié que le fichier était bien créé, puis qu'il pouvait être décodé jusqu'à la fin sans interface graphique.

Pour la partie expérimentale, j'ai :

- Développé `scripts/run-experiment.sh`.
- Comparé deux enregistrements à 5 et 15 FPS.
- Mesuré leur durée et leur taille.
- Enregistré les résultats dans `evidence/measurements.csv`.
- Rédigé le rapport `experiment.md`.

J'ai également rédigé la première version du `README.md` pour expliquer la compilation, l'utilisation des scripts et les tests du projet.

Les scripts ont ensuite été repris et complétés lors de l'intégration finale, notamment pour prendre en compte la réception réseau et les vérifications complètes.

## 5. Travail réalisé en commun

Même si nous avions chacun nos responsabilités, le système devait fonctionner comme un ensemble.

Le travail d'intégration a notamment consisté à réunir :

- L'application native et le pipeline principal.
- La branche d'enregistrement MPEG-TS.
- La transmission et la réception RTP/JPEG.
- Les scripts de lancement et de vérification.
- La documentation et les preuves de fonctionnement.

Les différentes parties ont été ajoutées progressivement au dépôt GitHub, notamment à travers les branches individuelles et les Pull Requests.

Les scripts et les documents ont évolué au fur et à mesure que les fonctionnalités étaient intégrées.

## 6. Tests et validations

### Application native

Le programme `monitor_sender` a été compilé et les principales fonctions de gestion du pipeline ont été mises en place : arguments, mode headless, gestion des états, EOS et arrêt automatique.

### Enregistrement et expérimentation

Aissatou a réalisé les tests suivants :

- Compilation du projet avec `build.sh`.
- Vérification de l'aide et du rejet des arguments invalides.
- Lancement de l'émetteur en mode headless.
- Création d'un enregistrement MPEG-TS indépendant.
- Vérification du décodage de cet enregistrement.
- Comparaison de fichiers vidéo à 5 et 15 FPS.

### Transmission et intégration

Ounissa a réalisé des tests sur la réception du flux RTP/JPEG, la correction des dimensions vidéo et le fonctionnement de l'émetteur natif.

Les résultats sont détaillés dans `debug-report.md`.

La dernière vérification intégrée enregistrée dans `evidence/verification-summary.txt` contient 19 contrôles réussis, avec le résultat final `OVERALL=PASS`.

## 7. Relecture et validation finale

La répartition prévoyait une relecture des principales parties par les autres membres.

Les composants concernés sont :

- L'application C++ et l'architecture.
- La transmission et la réception réseau.
- L'enregistrement et les scripts d'automatisation.
- Les rapports et la documentation.
