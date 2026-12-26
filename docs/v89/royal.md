# Palais-Royal · Du porche de Chartres aux galeries du jardin

En vol libre, choisir le départ 28 pour rejoindre les colonnes de Buren ou le 29 pour les galeries du jardin. Depuis la cour, suivre **Chartres côté ouest**, puis la double colonnade qui longe le jardin. Le tour du jardin passe sous les arcades de Montpensier, de Beaujolais puis de Valois. Revenir aux Deux Plateaux par la galerie des Proues à l’est. Le porche sud de Chartres est aussi traversable dans les deux sens.

## Ce qui a changé

Le modèle de la 0.22 plaçait les vitrines devant les murs porteurs. Les refends d’immeubles fermaient les passages et la rangée nord d’arcades se trouvait environ 16 m trop près du bassin. Le [générateur](../../tools/paris_royal89.py) reprend le bas des ailes sur la dernière géométrie disponible, y compris le bloc 14013 de Vivienne. Les étages, les toits, le bassin, les fontaines de Pol Bury et les 260 colonnes de Buren restent en place.

- Le chemin couvert passe derrière les piles des **172 travées** du jardin, dont 71 à l’ouest, 30 au nord et 71 à l’est. Les seuils de pierre montent de 86 mm devant les châssis. Cinq teintes de menuiserie, les impostes, les poignées, les lanternes et les boutiques fermées sont des interprétations. Une travée ne correspond pas nécessairement à un commerce distinct.
- Les galeries de Chartres et des Proues retrouvent leurs colonnes et leurs retours vers la galerie du Jardin. Leur pas de 3,19 m suit celui du péristyle existant. Les axes transversaux du test passent au milieu de ses deux rangs de colonnes.
- Les six dalles sont recoupées jusqu’aux seuils. La cote choisie pour le dallage est de 7,16 m dans le repère du jeu. Elle rejoint le terrain voisin dans une bande de 95 cm. Les appuis et les surfaces visibles utilisent les mêmes faces. Le générateur vérifie les bords communs et la surface totale de chaque dalle.

Le calque installé porte le nom `courroyale.ikh`. Son fichier de travail suit `vivienne.ikh` sur la base de 53 564 blocs. Il remplace 26 blocs et en ajoute 22. L’[assemblage](../../tools/paris_quartiers89.py) décale les 22 ajouts après Brady, à partir de l’indice 53 606. Le contenu compressé reste identique. Les 56 753 triangles de ces 22 blocs ont une aire positive et aucun doublon exact. Les huit remplacements de décor concernent uniquement les blocs 49581 à 49584 et 49590 à 49593 du calque `royal.ikh`, à portée inchangée. Les triangles du jardin central partagés avec les anciennes arcades restent dans leurs blocs.

## Mesures et sources

Les [relevés du Palais-Royal](../v61/rives.md) donnent le repère métrique du bassin et le nuage de 2 138 010 retours du LiDAR HD IGN, Licence Ouverte 2.0. Pour estimer le pas des piles, la [sonde](../../tools/paris_royal89_survey.py) recherche la période qui regroupe le mieux les points à une même position dans chaque travée. Elle compare les périodes de 3,08 à 3,32 m sur les retours compris entre les cotes 7,70 et 10 m du jeu. Le modèle répartit ensuite les travées jusqu’aux angles du bâti. Le petit nombre de retours côté nord limite la précision de cette estimation.

| Aile | Retours retenus | Pas estimé | Pas modélisé |
|---|---:|---:|---:|
| Valois | 482 | 3,19 m | 3,18 m |
| Montpensier | 513 | 3,21 m | 3,19 m |
| Beaujolais | 48 | 3,16 m | 3,13 m |

Les tracés des cheminements proviennent de l’extrait local © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Les lignes du bâti sont celles des blocs existants issus de la BD TOPO IGN. Le [plan du Centre des monuments nationaux](https://www.domaine-palais-royal.fr/content/download/9843098/file/Document%20de%20visite%20du%20Palais%20Royal%20fr.pdf?inLanguage=fre-FR&version=4#page=2), le [panorama de la cour du 16 septembre 2013](https://panoramax.ign.fr/api/pictures/cf694251-34f7-4cfb-9b44-88dc13c2d9bc/hd.jpg) sur Panoramax IGN, Licence Ouverte 2.0, et les [photos de la cour en 2024 et de la galerie d’Orléans](../v61/rives.md) ont servi de repères visuels. Aucune photographie n’est embarquée dans le calque.

## Contrôles sur processeur

La [sonde de la v88](../v88/sonde.cpp) balaie la coque à 1,80 m sur des cordes de 2 m. Le contrôle conserve le même échantillonnage et ajoute trois voies balisées comme passages sous bâtiment, écartées lors du tri initial. Plusieurs stations peuvent concerner un même mur. Les **54 contacts** de Chartres, Valois et Beaujolais retenus dans les [priorités](../v88/priorites.md) sont compris dans les 92 ci-dessous.

| Galerie | Chemins OSM | Stations | Contacts avant | Après |
|---|---|---:|---:|---:|
| Chartres, jardin et cour | 54053749, 220154681 | 30 | 15 | 0 |
| Valois | 54054008 | 86 | 27 | 0 |
| Beaujolais | 54054010 | 37 | 12 | 0 |
| Cour d’honneur | 54053747 | 24 | 3 | 0 |
| Proues | 54053751, 193170073 | 30 | 3 | 0 |
| Montpensier | 54054007 | 86 | 26 | 0 |
| Jardin | 54054881 | 32 | 0 | 0 |
| Chartres, porche sud | 220154680 | 6 | 6 | 0 |
| **Total** | **10 chemins** | **331** | **92** | **0** |

Le [test de géométrie](../../tests/royal89.cpp) effectue 470 balayages dans les deux sens, dont 344 à travers les 172 arcades. Il vérifie 8 271 appuis au sol, les 172 seuils, les piles et les vitrines. Sur les sept parcours longitudinaux, il teste l’axe et les déports de 46 à 72 cm selon le passage à trois hauteurs, 0,39 m, 1,80 m et 3,14 m. Treize cadrages avant et après sous Embree comprennent la vue aérienne, les deux sens de Valois, les retours de colonnade et le porche sud. Ces contrôles statiques ne mesurent pas la fluidité sur GPU.

Les vues de contrôle utilisent les couleurs des triangles, sans les textures des façades ni les acteurs. Repères de caméra en mètres dans l’ordre X, Y, Z.

| Vue | Œil | Cible | Champ horizontal |
|---|---|---|---:|
| Sous Valois | 3568.921, 8.75, −869.309 | 3562.700, 9.30, −853.479 | 85° |
| Jardin vers les arcades | 3551.508, 8.75, −852.157 | 3561.664, 10.35, −853.848 | 86° |
| Cour vers Chartres | 3444.924, 8.75, −743.622 | 3431.749, 10.60, −733.452 | 85° |
| Beaujolais | 3528.871, 8.75, −997.258 | 3548.151, 9.30, −988.800 | 86° |

Depuis la racine, avec les dépendances Python de préparation de Paris et le chemin de l’extrait PBF dans `osm`. Le nuage facultatif est un tableau NumPy dont les trois premières colonnes sont X, Z et la cote dans le jeu, comme dans [le relevé de la v61](../../tools/paris_rives_survey.py).

```sh
mkdir -p .work/royal89
python3 tools/paris_royal89.py --out .work/royal89/royal89.ikh
g++ -std=c++20 -O2 -Isrc docs/v88/sonde.cpp -lz -o .work/royal89/sol
python3 tools/paris_royal89_survey.py "$osm" .work/royal89/sol
g++ -std=c++20 -O2 -Isrc tests/royal89.cpp -lz -o .work/royal89/test-royal
.work/royal89/test-royal
```

Les exécutables lisent la carte installée. Les contrôles de référence ont utilisé séparément la carte à 53 564 blocs et la même carte avec ce seul ajout, à 53 586 blocs. Le test et la sonde passent aussi après assemblage des quatre lots sur la carte à 53 672 blocs.

## Limites du lot

Les parcours de passants et de véhicules restent ceux du jeu. Les passages latéraux vers les rues de Valois et de Montpensier, la galerie de Nemours et le passage de Beaujolais demandent encore une vérification des accès. Les contrôles ne couvrent pas les quais à plusieurs niveaux, les guichets du Louvre ni toute la place du Palais-Royal. La Comédie-Française et la librairie Delamain conservent leurs aménagements existants.
