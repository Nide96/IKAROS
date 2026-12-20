# Paris au ras du sol

[Comparer les 21 vues du jeu](relief.html) · [Mesures de voirie](sol.csv) · [Profils des ponts](ponts.csv) · [Sources et crédits](../../assets/paris/NOTICE.txt)

IKAROS 0.14.0-dev, révision locale du 20 décembre 2026. Pour utiliser le comparatif hors ligne, télécharger le fichier HTML et l’ouvrir dans un navigateur. Les deux images sont intégrées pour chaque vue. Faire glisser le curseur ou utiliser les touches fléchées.

| Rue Pierre Semard avant | Même caméra après correction |
|---|---|
| ![La rue remonte vers le tablier](semard-avant.webp) | ![Passage sous Bellefond entre les escaliers](semard-apres.webp) |

## Où voler

| Secteur | À observer |
|---|---|
| Rue Pierre Semard | La chaussée reste 7,46 m sous la surface du pont de Bellefond. Les escaliers encadrent la rue. |
| Rue Dareau et rue de la Santé | Passer sous le pont ferroviaire ou sous le métro aérien. Les appuis et les tabliers ont leurs propres collisions. |
| Rue Boursault | Longer la tranchée ferroviaire. À un point de contrôle, le sol est passé de 19,84 à 26,00 m pour une référence IGN à 25,96 m. |
| Place Valhubert et avenue de Friedland | Suivre les carrefours au ras de la chaussée. Les trous du modèle de terrain sont comblés à partir des bords stables. |
| Pont Neuf et Grenelle | Suivre le quai bas sous l’ouvrage, puis survoler le même endroit par le haut. |
| Pont de la Concorde et Rouelle | Observer les raccords du premier et la courbe ferroviaire du second. |

Les hauteurs du jeu sont exprimées au-dessus de la Seine. L’origine horizontale correspond à X 647 900 et Y 6 862 100 en Lambert-93. L’axe Z du jeu pointe vers le sud. Ajouter 26,90 m à la hauteur du jeu pour retrouver la référence altimétrique utilisée lors de la préparation.

## Comment les bosses ont été recherchées

Les 64 dalles de terrain LiDAR HD de l’IGN couvrent le carré de 8 192 m de côté. Le relief a été comparé aux axes 3D de la BD TOPO, aux orthophotographies IGN et, sur les ouvrages, au modèle numérique de hauteur. Les cinq dalles LAZ de la mission 22LHDKE ont fourni 25 471 894 retours classés sol pour le contrôle complémentaire du centre. Leurs empreintes SHA-256 sont vérifiées avant lecture. Ailleurs, le contrôle repose sur les grilles IGN. Les [références des dalles](../../tools/paris_lidar.py) et la [notice](../../assets/paris/NOTICE.txt) précisent les sources, les millésimes et les licences.

Sur le disque de vol de 4 km de rayon, 1 126 427 positions ont été sondées tous les mètres sur 16 423 tronçons de surface. Une bosse ou un creux se mesure par la différence entre le centre et la hauteur moyenne de ses deux voisins sur le même tronçon. Une pente régulière ne déclenche donc aucune alerte. Les voisins sont distants de 4 ou 8 m du centre. Le filtre retient les profils dont le même écart reste inférieur à 10 cm dans le modèle numérique de terrain (MNT), à 15 cm dans la BD TOPO, avec des hauteurs concordantes à 1,50 m près aux trois positions.

| Contrôle | Positions | Écarts supérieurs à 50 cm avant | Après | Nouveaux dépassements inclus dans le total après |
|---|---:|---:|---:|---:|
| Profil régulier à ±4 m | 902 584 | 2 822 | 9 | 4 |
| Profil régulier à ±8 m | 769 786 | 4 732 | 27 | 19 |
| Altitude de la route comparée au MNT positif | 1 126 373 | 10 690 | 1 918 | 1 030 |
| Altitude comparée aux retours sol stables | 112 165 | 586 | 188 | 83 |
| Même contrôle avec concordance MNT et voirie | 100 885 | 263 | 26 | 17 |

Chaque ligne compte des **positions**. Un défaut peut couvrir plusieurs positions et apparaître dans plusieurs contrôles. Les deux premières lignes mesurent la forme de la chaussée. Les trois autres mesurent son altitude. Un retour sol stable exige au moins trois points dans une case de 1 m et un écart type inférieur à 8 cm. Le dernier contrôle exige aussi un écart de moins de 10 cm avec le MNT et de 1,50 m avec la BD TOPO. Les sources servant également au calage, ces résultats quantifient la cohérence du jeu avec les données disponibles.

**Les neuf alertes à ±4 m ont été réexaminées.** Quatre sur Bellefond et une à Sully portent sur le terrain sous le tablier. En incluant l’ouvrage, leurs écarts à la corde restent inférieurs à 6 cm. Les quatre autres sur trois voies secondaires restent incertaines. Des bâtiments surplombent une voie, et les deux autres présentent des ruptures de niveau. Les données disponibles ne justifient pas de les aplanir davantage. Les [points à revoir](controle.csv) sont exprimés dans le repère du jeu.

Sur toute la surface commune des deux maillages dans le disque de vol, 48 971 442 centres de pixels de 1 m ont une hauteur MNT positive et une intersection avec les deux versions du terrain. Le nombre d’écarts absolus supérieurs à 50 cm passe de 1 824 936 à 494 393. Cela inclut les bâtiments, les berges et les surfaces modélisées à plusieurs niveaux. Cet indicateur ne représente pas un nombre de bosses visibles.

## Ce qui a changé

- Le [maillage adaptatif](../../tools/paris_relief.py) échantillonne les centres des pixels et resserre la maille jusqu’à 1 m aux ruptures de pente. Le sol conserve les grandes pentes et les niveaux des quais. Le test des raccords compare les coordonnées des deux extrémités de chacune des 255 876 arêtes partagées à sec.
- Les [passages inférieurs](../../tools/paris_passages.py) séparent le terrain de la structure porteuse. Leurs 75 trajectoires de 32 m couvrent cinq déports latéraux et cinq hauteurs sur trois sites. Les collisions des tabliers sont aussi testées à la verticale.
- Les [11 traversées de la Seine](../../tools/paris_bridge_levels.py) ont été contrôlées avec 35 trajets sous les tabliers. Sur les dix axes rectilignes, trois profils par pont à intervalles de 25 cm donnent 5 752 stations. L’écart absolu moyen entre les médianes de ces trois voies et les médianes des hauteurs IGN passe de 64 à 9,4 cm. Les douze marches de plus de 50 cm sur l’axe central ont disparu. Rouelle suit un tracé courbe, traité séparément.
- Les points de départ du Pont Neuf et de l’île aux Cygnes ont été déplacés d’environ 21 cm chacun pour que les quatre patins reposent sur le sol. Les 19 départs, la traversée de 6,8 km et les trois vols avec différents vents ont été rejoués.

Les parties cachées sous les ouvrages restent interpolées. Les ferronneries, marches et appuis sont des reconstitutions. Les mesures ne constituent ni un relevé de gabarit ni une garantie de conformité à l’état actuel des rues.

## Reproduire les contrôles

Le comparatif contient 21 couples de captures issus du jeu avec le même cadrage, le même éclairage et le même instant de simulation. Les captures utilisent le rendu logiciel Mesa sur CPU. Les mesures de la 780M sont réalisées séparément par le [relais matériel](../v16/relais-780m.md).

Depuis la racine du dépôt, ces commandes rejouent les tests de collision et les vérifications des dalles. La dernière génère les prises de vue dans le répertoire local `captures`.

```sh
cmake --build build --parallel 4 --target paris_test paris_assets_test paris_visual
ctest --test-dir build -R '^paris(_assets)?$' --output-on-failure
EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=true build/paris_visual relief 672 2 docs/v18/cameras.txt
```

Le contrôle des altitudes nécessite les [données IGN et l’environnement de préparation de Paris](../v10/README.md), un compilateur C++20, GLM et zlib. Pour le contrôle facultatif des cinq dalles brutes, ajouter laspy et lazrs. Conserver les parties de chaque carte et son fichier de lampadaires ensemble. La première archive ci-dessous est la copie locale avant correction. Sur une autre machine, adapter ce chemin à la version à comparer.

```sh
PYTHONPATH=.work/rivoli/pkg .work/paris/env/bin/python tools/paris_ground_check.py \
    .work/paris/avant-relief-20261220/metro.iks assets/paris/metro.iks \
    --laz --output .work/paris/sol.csv --review .work/paris/points.csv
```

Les [empreintes de cette carte](SHA256SUMS) remplacent celles de la version des monuments pour les archives modifiées. Les résultats des comparatifs précédents restent associés à leur ancienne carte.

## Performances sur le ThinkPad

Les [six rapports](mesures-780m.csv) identifient le rendu OpenGL AMD Radeon 780M Graphics avec radeonsi sous Wayland. Les deux parcours alternent trois fois, en 1 920 × 1 200, profil Élevé, Soleil, MSAA 4×, VSync désactivée. Les FPS, le 1 % bas et le P99 sont les médianes de chaque série. Les dépassements sont les totaux des trois passages.

| Parcours | FPS sur la [carte précédente](../v17/mesures-780m.csv) | FPS sur cette carte | 1 % bas | P99 | Images au-delà de 16,67 ms | Au-delà de 33,33 ms |
|---|---:|---:|---:|---:|---:|---:|
| Rivoli | 77,94 | 83,18 | 60,35 | 15,72 ms | 16 / 7503 | 0 |
| Seine | 99,26 | 104,08 | 66,05 | 14,33 ms | 8 / 9342 | 0 |

Ces parcours mesurent Rivoli et la Seine. Ils ne couvrent pas toute la carte. La variation entre sessions dépend aussi des conditions de mesure, de la fréquence et de la charge de la machine.
