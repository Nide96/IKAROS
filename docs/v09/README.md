# IKAROS 0.9.0 · Paris en vol

[Comparer les captures des versions 0.8 et 0.9](comparatif.html) · [Données et crédits](../../assets/paris/NOTICE.txt)

![La cour Napoléon à l’heure bleue, capture du jeu](paris-pyramide.png)

## Trois vols pour commencer

Depuis le dépôt, lancer `./jouer.sh --paris`. Le jeu charge les secteurs depuis le disque, y compris les photos aériennes. Avant le décollage, **N** ou **L1 + droite** fait défiler les sites. En profil Élevé, **L** ou **L1 + gauche** passe du soleil rasant à l’heure bleue puis à l’éclairage classique.

1. **10 · Louvre.** Décoller face à la pyramide au crépuscule. La cour est assez large pour contourner les trois petites verrières. Revenir vers le jardin des Tuileries pour passer sous l’arc du Carrousel.
2. **12 · Notre-Dame.** Franchir le parvis, longer la nef puis virer au-dessus du bras sud de la Seine pour survoler le pont Saint-Louis. Le Pont Neuf se trouve à l’autre bout de l’île de la Cité.
3. **16 · Montparnasse.** Décoller du toit, face à la tour Eiffel. Passer en Sport avec **B** ou **L1 + haut** une fois dégagé du bâtiment. Le retour en GPS se fait avec la même commande.

Le départ 01 reste celui du chrono d’Iéna. **C** puis **Entrée** lance la démonstration FPV. Sur DualSense, utiliser **Triangle** puis **Croix**. **R** ramène au ponton. **Y** active ou coupe le détail des matières, **U** permet de monter à 125 % en profil Élevé, **F9** affiche les FPS.

| N° | Départ | N° | Départ |
|---|---|---|---|
| 01 | Pont d’Iéna | 09 | Musée d’Orsay |
| 02 | Trocadéro | 10 | Louvre |
| 03 | Tour Eiffel | 11 | Pont Neuf |
| 04 | Bir-Hakeim | 12 | Notre-Dame |
| 05 | Île aux Cygnes | 13 | Panthéon |
| 06 | Invalides | 14 | Opéra Garnier |
| 07 | Grand Palais | 15 | Sacré-Cœur |
| 08 | Concorde | 16 | Tour Montparnasse |

## Ce qui change

| Mesure | 0.8.0 | 0.9.0 |
|---|---:|---:|
| Rayon de vol | 1 950 m | 4 000 m |
| Surface accessible | 11,95 km² | 50,27 km² |
| Côté du carré de données | 4 096 m | 8 192 m |
| Sites de départ | 6 | 16 |
| Modèles Codriver à deux niveaux de détail | 9 | 33 |
| Blocs chargés à la demande | 4 782 | 34 644 |
| Voitures et péniches animées | 355 | 1 276 |

Les décomptes de la base couvrent le carré complet de 67,11 km². Ses coins servent de décor au-delà de la zone de vol. Le disque jouable inclut l’ancienne zone et une partie du centre de Paris. Son centre est en Lambert-93 à E 649 948 et N 6 862 100. L’origine des vols et la clé Blackbox `paris-seine-v1` restent inchangées. Le plafond de 1 500 m est relatif au plan d’eau.

- **Architecture.** Le générateur a traité 89 726 emprises ordinaires et construit 184 042 balcons. Il tient compte des emprises des monuments pour éviter les doublons. L’arc du Carrousel, les portes Saint-Denis et Saint-Martin ainsi que les trois pyramides secondaires sont des reconstitutions géométriques propres au jeu. Les passages sous les arches sont ouverts.
- **Rues.** Sur 143 425 arbres, 108 897 reprennent des positions de l’inventaire municipal. Les 34 528 autres proviennent d’une estimation par LiDAR et couleur du sol. Le jeu place 34 683 supports issus de l’éclairage public, 418 lampes de quai complémentaires et 1 532 bornes d’amarrage. Les hauteurs manquantes sont estimées.
- **Matières.** Les huit textures de Perth servent de base aux sols, aux murs et aux feuillages. Le moteur calcule la pierre de taille, la patine des toits en zinc, les fenêtres, les rideaux, les vitrines et les motifs des ferronneries. Les orthophotos IGN à 50 cm par pixel à proximité du drone se fondent progressivement dans une vue d’ensemble à 2 m par pixel.
- **Lumière.** Les ombres, les reflets de la Seine et de la chaussée, les halos et les rayons en rendu 125 % utilisent les effets du moteur de Perth. En complément, le champ de lumière de Paris suit le drone. L’éclairage des monuments est une interprétation artistique.

Les positions et volumes s’appuient sur les données ouvertes indiquées dans les crédits. Les façades ordinaires, certaines voûtes, le trafic, les bassins et le mobilier restent approximatifs. Les immeubles ne possèdent pas d’intérieurs visitables. Des différences avec le terrain réel sont possibles, en particulier sur les quais, les chantiers et les bords de toiture. Un saut de plusieurs kilomètres peut marquer une pause de chargement.

![Notre-Dame et le bras sud de la Seine](paris-notre-dame.png)

## Contrôles et reproduction

Le 18 décembre 2026, les 13 tests CTest ont réussi. Le test `paris` décolle des 16 sites, contrôle des passages et des obstacles, puis termine les 37 balises d’Iéna avec des vents de 0, 1,25 et 4 m/s. Le pilote automatique a mis respectivement 59,91 s, 60,00 s et 60,82 s. Le test `paris_assets` relit les blocs comprimés, compare les limites des secteurs à tous leurs sommets et décode les 1 024 dalles de voirie et les 1 024 dalles photo.

Les captures proviennent du moteur OpenGL en 1 280 × 720 sur Mesa llvmpipe. Les vues avant/après partagent le même cadrage. La galerie montre également des vues libres des nouveaux monuments. Aucun débit d’images sur la Radeon 780M ne peut se déduire du rendu logiciel.

```bash
./jouer.sh --paris-gallery 1280
ctest --test-dir build -R '^paris' --output-on-failure
./jouer.sh --benchmark-paris 2 100 1
```

La dernière commande mesure le circuit d’Iéna et le survol de la tour Eiffel pendant 30 s. Pour comparer le coût des reflets, garder la résolution et le profil identiques, puis remplacer le dernier chiffre par 2 pour l’heure bleue ou 0 pour l’éclairage classique. Vérifier le moteur graphique indiqué dans le rapport.

## Données installées

Les fichiers du répertoire `assets/paris/` occupent environ 322 Mio. La compilation du jeu utilise désormais aussi `libturbojpeg`. Les fichiers sont prêts à jouer.

| Fichiers | Usage |
|---|---|
| `seine.ikp` | 33 modèles, versions proches et lointaines, ciel |
| `metro.iks`, `metro.iks.1`, `metro.iks.2` | Carte, terrain, structures, arbres, géométrie des lampes et trafic |
| `streets.iks` | Chaussées, marquages et ombres de contact |
| `ortho.ikt` | Dalles JPEG aériennes de 512 × 512 pixels |
| `lamps.ikl` | Positions des 35 101 sources lumineuses |

La régénération est facultative. Elle utilise un compilateur C++17, le ciel de Perth et le cache dans `.work/paris/data/`. Les versions des modèles et du décodeur sont contrôlées par SHA-256. Les données IGN et Paris Data peuvent évoluer lors d’une nouvelle extraction.

```bash
python3 -m venv .work/paris/env
.work/paris/env/bin/python -m pip install numpy scipy shapely pyproj mapbox-earcut rasterio affine requests
.work/paris/env/bin/python -B tools/paris_fetch.py
.work/paris/env/bin/python -B tools/paris_pack.py
ctest --test-dir build -R '^paris' --output-on-failure
```
