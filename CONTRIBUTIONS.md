# Contributions, collaboration et validation

Ce relevé distingue les travaux attribuables à chaque membre dans l’historique
Git des responsabilités proposées dans `CAHIER_DES_SPECIFICATIONS.md`. Les
responsabilités du cahier sont un plan de répartition ; elles ne suffisent pas,
à elles seules, à prouver qu’un travail ou une revue a été effectué.

## Kokou KOMBEDE — application native et architecture

Les commits de `Magloire07` attribuent à Kokou le socle de l’émetteur natif et
plusieurs évolutions de son pipeline.

- Mise en place de l’interface en ligne de commande de `monitor_sender` et de
  la validation de ses arguments.
- Développement du pipeline vidéo commun, de l’aperçu/headless et de la
  répartition des flux.
- Gestion de la boucle GLib, du bus GStreamer, de la durée, de l’EOS, de
  l’arrêt du pipeline et de la propriété dynamique de l’overlay.
- Rédaction et évolution de la documentation initiale de l’architecture.

**Validation attribuable :** l’historique disponible ne permet pas d’attribuer
à Kokou une exécution précise des tests ou une revue croisée. La validation
finale du système intégré est consignée ci-dessous sous Ounissa.

## Aissatou CISS — automatisation, expérimentation et documentation

Les commits d’`Aissatou28`, ainsi que la PR #1 fusionnée, attribuent à Aissatou
la première livraison des scripts d’automatisation et des éléments de
l’expérience.

- Ajout ou première mise en place de `scripts/build.sh`, `scripts/clean.sh`,
  `scripts/play-recording.sh` et `scripts/verify.sh`.
- Préparation de `scripts/run-experiment.sh`, `experiment.md` et
  `evidence/measurements.csv` pour la comparaison à 5 et 15 FPS.
- Rédaction de la première version du `README.md`.
- Les scripts et documents ont ensuite été repris et complétés lors de
  l’intégration finale.

**Validation attribuable :** les mesures de l’expérience sont consignées dans
`evidence/measurements.csv` et expliquées dans `experiment.md`. L’historique ne
permet pas d’affirmer qu’Aissatou a personnellement exécuté la vérification
finale ni d’identifier une revue croisée effectuée par elle.

## Ounissa SADAOUI — réseau RTP/JPEG, diagnostic et intégration

Les commits d’`ounissaSadaoui`, notamment ceux de la PR #2 fusionnée, attribuent
à Ounissa la branche réseau et une grande partie de l’intégration finale.

- Développement de l’émission RTP/JPEG, de `scripts/receiver.sh` et de la
  correction de dimensions côté récepteur.
- Diagnostic documenté du problème de résolution RTP/JPEG dans
  `debug-report.md`.
- Intégration de la branche d’enregistrement H.264/MPEG-TS dans l’application
  native et adaptation du script de lecture.
- Finalisation de `scripts/sender.sh` et de `scripts/verify.sh`, puis mise à
  jour de l’architecture et du graphe du pipeline.
- Préparation des éléments de validation graphique et de la synthèse de
  vérification.

**Validation consignée :** `debug-report.md` rapporte la réception de 100
images dans un test autonome et de 105 buffers décodés lors d’un test de
l’émetteur natif de 10 secondes, ainsi que l’EOS et l’arrêt à l’état NULL.
`evidence/verification-summary.txt` consigne `OVERALL=PASS` pour la
vérification intégrée.

## Collaboration, tests et revues croisées

- L’historique montre une livraison d’Aissatou fusionnée dans la PR #1, puis
  une intégration finale d’Ounissa fusionnée dans la PR #2. Le code de
  l’émetteur et l’architecture initiale sont attribués à Kokou.
- Les scripts, l’émetteur natif et la documentation ont été repris au cours
  des intégrations successives ; les contributions ne sont donc pas limitées
  à des composants isolés.
- Le cahier prévoit des revues croisées entre les membres. Toutefois, les
  métadonnées des PR #1 et #2 ne consignent pas d’avis de revue formel. Aucune
  revue individuelle n’est donc présentée ici comme réalisée. Si des revues
  orales ou hors GitHub ont eu lieu, leurs auteurs et résultats doivent être
  ajoutés par l’équipe.
- Les tests individuels de Kokou et d’Aissatou ne sont pas attribuables à
  partir des traces disponibles. Les résultats d’intégration attribués à
  Ounissa ne remplacent pas la confirmation de chaque membre qu’il a construit
  et testé le système complet.
