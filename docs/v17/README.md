# Paris à hauteur de drone

[Comparer les 48 vues du jeu](monuments.html) · [Mesures des 33 sites](calage.csv) · [Crédits](../../CREDITS.md)

Cette révision locale d’IKAROS 0.14.0-dev reprend les 25 ensembles monumentaux et les huit ponts qui disposent de modèles individuels dans la carte de Paris. Les deux versions du décor sont photographiées à la même position dans le jeu. Ouvre le fichier HTML dans un navigateur et déplace la ligne de séparation. Les images sont intégrées au fichier.

| Notre-Dame avant | Notre-Dame après |
|---|---|
| ![Façade avant recalage](rosace-avant.webp) | ![Rosace et abat-sons après recalage](rosace-apres.webp) |

## Quatre vols pour voir la différence

| Départ | Commande depuis le dossier du jeu | À observer |
|---|---|---|
| Notre-Dame | `./jouer.sh --paris 2 100 12` | Vise 38 m à l’altimètre Seine, puis remonte entre les deux tours. La rosace et les abat-sons sont modélisés. |
| Musée d’Orsay | `./jouer.sh --paris 2 100 9` | Longe le quai à 34 m. Les deux cadrans en relief ont des aiguilles fixes. |
| Palais Garnier | `./jouer.sh --paris 2 100 14` | Vise la loggia entre 22 et 32 m pour voir les chapiteaux et les fûts rosés. |
| Sacré-Cœur | `./jouer.sh --paris 2 100 15` | Monte au-dessus du parvis et contourne le dôme par l’est. Observe le décalage entre la coupole et le campanile. |

La touche **L** change la lumière. La qualité Élevé active le détail des matériaux. Aucun téléchargement de données ni outil de traitement LiDAR n’est nécessaire pour voler.

## Ce qui vient des relevés

Les grilles MNT et MNH de l’IGN couvrent les 33 sites avec un pas de 1 m en Lambert-93. Les cinq dalles de points bruts de la mission 22LHDKE ne couvrent qu’une partie du centre. Leurs retours de classe bâtiment complètent localement le masque de projection sur dix sites. Il faut trois points par case et un écart inférieur à 4 m avec la surface issue des grilles. Le [relevé par site](../../assets/paris/monuments.json) indique les nombres de pixels concernés, pas des nombres de points laser.

Les [modèles Codriver](https://3d-assets.codriver.io/) conservent leurs passages et leurs façades. Le calage corrige les positions et les profils choisis après comparaison avec les grilles. Les deux niveaux visuels suivent le même recalage. Le niveau proche sert aux collisions. Les ombres de contact sont calculées pendant la préparation de la carte. Les ornements sont simplifiés au loin.

Les orthophotographies IGN échantillonnées à 50 cm apportent couleur et détail aux surfaces supérieures de 30 sites. La texture finale fait 256 × 256 pixels par site. Les zones de végétation, les ombres profondes et les écarts de hauteur sont filtrés. Sur les ponts, seules des variations larges de couleur sont conservées. Pas de vue aérienne projetée sur Notre-Dame en chantier, sur le treillis ajouré de la tour Eiffel ni sur la pointe de l’obélisque. Les trois couches correspondantes sont neutres.

Les vues de rue et les documents d’architecture servent de références pour les formes et les matériaux. Les parements verticaux, les pierres, les vitrages, les métaux et les ornements restent des interprétations. Les images de ces sites ne sont pas redistribuées.

- [Notre-Dame de Paris, plans et élévations](https://www.notredamedeparis.fr/comprendre/architecture/plans/)
- [Musée d’Orsay, vues du bâtiment et des horloges](https://www.epmo-musees.fr/sites/default/files/2025-06/Brochure-location.pdf#page=4)
- [Centre des monuments nationaux, décors sculptés et voûtes de l’Arc](https://www.paris-arc-de-triomphe.fr/enseignants/ressources-pedagogiques/documents/dossier-thematique-les-decors-sculptes-de-l-arc-de-triomphe#page=25)
- [Palais Garnier, façade et loggia](https://www.lelivrescolaire.fr/page/31292148)

Les données IGN, modèles, sources géographiques et licences figurent dans la [notice de Paris](../../assets/paris/NOTICE.txt). Les images et éléments 3D conservent leurs licences respectives.

## Contrôle du calage

Le [comparateur](../../tools/paris_monument_check.py) calcule la hauteur du triangle supérieur au centre de chaque case de 1 m couverte par les deux versions. Il écarte les cases basses du sol et celles hors du profil de hauteur des ponts. Les mesures comparent les deux surfaces aux mêmes grilles IGN utilisées pour le réglage. Elles ne constituent pas une validation indépendante et ne mesurent ni la qualité des façades ni la précision des voûtes.

Sur **240 205 cases communes**, l’écart absolu médian passe de **4,09 à 2,30 m**, la moyenne de **6,90 à 5,05 m**. La moyenne baisse sur 23 sites et reste identique au millimètre publié sur les dix autres. Les sites les plus étendus pèsent davantage dans ces chiffres.

| Site | Médiane avant | Médiane après |
|---|---:|---:|
| Notre-Dame | 14,78 m | 3,27 m |
| Palais des Congrès | 11,40 m | 2,24 m |
| Centre Pompidou | 8,32 m | 2,25 m |
| Grand Palais | 6,20 m | 2,96 m |
| Musée d’Orsay | 4,30 m | 2,75 m |
| Sacré-Cœur | 12,04 m | 8,54 m |
| Invalides | 6,38 m | 6,69 m |

Les dômes et les bâtiments voisins du Sacré-Cœur, les toits de Garnier et les Invalides restent approximatifs. Aux Invalides, à Chaillot et à l’Hôtel de Ville, l’écart moyen baisse mais l’écart médian augmente légèrement. Les scans, les vues aériennes et les états reconstruits peuvent représenter des époques différentes.

## Mesures sur le ThinkPad

Les [six rapports](mesures-780m.csv) identifient la Radeon 780M Graphics avec radeonsi sous Wayland. Les passages de 30 secondes alternent entre Rivoli et la Seine, en 1920 × 1200, profil Élevé, Soleil, MSAA 4× et VSync désactivée. Les valeurs sont les médianes de trois passages par trajet sauf les nombres d’images qui sont cumulés.

| Trajet | FPS de la [série précédente](../v16/mesures-780m-voirie.csv) | FPS actuels | 1 % bas | P99 | Images au-delà de 16,67 ms |
|---|---:|---:|---:|---:|---:|
| Rivoli | 80,40 | 77,94 | 53,71 | 17,47 ms | 215 / 7 005 |
| Seine | 97,22 | 99,26 | 62,71 | 15,04 ms | 20 / 8 933 |

Aucune des 15 938 images ne dépasse 33,33 ms. La première image du secteur Eiffel prend 13,61 ms en médiane. Les deux séries ont été effectuées à des moments différents, elles ne permettent pas d’isoler le coût des nouveaux matériaux. Les deux trajets ne couvrent pas les 33 sites.

Le fichier des monuments et ses textures occupent environ 11,5 Mio de plus sur disque. Le nombre de triangles de proximité passe de 938 088 à 953 114.

## Reproduire les contrôles

Les 48 captures par version sont rendues en 672 × 378 px, même caméra, même lumière et même instant de simulation. Le comparatif utilise le rendu logiciel Mesa sur CPU. Les mesures de la 780M sont réalisées séparément par le [relais matériel](../v16/relais-780m.md).

```bash
cmake --build build --parallel 4 --target all paris_visual
ctest --test-dir build --output-on-failure
EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=true ./build/paris_visual monuments 672 2
```

La préparation hors ligne nécessite l’environnement Python de [Paris](../v10/README.md), laspy avec lazrs pour les points bruts, un compilateur C++20, GLM, OpenMP et les en-têtes et bibliothèques d’Embree 4. Le jeu ne dépend pas d’Embree. Les sources restent dans `.work/paris/data`. La première préparation des points récupère et vérifie les cinq fichiers LAZ, puis met en cache les hauteurs.

```bash
.work/paris/env/bin/python -B tools/paris_fetch.py
.work/paris/env/bin/python -B tools/paris_pack.py --monuments --output .work/paris/controle
.work/paris/env/bin/python -B tools/paris_monument_check.py /chemin/vers/ancienne/seine.ikp \
  --after .work/paris/controle/seine.ikp --output .work/paris/controle/calage.csv
```

L’ancienne archive de référence a pour SHA-256 `594b83eb83f93a8edaac591c84581f51b6f04f63466150a3255dabea9f0ea84a`. Pour installer une reconstruction, conserver ensemble `seine.ikp`, `monuments.ikm` et `monuments.json` dans `assets/paris`. Le reste de la carte est inchangé.
