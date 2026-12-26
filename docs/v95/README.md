# Paris 9ᵉ · Inspection visuelle du 26 décembre 2026

[Points à vérifier](alertes-9.csv) · [Axes](axes-9.json) · [Générateur de l’atlas](atlas.py) · [Générateur du carnet](carnet.py)

Relevé de la carte locale après [le chantier précédent](../v94/README.md), 54 109 blocs. Aucun changement de carte, de jeu ou de version. Les numéros 01 à 29 désignent des sites retenus à l’image. Les numéros 30 à 33 attendent une vérification. Le 34, visible depuis le 9ᵉ, est dans le 8ᵉ. Chaque fiche porte sur un lieu, parfois avec plusieurs défauts.

## Ordre de reprise proposé

| Sites | Pourquoi y retourner |
|---|---|
| 01 à 05 | Reprendre les creux devant les Galeries Lafayette et La Cigale puis les rampes ouest de Garnier, la cité Charles-Godon et les culées de Bellefond. Garder les deux étages de circulation de Bellefond. |
| 06 à 09 | Vérifier les accès au Havre, à Coquatrix et Jouvet, à Collin et à Briare. Les voies débouchent sur du bâti. Documenter les droits de passage, les seuils et les couvertures avant toute ouverture. |
| 10 à 12 | Recaler les vitrines près de Grévin et rue de Douai. Au square d’Anvers, reprendre la porte, le trottoir est proche du niveau IGN. |
| 13 à 29 | Raccords, rues piétonnes, façades et repères dont Gavarni, Édouard VII, Pigalle, Moncey, le Printemps et trois théâtres. Aux accès du parking Haussmann et du métro vers Barbès, restituer la transition avant de décider du relief. |
| 30 à 34 | Passage E/9, réverbère rue Scribe, deux soubassements à confirmer et escalier Paul-Ricard hors secteur. |

Les cercles sur les premières vues situent la zone à regarder. L’atlas permet de masquer le cercle, d’ouvrir les contrechamps et de sélectionner n’importe quel cadrage. Le point blanc et son trait représentent la caméra et sa direction. Les positions des sites sont distinctes de celles des caméras. Les coordonnées X et Z sont en mètres, vers l’est et le sud respectivement. Lambert-93 utilise E = 647900 + X, N = 6862100 − Z. Y est relatif au zéro du jeu, à 26,90 m IGN69. Les numéros des blocs restent propres à cette carte.

## Captures vérifiées

Trois séries hors écran du moteur Vulkan, sous Wayland sur AMD Radeon 780M Graphics (RADV PHOENIX). Profil Extrême à 110 %, rendu interne 2112 × 1320, sortie 1920 × 1200, TAA et MSAA 4×, circulation active. Chaque série comprend des poses fixes du moteur. Il ne s’agit pas d’un parcours continu chronométré. Les deux clips standard du relais sont exclus du relevé. Les cadrages habituels de [quarter_views.txt](../../src/gpu/quarter_views.txt) ont été rétablis à l’identique.

| Poses | Dossier de référence pour reproduire les comparaisons |
|---|---|
| [146 vues](vues-9.txt) | quartiers-paris-1798284148721 |
| [43 contrechamps](contrechamps-9.txt) | quartiers-paris-1798284324779 |
| [28 vues du relief](relief-9.txt) | quartiers-paris-1798284465046 |

Pour chaque ligne, le nom est suivi de la caméra XYZ, de la cible XYZ et du champ vertical en degrés. Les vues mêlent survols et perspectives en vol rasant. Des arbres ou toits masquent certains axes. Le relevé n’est pas exhaustif.

[Contrôle des verrières](reflets.csv) sur 96 images supplémentaires. Trois petites rotations de 16 images chacune, rejouées en deux modes. Sur les trois angles, le résidu moyen de luminance après recalage diminue en mode blend par rapport à mask. Jouffroy passe de 0,799 à 0,666, son extrémité nord de 0,661 à 0,537 et Verdeau de 1,119 à 0,981. La comparaison porte sur la zone centrale de l’image, avec le [protocole précédent](../v94/scintillement.py). Un reflet mobile ou un acteur peut contribuer au résidu. Cela ne garantit pas la disparition de tout scintillement.

## Comment interpréter le relevé

- [76 alertes brutes](alertes-9.csv) sur 15 891 stations complètes. [Échantillonnage](../v88/releve.py) restreint à la relation OSM 9537, 2,178 km². Les [mesures CPU](../v88/sonde.cpp) comparent les niveaux à un mètre devant et derrière la station, puis à deux mètres à gauche et à droite du centre. Seuils de 30 cm dans l’axe et 45 cm de côté. Le contrôle teste aussi un trajet de deux mètres à 1,80 m du sol.
- [Identification des contacts](../v90/sonde.cpp) sur les mêmes points. 35 contacts de structure, 10 d’arbre, 2 de sol et 1 de détail, plus 28 écarts de niveau sans contact. Les passages du Havre et Briare regroupent respectivement 27 et 19 signaux. Les totaux ne s’additionnent ni aux sites illustrés, ni aux chiffres des quatre arrondissements du relevé précédent.
- Une grille complémentaire du sol nu au pas d’un mètre et des visées sur les triangles ont guidé le choix des contrechamps. Un écart entre une médiane LiDAR et le jeu ne donne pas la profondeur d’un trou. Les retours comprennent parfois des surfaces superposées. Reprendre des coupes et des photographies de rue datées avant de modifier le bâti. Aucun nouveau relevé photographique de terrain pour cette inspection.
- Fond et limites © contributeurs OpenStreetMap, ODbL 1.0, extrait local `.work/phase3-023/furniture/paris.osm.pbf`. LiDAR HD IGN, Licence Ouverte 2.0, dalles locales sous `.work/paris100/lidar`. Images du simulateur. [Crédits](../../CREDITS.md).

## Reconstruire les documents localement

À la racine du dépôt, avec les rapports, les captures et le fond de plan de [fond.py](../v92/fond.py). La source des fiches est [reperes.txt](reperes.txt). Les images intégrées sont réduites pour la consultation. Le CSV indique le chemin du PNG original de chaque première vue.

```sh
py=python3
export PYTHONPATH="tools${PYTHONPATH:+:$PYTHONPATH}"
"$py" docs/v95/atlas.py .work/verre94/base.json
node docs/v95/planche.cjs
rsvg-convert -o captures/paris95/Paris-9-priorites.png .work/audit9/priorites.svg
MAGICK_THREAD_LIMIT=1 "$py" docs/v95/carnet.py
"$py" docs/v95/reflets.py
```

Le script de planche contrôle les sélections et les références d’images de l’atlas sur un DOM simulé. Le PDF sert aussi à consulter les fiches sans navigateur.
