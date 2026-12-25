# Saint-Paul-Saint-Louis et l’hôtel de Sully

## Deux passages à essayer

À **Saint-Paul**, entrer par la grande porte rouge, virer derrière la colonnade, puis ressortir par une porte latérale. Les marches et les trois ouvertures ont des collisions. Les grilles ferment le vestibule avant la nef. En remontant au-dessus du fronton, on retrouve le petit clocher, les bras du transept, le tambour percé, les nervures du dôme et la lanterne surmontée de la croix.

À **Sully**, quitter la rue Saint-Antoine sous le premier porche, traverser la cour entre les ailes et franchir le logis entre les deux sphinges. Le jardin tourne d’environ 10° par rapport à la cour. Suivre l’allée entre les parterres de buis, puis virer à droite devant l’orangerie. La petite porte du pavillon de droite rejoint les galeries ouest et sud de la place des Vosges. Les 36 pavillons de [la place](../../tools/paris_vosges.py) et leurs galeries restent en place.

Dans le jeu, les points suivants indiquent les centres des passages en mètres. Y est la cote de vol dans la carte de Paris. Les personnes et les vélos évoluent indépendamment de ces repères.

| Repère | X | Y | Z |
| --- | ---: | ---: | ---: |
| Parvis de Saint-Paul | 5259,51 | 9,60 | 258,04 |
| Derrière la porte centrale | 5254,76 | 9,60 | 268,84 |
| Derrière la porte latérale est | 5263,51 | 9,60 | 272,68 |
| Retour sur le parvis | 5268,26 | 9,60 | 261,88 |
| Porche de Sully côté rue | 5410,46 | 9,60 | 315,94 |
| Milieu de la cour | 5418,91 | 9,60 | 297,81 |
| Passage du logis | 5426,09 | 9,60 | 282,40 |
| Terrasse du jardin | 5432,84 | 9,60 | 267,90 |
| Croisement des allées | 5436,70 | 9,60 | 249,97 |
| Devant l’orangerie | 5441,65 | 9,60 | 235,66 |
| Pied du petit escalier | 5456,43 | 9,60 | 240,32 |
| Jonction des deux galeries | 5458,35 | 9,90 | 233,07 |
| Galerie ouest, puis sortie sur la place | 5459,54 | 10,00 | 228,62 |
| Débouché sur la place | 5467,09 | 10,00 | 230,63 |

## Mesures et limites

Le [relevé reproductible](../../tools/paris_maraissud_survey.py) extrait **838 934 retours** dans deux fenêtres de la dalle [LiDAR HD de l’IGN](https://geoservices.ign.fr/lidarhd) `LHD_FXX_0653_6862_PTS_LAMB93_IGN69.copc.laz`, [Licence Ouverte 2.0](https://www.etalab.gouv.fr/licence-ouverte-open-licence/). Les calculs utilisent des sous-ensembles de ces retours, détaillés dans [les mesures](../../tools/paris_maraissud.json). Le système de coordonnées est Lambert-93 et IGN69. Dans le jeu, X = Est − 647 900, Z = 6 862 100 − Nord et Y = altitude − 26,90 m.

| Repère | Retours | Mesure locale en mètres |
| --- | ---: | --- |
| Parvis | 2 148 | Médiane du sol à 7,64 |
| Fronton | 146 | 95ᵉ centile à 47,20 |
| Faîtage de la nef et petit clocher | 48 et 77 | 44,01 et 50,834 |
| Corniche du tambour | 544 | Médiane à 47,45 |
| Calotte | 2 216 | Sept rayons médians de 6,755 à 2,329, pour Y de 50,5 à 56,5 |
| Lanterne, couronnement et croix | 164, 71 et 39 | 61,27, 64,569 et 68,579 |
| Axe de la cour et de la terrasse | 9 stations | 6,845 à 7,71 |
| Terrasse du portail et balustrade | 628 et 75 | 13,09 et 14,07 |
| Faîtage du logis | 247 | 26,46 |
| Deux souches centrales du logis | 76 et 74 | 28,735 et 28,827 |
| Corniche et faîtage de l’orangerie | 172 et 203 | 16,46 et 18,91 |
| Allée et terrain extérieur près de la galerie | 5 stations et 205 | 7,30 à 7,42 et 8,11 |

Les points de sol relèvent de la classe 2, les bâtiments surtout de la classe 6. Les retours non classés de classe 1 complètent les souches de cheminées et la corniche de l’orangerie. Ils sont la seule source retenue pour le sommet de son pavillon est. Le pavillon ouest ne compte que douze points de classe 6 dans la fenêtre retenue. La hauteur de la croix exclut les points isolés de classe 65. Les décimales donnent les valeurs calculées, sans garantie de précision millimétrique.

Le relevé aérien ne donne pas les sols sous les voûtes. Les seuils, marches, largeurs utiles et intrados sont reconstruits entre repères visibles, en tenant compte des collisions de la carte. Les petites sculptures, les vantaux, les plantations et le mobilier restent des interprétations. Les escaliers du [parvis](https://www.openstreetmap.org/way/1197828240) et du [pavillon est](https://www.openstreetmap.org/way/1197828209) comptent chacun cinq marches, comme sur les tracés OSM. Les mains courantes ne sont pas modélisées. L’horloge est fixe. Le jeu maintient les passages ouverts sans simuler les horaires du monument.

## Repérage photographique et tracés

Les photos ont servi à dessiner les volumes et à distinguer les matériaux. Aucune image n’est intégrée à l’archive du jeu.

- **Panoramax IGN, nassigny, 29 octobre 2026**, Licence Ouverte 2.0. Les vues [de face](https://panoramax.ign.fr/api/pictures/158a2b82-f3ec-4a09-8d1c-fe027395777d/sd.jpg) et [de biais](https://panoramax.ign.fr/api/pictures/22db36b7-40bb-4def-b3ae-8850b2e9b040/sd.jpg) de Saint-Paul montrent les portes rouges, l’horloge, les ordres superposés, les marches et les bornes. À Sully, [le portail](https://panoramax.ign.fr/api/pictures/1d18c293-3fb4-4734-82a8-d086dc57b55a/sd.jpg) et [le retour sur rue](https://panoramax.ign.fr/api/pictures/1972eb6d-a289-4e2e-b353-5f5e6647c0d1/sd.jpg) montrent les pavillons à trois travées, les frontons courbes et l’imposte rayonnante.
- **Centre des monuments nationaux**. Les vues de [Philippe Berthé](https://www.hotel-de-sully.fr/decouvrir/un-riche-decor-sculpte) montrent les sphinges et les allégories de la cour. La [vue de Patrick Cadet et le descriptif du passage](https://www.hotel-de-sully.fr/decouvrir/un-passage-secret-vers-la-place-des-vosges) documentent la façade sur jardin, le cadran solaire et la sortie. Le [plan de 2023, page 2](https://www.hotel-de-sully.fr/content/download/9842831/file/2023_HOTEL%20DE%20SULLY.pdf?inLanguage=fre-FR&version=6#page=2) précise l’enchaînement des espaces.
- **Orangerie**. La photographie de Benjamin Gavaudo publiée dans le [dossier du CMN de 2025, page 1](https://www.hotel-de-sully.fr/content/download/9916101/file_fr/CP%20CMN%20Paris%20design%20week%20VDEF.pdf?inLanguage=fre-FR&version=4#page=1) montre l’étage au-dessus des cinq arcades, les pavillons à toit pointu et les arbustes en pot. Une [vue Panoramax IGN du 25 mars 2017](https://panoramax.ign.fr/api/pictures/8fd676eb-f8c8-49f5-9cf4-8350100829cf/sd.jpg), cajax1, Licence Ouverte 2.0, précise la menuiserie ouest. Cette dernière vue est antérieure au réaménagement du jardin.
- **© [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0**. Les repères proviennent notamment de [l’église](https://www.openstreetmap.org/way/56046786), de [ses marches](https://www.openstreetmap.org/way/1197828240), de [l’hôtel](https://www.openstreetmap.org/way/49734503), de [la cour](https://www.openstreetmap.org/way/49734532), du [passage du logis](https://www.openstreetmap.org/way/124067230), du [jardin](https://www.openstreetmap.org/way/124051680), de [l’orangerie](https://www.openstreetmap.org/way/49734560) et de [la galerie ouest](https://www.openstreetmap.org/way/149749644). Les quatre massifs suivent les chemins 124067227, 124067228, 124067229 et 124067231.

## Appui des bancs

À Sully, le [banc sans dossier](https://www.openstreetmap.org/node/11112968984) est au pied du muret, sur l’allée basse. Dans le repère de la cour, autour de U = 5,96 m, les retours de sol indiquent une cote médiane de 7,685 m à V = −53,25 m et de 7,31 m à V = −54,75 m. Ces deux coupes mesurent 3,80 m de large sur 25 cm de profondeur et comptent respectivement huit et dix-huit points. Le changement de niveau de la maquette tient sous le couronnement du muret et les trois marches. La largeur de raccord de 14 cm est un choix de géométrie. Le banc repose sur le gravier à Y = 7,30052 m, au lieu de 7,59585 m avant reconstruction.

La création du relief du square Louis-XIII a également relevé les douze bancs OSM 6487937165 à 6487937176 de 22,7 à 52,4 cm. Dans [la base du mobilier](../../src/furniture_data.inc), seules ces treize hauteurs changent. Les centres en plan, les orientations, les identifiants et les modèles sont conservés. [Le contrôle d’implantation](../../tools/furniture_survey.hpp) réserve les itinéraires du Marais comme ceux des autres quartiers, ce qui garde libre l’allée est du jardin de Sully. [Le test du mobilier](../../tests/furniture.cpp) vérifie séparément les 838 implantations de Paris et les 277 de Perth.

## Archive et contrôle CPU

Le [générateur](../../tools/paris_maraissud.py) lit les 86 calques jusqu’à `hallespie.ikh`. Les coupes utilisent l’empreinte des blocs décompressés et des intervalles de faces. Les 1 855 faces retirées correspondent aux anciens volumes et aux accessoires posés dessus. Six reprises de type 258 conservent la portée des éléments de `toits.ikh`. Les six dalles de sol sèches sont revérifiées après découpe. La dalle 2170 reprend le relief du [square Louis-XIII](marais-vie.md#le-relief-du-square-louis-xiii) déjà présent dans `vosges.ikh`. La dalle 2168 est ensuite partagée avec `maraisrues.ikh`. Une modification de ce secteur exige de contrôler aussi ce calque.

Le 87ᵉ calque comporte 50 enregistrements, dont 28 nouveaux groupes de géométrie à partir du bloc 52 691. Le générateur vérifie l’absence de doublons exacts entre les **76 801 nouveaux triangles** après conversion des positions en simple précision. Les 18 491 triangles permanents portent notamment les voûtes, murs, marches et silhouettes principales. Les 22 024 triangles intermédiaires sont complétés par 28 236 détails à 132 m et 8 050 à 58 m. L’archive occupe 1 526 423 octets. Son empreinte SHA-256 est `4e0eec9eb67d5733946fc9073fecc03b4015cf7ce6c674891c40c280cf989992`.

Pour reproduire les contrôles depuis la racine du dépôt, renseigner la variable `LIDAR` avec le répertoire contenant la dalle IGN. La lecture de la dalle utilise laspy 2.7.0 et lazrs 0.9.0. Le générateur peut aussi fonctionner directement avec les mesures fournies. L’archive a été produite avec Python 3.14.10, NumPy 2.5.5 et Shapely 2.2.0.

```sh
mkdir -p .work/maraissud
python3 tools/paris_maraissud_survey.py "$LIDAR" --output .work/maraissud/verify.json
cmp tools/paris_maraissud.json .work/maraissud/verify.json
python3 tools/paris_maraissud.py --output .work/maraissud/verify.ikh
cmp assets/paris/maraissud.ikh .work/maraissud/verify.ikh
cmake -S . -B build
cmake --build build --target maraissud_test
ctest --test-dir build -R '^maraissud$' --output-on-failure
```

Le [test CPU](../../tests/maraissud.cpp) lit la carte complète. Il couvre les portes dans les deux sens avec le gabarit du drone, les obstacles attendus, les niveaux des toits et le maintien des accessoires de toiture. Les appuis sont sondés tous les 10 cm au plus, y compris les marches du parvis, la terrasse du jardin et le raccord avec la galerie ouest. Chaque station doit fournir un support au sens du moteur et le dénivelé entre deux stations consécutives doit rester inférieur ou égal à 16 cm. Au total, 3 154 contrôles ont réussi sur la carte intégrée. Ces contrôles portent sur les contacts et les données de la scène. Ils ne mesurent aucune performance graphique.
