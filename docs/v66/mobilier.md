# IKAROS 0.23 · Mobilier de rue à Paris et Perth

En vol bas, cherchez les kiosques de presse autour de Bastille, les bancs du jardin Nelson-Mandela, les arrêts du boulevard Haussmann et les vélos près de la gare de l’Est. À Perth, les bancs en bois clair longent Elizabeth Quay. Les abris verts se trouvent dans le centre et vers Riverside Drive.

| Éléments dans le jeu | Paris | Perth |
|---|---:|---:|
| Bancs avec ou sans dossier | 319 | 101 |
| Stationnements vélos | 202 | 100 |
| Dont stationnements avec un vélo décoratif | 60 | 44 |
| Corbeilles | 174 | 41 |
| Bornes | 78 | 15 |
| Abribus | 24 | 20 |
| Kiosques | 5 | 0 |
| **Implantations** | **802** | **277** |

Le périmètre couvre **sept secteurs**. Les Halles et Saint-Eustache comptent 299 implantations, Haussmann 103, la gare de l’Est 166 et Bastille 234. Elizabeth Quay en compte 61, le centre autour de Murray Street 182 et Riverside 34. Aucun kiosque public repéré dans les extraits choisis à Perth ne satisfaisait les critères. Les chiffres indiquent les implantations de cette couche du jeu. Les places de stationnement individuelles et les anciennes pièces du décor n’entrent pas dans le compte.

## Données, droits et provenance

La [base adaptée](../../src/furniture_data.inc) est disponible sous [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/), © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright). Les commentaires indiquent pour chaque point le numéro du nœud ou du chemin d’origine, son secteur, le mode de lecture et les coordonnées géographiques du point ou du centre du chemin. Les mentions des [données parisiennes](../../assets/paris/NOTICE.txt) et des [données de Perth](../../assets/perth/NOTICE.txt) s’appliquent aux cartes qui ont servi aux contrôles. Les [crédits du jeu](../../CREDITS.md) accompagnent également les captures et les vidéos.

Les deux extraits publics ont été lus le 24 décembre 2026. Le contenu de ces liens évolue. Les dates fournies par les serveurs et les empreintes ci-dessous permettent d’identifier la version utilisée.

| Source | Date de modification | SHA-256 du fichier téléchargé |
|---|---|---|
| [OpenStreetMap France · Paris](https://download.openstreetmap.fr/extracts/europe/france/ile_de_france/paris-latest.osm.pbf) | 23 décembre 2026 | `aaae1985604d779a10a1df4229d91ee39643dfaaad2c6b8750d950abbb9af920` |
| [BBBike · Perth](https://download.bbbike.org/osm/bbbike/Perth/Perth.osm.pbf) | 19 décembre 2026 | `f340d6a36ff8a1dea34316cbee3f5583b910a68fa1b8def220a35e137e9235bd` |
| [OSM2World 0.4.0 · distribution binaire](https://osm2world.org/download/files/0.4.0/OSM2World-0.4.0-bin.zip) | 23 janvier 2025 | `c05b37920d29c26710a06e30c170ca62e5e8ea653cccbbb3243dfc7e5d20b899` |

[OSM2World](https://osm2world.org/download/) intervient comme programme externe de conversion hors ligne. La licence livrée dans **cette version 0.4.0** est la GNU LGPL v3. Les objets affichés dans IKAROS sont construits avec ses propres primitives. La distribution du jeu ne contient ni Java, ni bibliothèque OSM2World, ni ses modèles de référence, ni ses textures. Le chargement de la carte se fait hors ligne.

## Des relevés au décor

1. [L’outil d’extraction](../../tools/furniture.py) isole 1 418 emplacements à Paris et 427 à Perth, en écartant notamment les objets signalés comme souterrains, privés ou intérieurs. Un simple arrêt de bus sans indication d’abri ne suffit pas. La projection de Paris reprend le Lambert-93 d’IKAROS. À Perth, la [transformation du projet source](https://github.com/elcronos/perth-synthetic-reality/blob/726d93021d29d714ad689d4de6dbc1eef48677e6/geo/extract.py) donne les coordonnées locales. L’orientation vient de la balise de direction quand elle est numérique ou de la normale au chemin ou à la rue voisine.
2. OSM2World produit deux OBJ temporaires au niveau de détail 4, sans terrain et sans textures. Le format ne conserve pas les identifiants OSM. Le rapprochement utilise la classe et le centre du volume dans la projection locale de l’OBJ. Les cas ambigus sont écartés. **730 volumes** ont été rapprochés, soit 553 à Paris et 177 à Perth, marqués `O2W`. La hauteur et la largeur du modèle de référence ont par exemple servi à choisir 118 variantes courtes ou sans dossier. Les dimensions génériques de ces volumes ne sont pas un relevé laser. Le marquage `OSM` indique l’utilisation directe des seules données cartographiques, notamment pour la plupart des arceaux et les kiosques.
3. [Le contrôle CPU](../../tools/furniture_survey.hpp) confronte chaque emprise au sol visible chargé, aux collisions du décor, à la chaussée interpolée, aux pieds des lampadaires, aux feux, aux terrasses et aux itinéraires de piétons, voitures et trains. L’espacement des sondes de sol est au plus de 32 cm. Un écart vertical de plus de 4,5 cm élimine l’emplacement. Les empreintes orientées doivent rester disjointes. **926 centres** conservent les coordonnées projetées au millimètre. Pour éviter les obstacles, 132 objets ont été décalés de 45 cm, un kiosque de 1,20 m et 20 abris de 1,80 m au plus.
4. Les [13 modèles](../../src/furniture_models.hpp) se déclinent en deux niveaux de détail. Les cellules de 96 m servent aux recherches spatiales, sans chargement de fichier pendant le vol. Les 26 maillages indexés représentent 826 000 octets de sommets et d’indices avant envoi au moteur. Ce chiffre exclut les autres ressources et les allocations du pilote graphique. Les [contacts](../../src/furniture.hpp) sont indépendants du détail choisi, avec des volumes distincts pour les pieds, assises, dossiers, affiches, montants, toits et arceaux. Le drone peut passer dans la partie ouverte des abris.
5. Pour les [panneaux de proximité](../../src/furniture_signs.hpp), 43 arrêts sur 44 reprennent leur nom OSM abrégé. Le dernier affiche uniquement Paris. Les balises `route_ref` fournissent les premières lignes mentionnées sur 17 abribus parisiens et `ref` les identifiants des 20 arrêts australiens. Les horaires ne sont pas simulés. Le lettrage des enseignes provient des contours prétriangulés d’[Open Sans Bold](../../fonts/OpenSans-OFL.txt), sous SIL OFL 1.1. Les quatre panneaux les plus proches au maximum s’affichent à moins de 34 m, avec un fondu et un seuil indépendant de la qualité graphique.

Les vélos attachés, les couleurs des bancs, les affiches et les présentoirs sont des choix de mise en scène. L’inventaire dépend des relevés OSM et des dégagements de la maquette. Un passage libre dans le jeu ne garantit ni l’accessibilité ni l’état actuel d’un espace réel.

## Refaire les contrôles

Le test C++ `furniture` visite les deux cartes, vérifie les surfaces, la séparation entre objets, les contacts, les vides, les indices et les changements de niveau de détail. Les tests Python vérifient la provenance, la tolérance de projection, la classification et le refus des correspondances ambiguës. Aucune conversion externe n’est nécessaire pour ces tests.

```sh
ctest --test-dir build -R '^furniture$' --output-on-failure
PYTHONPATH=tools:tests python3 -B -m unittest test_furniture
```

Pour régénérer la base, utiliser un dossier de travail avec les fichiers `paris.osm.pbf`, `perth.osm.pbf` et le sous-dossier `o2w/` contenant `OSM2World.jar` accompagné de son répertoire `lib/`. L’environnement de référence utilise Java 27, Python 3.14, osmium 4.4.0, pyproj 3.8.0 et Shapely 2.2.0. Les cartes et trajets du jeu doivent être présents. La commande écrit une nouvelle base à comparer avant remplacement.

```sh
D=.work/phase3-023/furniture
c++ -std=c++20 -O2 -Isrc -Itools $(pkg-config --cflags sdl3 freetype2 libpng json-c) \
    tools/furniture_probe.cpp -o "$D/probe" -lz -pthread -lglm -lpng16 -lturbojpeg
python3 tools/furniture.py "$D" --jar "$D/o2w/OSM2World.jar" \
    --probe "$D/probe" --out "$D/rebuilt.inc"
cmp "$D/rebuilt.inc" src/furniture_data.inc
```

Le contrôle de reproduction depuis les deux PBF de référence a donné une base identique octet par octet. De nouveaux extraits ou une modification du terrain, des itinéraires ou des contacts peuvent légitimement déplacer ou écarter certaines implantations.

Pour recréer les [contours des caractères](../../src/furniture_letters.inc), utiliser le fichier Open Sans Bold du dépôt et les paquets Python fontTools, NumPy, Shapely et mapbox-earcut.

```sh
python3 tools/furniture_letters.py "$D/letters.inc"
cmp "$D/letters.inc" src/furniture_letters.inc
```
