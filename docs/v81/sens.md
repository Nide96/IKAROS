# Hôtel de Sens et jardin de la bibliothèque Forney

Le [calque de Sens](../../tools/paris_sens.py) remplace le bâtiment générique du repère 128 de `paris-200.csv`. Le portail de la rue du Figuier donne sur une voûte oblique, une cour pavée et une loggia à deux arches. Les vantaux de la grande porte sont repliés contre l’intrados pour le vol. La petite grille, les quatre arcades sur rue et les portes du logis restent fermées. On gagne le jardin par la grille au sud-ouest, l’escalier du nord ou le ciel. Il n’existe pas de traversée simulée de la bibliothèque.

## Repères pour le vol

| Point | X | Y | Z |
| --- | ---: | ---: | ---: |
| Rue du Figuier | 5087,00 | 9,90 | 423,52 |
| Entrée de la voûte | 5079,17 | 9,90 | 423,52 |
| Arche sur cour | 5072,27 | 9,90 | 421,47 |
| Cour | 5066,40 | 10,10 | 417,80 |
| Vue vers la tour d’escalier | 5060,37 | 10,40 | 411,00 |
| Approche de la claire-voie | 5062,00 | 11,00 | 404,00 |
| Sortie au-dessus des grilles | 5072,07 | 15,50 | 400,07 |
| Entrée sud du jardin | 5030,26 | 10,25 | 423,70 |
| Croisement des allées | 5027,77 | 10,75 | 398,37 |
| Haut des sept marches | 5036,34 | 11,72 | 382,24 |

## Sources et parti de restitution

Le [relevé](../../tools/paris_sens_survey.py) extrait **250 073 retours** de [LiDAR HD IGN](https://geoservices.ign.fr/lidarhd), dalle `LHD_FXX_0652_6862_PTS_LAMB93_IGN69.copc.laz`, Licence Ouverte 2.0. Les hauteurs des sols correspondent aux médianes de la classe 2. Les points culminants proviennent des classes 6 et 1, cette dernière comprenant les cônes et la partie haute de la tour. Le [fichier de mesures](../../tools/paris_sens.json) conserve les deux empreintes SHA-256, les effectifs et les positions. X vaut E − 647 900, Z vaut 6 862 100 − N, Y vaut IGN69 − 26,90 m. Le repère local est centré en X 5055,87 et Z 410,57, ses axes pointent vers l’est et le sud.

| Mesure | Y en mètres |
| --- | ---: |
| Seuil sur rue, cour, allées et haut de l’escalier | 7,72 · 7,93 · 8,585 · 9,625 |
| Faîtages du passage, de l’aile sud et du logis | 24,53 · 24,84 · 26,91 |
| Tourelles sur rue et sur jardin | 26,06 · 26,26 · 25,58 |
| Tour d’escalier et tourelle accolée | 36,96 · 33,36 |

Les données de [l’hôtel](https://www.openstreetmap.org/way/55541122), de la [claire-voie](https://www.openstreetmap.org/way/55541117), du [jardin](https://www.openstreetmap.org/way/1076267490), des douze massifs, des vingt bancs et des [sept marches](https://www.openstreetmap.org/way/680895430) viennent de l’extrait Paris du 23 décembre 2026, © les contributeurs d’OpenStreetMap, ODbL 1.0. Le [relevé du mobilier](../v66/mobilier.md) décrit cet extrait. Les bancs du jardin n’étaient pas présents dans le jeu. Le calque les place aux nœuds 6375890852 à 6375890871, dont trois en pierre. Leur orientation, le remplissage des massifs et les teintes sont interprétés.

| Vues examinées | Détails retenus |
| --- | --- |
| [Grande porte](https://panoramax.openstreetmap.fr/#pic=c0a5ab64-aae5-42fc-a8c5-31f80819910c) et [arcades grillagées](https://panoramax.openstreetmap.fr/#pic=24f0e9c9-8d2a-4501-a4c8-f28d863578e8), jerome92370, 11 novembre 2025 | Deux tourelles en encorbellement, arcs brisés aux hauteurs distinctes, grilles et lucarne de pierre |
| [Tour d’escalier](https://panoramax.openstreetmap.fr/#pic=e4ea0fd2-9c0b-4391-9587-7dbe5e0788ec) et [retour de la loggia](https://panoramax.openstreetmap.fr/#pic=e9bf2cbc-1646-4c98-ba41-7033b0dd1752), Christian Barbaray, 29 novembre 2025 | Plan à pans coupés, balcon d’angle, consoles, lucarnes en bois rouge, porte de service |
| [Retour sud](https://panoramax.openstreetmap.fr/#pic=80b53ca1-4471-4186-af9f-6a3e64b1e8c5), [grille du jardin](https://panoramax.openstreetmap.fr/#pic=88c76bbd-9143-49f0-a12a-9bb79ec3ddf8) et [pignon ouest](https://panoramax.openstreetmap.fr/#pic=5f390bbc-c7c1-4bf3-b331-c51e2393b9bb), jerome92370, 29 mars 2026 | Évents, fenêtres à barreaux et tourelle au débouché du jardin |
| [Marais Visites](https://www.maraisvisites.com/hotel-de-sens.htm), [parterres](https://en.maraisvisites.com/Hotel-de-sens-French-garden.htm) et [vue d’ensemble](https://www.parisinsidersguide.com/hotel-de-sens-paris.html) | Cinq travées, alternance de pierre et de bois, buis taillés, allées de gravier et plantations basses |

Les références Panoramax proviennent de l’instance OpenStreetMap France sous CC BY-SA 4.0. Les images de l’instance IGN trouvées plus à l’ouest ne couvraient pas la cour. Le jeu ne distribue aucune de ces photos. Les sculptures, les effets de matière, le mobilier et la quincaillerie restent des approximations géométriques. La [bibliothèque Forney](https://www.paris.fr/lieux/bibliotheque-forney-18) fournit le repère institutionnel.

## Conservation des anciens éléments

Les 89 calques précédents laissaient subsister le volume initial. Le générateur compare l’empreinte des blocs décompressés et la sélection spatiale des centres des faces à ces plages, début inclus, fin exclue. Les autres faces gardent leurs octets.

| Bloc | Faces retirées | Origine |
| --- | --- | --- |
| 17394 | 82–132 et 687–1061 | Murs et couvertures génériques |
| 7474 | 72–84 | Cheminée générique |
| 21282 et 28453 | 4–20, 24–40 et 44–60 dans chaque bloc | Dalles de balcons génériques |
| 24868 et 32038 | 4–20 dans chaque bloc | Garde-corps génériques |

Les 564 faces ainsi sélectionnées sont remplacées par une construction sur mesure. Les coupes des dalles 2231 et 2295 concernent 24 et 95 triangles de sol générique de type 5. Les 171 triangles mouillés et la ligne de rive de la seconde dalle restent identiques. Les rues, les arbres et le jardin Monica-Vitti voisin gardent leur géométrie. Le petit palier reliant la septième marche au niveau antérieur reste du côté de Sens.

## Reproduction et contrôle CPU

L’archive comporte huit remplacements et seize nouveaux blocs, du 52 764 au 52 779. Ses 51 197 nouveaux triangles comprennent les portées de détail. Elle occupe 838 360 octets et porte l’empreinte SHA-256 `5ab522e4f907ac97b99bc04125b4ec89183fa4b8dec43e1d65031cc74e65c3fb`.

Les [5 478 contrôles CPU](../../tests/sens.cpp) portent sur le passage dans les deux sens, ses décalages de ±1 m, les collisions avec les grilles, les appuis des allées, les marches, les bancs et plusieurs sommets. La comparaison verticale porte sur les retours des classes 1 et 6 entre 19,35 et 38 m, à plus de 15 cm de la limite intérieure de l’emprise cartographiée. Elle compare chaque hauteur au point le plus haut du modèle sur cette verticale. Les 14 321 retours retenus trouvent un toit. L’écart absolu médian vaut 0,582 m et le 90e centile atteint 2,238 m. Ces chiffres incluent les retours obliques sur les lucarnes et les murs. Ils décrivent un ajustement sur les données ayant servi à la modélisation.

Depuis la racine, la génération ordinaire utilise NumPy 2.5.5 et Shapely 2.2.0. La réextraction facultative requiert aussi laspy 2.7.0 avec lazrs, osmium et pyproj 3.8.0. Les variables LIDAR et PARIS désignent le répertoire de la dalle et l’extrait PBF.

```sh
mkdir -p .work/sens
python3 tools/paris_sens.py --output .work/sens/control.ikh
cmp assets/paris/sens.ikh .work/sens/control.ikh
python3 tools/paris_sens_survey.py "$LIDAR" "$PARIS" --output .work/sens/control.json --compare .work/sens/control.ikh
cmp tools/paris_sens.json .work/sens/control.json
```
