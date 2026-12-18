# Val d’Or • 17 décembre 2026

Les vues sont des captures du jeu en OpenGL, calculées sur CPU avec Mesa llvmpipe via EGL. La galerie comporte 27 vues. Les captures 24 et 25 montrent Équilibré et Éco. Les autres utilisent Élevé. Les vues 21 à 23 emploient une pose fixe près d’un ponton. Les vues 26 et 27 figent le vol automatique. La galerie « avant » provient de la révision 6eb6761.

Pour comparer les deux galeries de même résolution avec un curseur dans un navigateur local, exécuter `python3 tools/comparer.py chemin-avant/captures chemin-apres/captures captures/Avant-apres.html`. Les PNG sont intégrés sans réencodage de l’image. Les fichiers d’origine et la logique des boutons et du curseur ont été contrôlés sous Node avec des éléments d’interface simulés. Le navigateur hors écran n’a pas pu démarrer dans cette session.

## Trois passages sur CPU

Une exécution par variante dans un dossier de données isolé, sans session graphique interactive. Le parcours de démonstration emploie la physique indépendante à 480 Hz. La mesure commence après deux secondes. L’écran SDL hors écran mesure 1 024 × 768 et l’image interne 870 × 652, en profil Équilibré. Chaque série complète est limitée à un seul passage et les charges de la machine peuvent varier. Les chiffres ci-dessous décrivent ce contexte logiciel uniquement. Le GPU du ThinkPad reste à caractériser.

| Version de rendu | Trames | Moyenne en FPS | 1 % bas en FPS | p95 en ms |
|---|---:|---:|---:|---:|
| 6eb6761 | 363 | 13,841 | 12,018 | 78,121 |
| Nouveaux matériaux et tuiles, avant optimisation de la profondeur | 334 | 12,731 | 11,193 | 84,038 |
| Ciel après la géométrie opaque et découpe au niveau du lac | 391 | 14,916 | 12,350 | 72,312 |

Les exports `llvmpipe-*.txt` contiennent les mesures. Les fichiers CSV sont les durées par image des première et dernière passes. Le réglage de profondeur de champ du mode Photo a été ajusté ensuite, hors du chemin du benchmark.

## Géométrie

Sur la vue 06, avant filtrage du relief, les deux maillages comportent 401 408 et 119 072 triangles. Après filtrage, le rendu principal en soumet 146 706, le miroir 50 820. La baisse de 62,05 % concerne les triangles de terrain envoyés à OpenGL sur cette vue. Les temps de trame dépendent aussi de la forêt, de l’eau, des pixels ombrés et des traitements de l’image.

La comparaison intermédiaire avec et sans filtrage des tuiles donne des PNG identiques à 1 280 × 800 sur les vues 06, 07 et 09. Sur la vue du menu, huit pixels changent d’une unité de couleur au maximum. Le test `alpine` vérifie la couverture de chaque cellule de la grille, les volumes englobants et cinq orientations de caméra en vue directe et réfléchie.

## Commandes et intégrité du vol

La manette virtuelle SDL a servi à la validation de la reprise du pilotage par événement et par scrutation. Le contrôle complémentaire a testé le clic du pavé, le cadrage, le choix de scène, la lumière, le déclenchement et le retour au neutre. La DualSense physique en USB et Bluetooth reste à essayer. Les cinq suites de tests, la navigation SDL et la galerie de 800 pixels ont aussi été exécutées sous AddressSanitizer et UBSan avec la détection des fuites désactivée.
