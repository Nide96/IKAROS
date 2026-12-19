# Les toits de Paris · IKAROS 0.13.0-dev

[Essayer la carte](#essayer-la-carte) · [Vérification des hauteurs](#vérification-des-hauteurs) · [Place Vendôme](paris-vendome.png) · [Sources et licences](../../assets/paris/NOTICE.txt)

## Avant et après

À 30 m, suis la ligne des toits au-dessus des arcades de Rivoli. À 100 m, observe les cours intérieures et les ailes basses en direction de la place Vendôme. Clique sur une image pour l’ouvrir en pleine résolution.

| 0.12.0 · Avant | 0.13.0-dev · Après |
|:---:|:---:|
| [![Rivoli à 30 m avec les anciennes toitures](avant-rivoli-30.png)](avant-rivoli-30.png) | [![Rivoli à 30 m avec les pans reconstruits](paris-rivoli-30.png)](paris-rivoli-30.png) |
| [![Rivoli à 100 m avant la reconstruction](avant-rivoli-100.png)](avant-rivoli-100.png) | [![Rivoli à 100 m avec les cours et la colonne Vendôme](paris-rivoli-100.png)](paris-rivoli-100.png) |

| Autres vues | 0.12.0 | 0.13.0-dev |
|---|---|---|
| Les arcades à 3 m | [Avant](avant-rivoli-03.png) | [Après](paris-rivoli-03.png) |
| Rue du Louvre | [Avant](avant-louvre-ouest.png) | [Après](paris-louvre-ouest.png) |
| Châtelet à l’heure bleue | [Avant](avant-chatelet-bleu.png) | [Après](paris-chatelet-bleu.png) |
| Des Tuileries vers le Louvre | [Avant](avant-tuileries.png) | [Après](paris-tuileries.png) |

Pour faire glisser la séparation entre les deux versions, ouvre [comparatif.html](comparatif.html) dans un navigateur depuis ta copie du dépôt. Les treize PNG doivent rester dans le même dossier que la page.

## Essayer la carte

Depuis le dossier du jeu, lance `./jouer.sh --paris 2 100 17`. Décolle avec **Espace**, longe les arcades, puis monte jusqu’à **35 à 45 m sur l’indicateur ALT. SEINE**. Tourne à droite vers la colonne Vendôme. Les départs **18** et **19** donnent sur la rue du Louvre et Rivoli côté Châtelet. **L** change l’éclairage en qualité Élevé.

Les trois vues de Rivoli sont prises à 3, 30 et 100 m **au-dessus de la rue**. À cet endroit, le sol se trouve environ 6,6 m au-dessus du niveau de référence de la Seine. En vol, le compteur indique donc environ 36,6 m pour la vue à 30 m.

## Ce qui a changé

- **Toits et cours.** Sur 4 556 emprises de la BD TOPO, 4 081 reconstructions passent les contrôles de densité, de continuité des murs et de surface. Le jeu en utilise 4 001, avec 271 963 triangles de toiture. Les autres bâtiments conservent leur représentation précédente ou un modèle spécifique. Le palais du Louvre garde notamment sa maquette.
- **Vol au ras des toits.** Les façades rejoignent chaque pan à sa hauteur. Le rendu et les collisions partagent ces triangles. Les essais vérifient le posé sur une aile basse, le refus sur un pan raide, le passage dans une cour, les galeries de Rivoli et la colonne Vendôme.
- **Façades.** Les 72 projections existantes couvrent 58 immeubles, dont 54 reçoivent une toiture reconstruite. Les fenêtres des combles, les finitions en zinc et les ornements restent estimés. Les photos datent de 2025 et le survol LiDAR de 2023.
- **Rivoli.** Le tracé des trottoirs et neuf traversées côté Tuileries reprennent le plan de voirie de la Ville de Paris. Les bordures sont un effet visuel. La chaussée sèche réfléchit moins la lumière.
- **Place Vendôme.** Le nuage de points donne la position et le profil de la colonne. Le décor en spirale, la statue et les grilles sont des modèles simplifiés.

## Vérification des hauteurs

Le [programme de mesure](../../tools/paris_accuracy.py) lance des rayons verticaux sur la géométrie de collision. Il suit une grille de 3 m, à plus de 1,5 m des bords des emprises et des cours. Les deux cartes sont mesurées aux 115 323 mêmes positions, y compris dans les zones où le jeu a conservé l’ancien modèle.

| Écart absolu avec la grille IGN | 0.12.0 | 0.13.0-dev |
|---|---:|---:|
| Médiane | 2,918 m | 0,218 m |
| 90ᵉ centile | 9,507 m | 4,930 m |
| Points à moins de 1 m | 21 284 | 83 904 |
| Points à plus de 3 m | 56 379 | 18 202 |

La référence additionne le modèle numérique de terrain et le modèle numérique de hauteur de l’IGN, puis soustrait 26,9 m pour retrouver le repère du jeu. Ces données et les toitures utilisent des relevés apparentés. Le résultat mesure la cohérence interne de cette zone. Il ne garantit aucune précision sur le terrain.

### Où vérifier la géométrie en priorité

Le [relevé des écarts](points-a-verifier.csv) isole 1 244 points où l’écart augmente de plus de 3 m. Pour 725 d’entre eux, le nuage brut contient au moins quatre retours classés « bâtiment » dans un rayon horizontal de 60 cm. La comparaison à leur hauteur médiane retrouve une dégradation de plus de 3 m pour 433 points sur 292 emprises. Ce sont des positions à examiner sur place dans le simulateur. Une lucarne ou le bord d’un étage en retrait peuvent suffire à changer la mesure.

Filtre la dernière colonne sur **oui** pour retrouver ces 433 positions. Une cellule vide signale trop peu de points laser. Le fichier indique la clé de l’emprise BD TOPO, les coordonnées horizontales `x` et `z` dans le repère du jeu et les altitudes en mètres au-dessus de la Seine. Données dérivées de l’IGN, [Licence Ouverte 2.0](../../assets/paris/NOTICE.txt).

## Contrôle en jeu

Les 15 suites CTest, le démarrage SDL hors écran et les 18 séquences de vol du film passent. Le parcours de Paris comprend les 19 départs, une traversée de 6,8 km et trois passages à Iéna avec des vents différents.

Le comparatif montre les captures brutes OpenGL en 1 440 × 810, qualité Élevé à 100 %, sur Mesa llvmpipe. Pour chaque paire, les paramètres de caméra et d’éclairage sont identiques. La vue de la colonne est disponible uniquement dans la nouvelle version.

Le [test de stabilité](../../tools/paris_stability.py) compare cinq positions espacées de 2 cm et une répétition de la dernière image à temps figé, en 800 × 450. À l’arrêt, aucun pixel ne change sur les cinq sites dans les deux versions. En translation, la part des pixels variant de plus de 16 niveaux sur un canal passe de 2,985 % à 2,981 % sur Rivoli et de 0,146 % à 0,156 % au Louvre. Cette mesure inclut le mouvement normal de la scène. Le scintillement et le débit d’images en vol sur Radeon 780M restent à vérifier.

## Reproduire les contrôles

Les archives sont prêtes à jouer hors ligne. Les commandes suivantes s’exécutent à la racine du dépôt. Les deux dernières produisent des images dans `captures/`.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
sha256sum -c docs/v15/SHA256SUMS
cmake --build build --parallel 3 --target all ikaros_tour paris_visual
ctest --test-dir build --output-on-failure
./build/ikaros_tour --verifier
EGL_PLATFORM=surfaceless ./build/paris_visual roofs 1440 2
EGL_PLATFORM=surfaceless ./build/paris_visual stability 800 2
```

Le contrôle des hauteurs requiert les données IGN en cache et l’environnement Python du [guide de préparation](../v09/README.md). Le premier argument désigne un dossier contenant les anciennes archives dans `assets/paris/`. Remplace ce chemin par celui de ta copie de la version 0.12.0. Sans argument, le programme mesure la carte installée seule.

```bash
.work/paris/env/bin/python -B tools/paris_accuracy.py .work/rivoli/before .
```

Pour refaire le relevé détaillé, ajoute `--review points-a-verifier.csv` à cette commande. Cette option lit les cinq dalles LAZ dans `.work/paris/data/lidar/` avec les modules Python `laspy` et `lazrs`.

## Régénérer les secteurs

Travaille sur une copie pour conserver les archives jouables. Le [préparateur](../../tools/paris_pack.py) utilise le relevé intermédiaire [roofs.json.gz](../../assets/paris/roofs.json.gz) fourni dans le dépôt. Conserve les trois parties de `metro.iks` ensemble. Pour reconstruire les secteurs avec le même relevé, suis aussi les [instructions de préparation des façades](../v10/README.md).

```bash
.work/paris/env/bin/python -B tools/paris_fetch.py
.work/paris/env/bin/python -B tools/paris_pack.py
```

Pour refaire également le relevé, exécute la commande suivante **entre** les deux commandes précédentes. [Roofer 1.0.0](https://github.com/3DBAG/roofer/releases/tag/v1.0.0) s’exécute séparément, uniquement pendant cette préparation.

```bash
.work/paris/env/bin/python -B tools/paris_lidar.py --roofer /chemin/vers/roofer
```

Le [script de reconstruction](../../tools/paris_lidar.py) vérifie les empreintes des cinq dalles LiDAR HD, prépare les contours en Lambert-93, puis traite les solides CityJSON en niveau de détail 2.2. Les données géographiques évoluent. Si le contour d’un bâtiment a changé, le préparateur signale que le relevé doit être recalculé. Un changement de façade photographiée demande aussi de vérifier la projection.
