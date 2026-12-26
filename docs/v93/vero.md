# Du Bouloi à la rue Jean-Jacques-Rousseau

**Départ 54, galerie Véro-Dodat.** Suivre le damier depuis la rue du Bouloi. À l’aller, les guitares sont à gauche et la librairie à droite. Les trois verrières alternent avec des plafonds à caissons. Au retour, le restaurant se trouve à gauche. Les vitrines ont de la profondeur et restent fermées.

## Relevé

L’[axe OSM 25966733](https://www.openstreetmap.org/way/25966733) et l’[emprise 1378010583](https://www.openstreetmap.org/way/1378010583) donnent une longueur d’environ 81 m. Les deux façades dans la carte coupent cet axe en biais. Les jambages suivent ce biais. Côté Bouloi, un décroché de 36 cm du bloc 14015 masquait le G de GALERIE. Le parement, les lettres et les appliques avancent ensemble devant les deux nus du mur. L’arrière des piliers reste pris dans la maçonnerie. Un store synthétique supprimé et le store voisin raccourci dégagent le seuil ouest. Le rendu et les contacts utilisent les mêmes faces. Les losanges noirs et blancs sont découpés dans le terrain.

Les valeurs suivantes sont les cotes retenues à partir des profils longitudinaux IGN. Les distances sont comptées depuis le premier nœud OSM vers l’est. La hauteur du sol varie de 8,19 à 8,39 m au-dessus du zéro de la carte. Pour les trois lanterneaux, les rives sont à 14,85 m.

| Travée | Début | Fin | Faîtage |
|---|---:|---:|---:|
| Ouest | 7,94 m | 20,72 m | 16,33 m |
| Centre | 30,96 m | 45,55 m | 16,17 m |
| Est | 55,72 m | 69,52 m | 16,08 m |

Les murs des trois blocs 14015, 14016 et 14046 sont vérifiés par empreinte avant découpe. À chaque extrémité, le tympan est en avant de la retombée de zinc de 96 mm. Le test [des verrières](../../tests/test_paris_verrieres.py) recherche les triangles de pierre et de zinc superposés dans les fichiers compressés. Il ne couvre ni les reflets ni le filtrage temporel.

Les **36 travées** sont réparties sur les deux côtés, avec des vitrines adjacentes pour un même commerce. Les emplacements du Véro Dodat, d’Angela Caputi, de Ligne Blanche, Pierre Gonalons, Daniel Greiner, Alexandre Frédéric, Minuit Moins Sept et de la Galerie du Passage sont approximés à partir des nœuds OSM. Les autres intitulés désignent des métiers. Les étalages, l’acajou, les appliques, les colonnettes, les médaillons et les portails sont des interprétations. La largeur intérieure retenue est de 3,96 m avant les saillies.

## Rues voisines et Palais-Royal

- Rue du Bouloi, le profil médian du sol classé IGN donne 8,45 m à 25 m de la jonction et 8,52 m à 30 m. Des retours beaucoup plus bas creusaient la voie piétonne. Le profil de la rue et le damier sont recoupés ensemble sur la tuile 1708.
- Le passage Potier garde le ciel ouvert sur la petite cour. Deux porches séparent la rue de Montpensier, la cour haute et la galerie. L’[escalier OSM 757696136](https://www.openstreetmap.org/way/757696136) indique onze marches en métal. Le LiDAR situe la cour vers 9,1 m et la galerie vers 7,1 m. Les deux alertes latérales de la cour portent au-delà des murs. Le test de coque franchit les deux porches en continu.
- [Passage du Perron](https://www.openstreetmap.org/way/220149433), le cheminement rejoint le dos des vitrines de la galerie. Le dénivelé d’environ un mètre est réparti sur six marches interprétées. Les piles côté jardin restent en place.
- Les galeries de Nemours et du Théâtre-Français retrouvent un accès au droit de la galerie de Chartres et du trottoir nord. Les fûts et lanternes reprennent le vocabulaire du [Palais-Royal](../v89/royal.md). Les cotes des sous-faces et les rythmes des nouvelles travées sont interprétés.

## Sources et vérification

- © [Contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Voies 34321458, 757696136 à 757696138, 220149432, 220149433, 1349354101, 54053750, 220154682 et 54053057.
- [LiDAR HD IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0. Dalles 0651_6862 et 0651_6863. X = E − 647900, Z = 6862100 − N, Y = IGN69 − 26,90. Le LiDAR ne décrit pas le détail des vitrines.
- [Association des passages et galeries de Paris](https://passagesetgaleries.fr/galerie-vero-dodat/), description et iconographie de la galerie. Dates de prise de vue non établies. Aucune photographie incorporée.
- [Générateur](../../tools/paris_vero.py), [raccords](../../tools/paris_royal93.py) et [essais sur CPU](../../tests/vero93.cpp). Avec le trafic activé et le vent coupé, 177,30 m en 48 s en Acro, aller et retour compris. 26 balayages de coque dont huit au Palais-Royal, 1 818 appuis, 1 212 contacts latéraux et 1 818 vérifications du plafond.
