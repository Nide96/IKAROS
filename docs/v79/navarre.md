# De la porte Marguerite-de-Navarre aux théâtres du Châtelet

## Entrer dans la gare

Dans le simulateur, arriver par le sud de la place et viser la travée juste à droite du pilier central. Le passage descend sous la verrière. Les voyageurs bénéficient d’un palier où faire demi-tour. Au-delà de la première volée, deux couloirs en perspective forcée donnent une impression de profondeur. Le panneau Métro et RER, les mosaïques et les luminaires sont modélisés sur place. Les correspondances, les quais et les tunnels restent hors du modèle.

La couverture était devenue un volume fermé dans deux blocs de bâtiments. Le [générateur](../../tools/paris_navarre.py) enlève 42 triangles de cette enveloppe, dont sept dans un bloc déjà modifié par la réfection des toitures. Il crée quatre ouvertures et une verrière courbe sur des nervures en bois. Les montants, le linteau, les rampes et la couverture ont leurs propres contacts. Le sol de la dalle 1904 descend réellement sous les marches. Les marches sont fixes. Les dimensions des parties souterraines sont une interprétation adaptée au jeu.

Le contrôle initial utilisait cinq segments à X = 4 146, 4 148, 4 150, 4 152 et 4 154 m, de Z = −356 à −366 m, à 1, 2 et 3 m au-dessus du terrain de départ. Sur ces quinze approches, aucune ne passait. Neuf passent après reconstruction. Trois rencontrent le montant central et trois croisent les mains courantes au ras du sol. Le [test de géométrie](../../tests/navarre.cpp) vérifie séparément les quatre ouvertures à deux hauteurs, les cinq piédroits, le linteau, la verrière et le palier bas. Ce test CPU couvre aussi les deux théâtres, pour un total de 76 balayages directionnels.

## Retrouver les deux salles depuis la place

Les deux théâtres conservent leurs volumes de scène arrière. Leurs façades résidentielles et les balcons génériques ont été découpés. Les deux fronts comptent chacun cinq travées cintrées sur deux niveaux. À l’ouest, le Théâtre du Châtelet se distingue par une balustrade, un attique en retrait et des stores rouges. À l’est, la galerie supérieure du Théâtre de la Ville et ses grandes baies se présentent au premier plan. La pierre sculptée, les allégories, les huisseries et la couleur des matériaux sont simplifiées. Il n’y a pas d’intérieur de salle.

Les accès 10, 14, 15, 16 et 17 portent des mâts avec le M et le nom de la station. Leur position est adaptée au bord de l’escalier. Ces cinq repères sont des éléments de surface. Seule la porte Marguerite-de-Navarre possède ici une descente modélisée.

## Relevés et photographies

Le [relevé](../../tools/paris_navarre_survey.py) extrait 492 489 retours dans deux fenêtres, l’une autour de la porte et l’autre autour des théâtres. Les données proviennent des dalles 0652_6862 et 0652_6863 du [LiDAR HD de l’IGN](https://www.ign.fr/institut/programme-lidar-hd-vers-une-nouvelle-cartographie-3d-du-territoire), sous Licence Ouverte 2.0. Les hauteurs du jeu correspondent aux altitudes IGN69 moins 26,90 m. Le fichier de [contrôles mesurés](../../tools/paris_navarre.json) conserve vingt-cinq coupes espacées d’un mètre pour la verrière. Les quantiles latéraux donnent environ 16 m de largeur près des portes, puis 4,7 m à 24 m de profondeur.

| Contrôle LiDAR | Théâtre du Châtelet | Théâtre de la Ville |
| --- | ---: | ---: |
| Niveau de place, médiane | 9,18 m | 9,20 m |
| Haut du premier front, quantile 85 % | 24,80 m | 29,67 m |
| Haut du toit principal, quantile 98 % sous 42 m | 40,82 m | 41,38 m |

Les valeurs servent à caler les volumes. Leur affichage au centimètre ne garantit pas cette précision pour le maillage. Le LiDAR aérien observe très peu les faces verticales et l’intérieur de la gare. Les photographies suivantes ont servi à compter les travées et à interpréter les matériaux par observation visuelle. Aucune photographie n’est incorporée au modèle.

- [Porte de la gare, 14 août 2025](https://panoramax.ign.fr/api/pictures/e40eb5af-8ef5-44da-80ce-18665e931237/sd.jpg) et [parvis ouest, 8 mai 2025](https://panoramax.ign.fr/api/pictures/804fb29d-7066-4483-9da6-cbee8922655c/sd.jpg), Immergis pour la Ville de Paris, Panoramax IGN, Licence Ouverte 2.0.
- [Couverture et montants de la porte](https://www.pierrelexcellent.com/2018/11/elioth-169-architecture-porte-marguerite-de-navarre/), Pierre L’Excellent, 2018. [Présentation de la porte](https://www.iledefrance-mobilites.fr/actualites/ouverture-de-la-porte-marguerite-de-navarre-nouvel-acces-direct-a-la-gare-de-chatelet-les-halles), Île-de-France Mobilités.
- [Théâtre du Châtelet, vue de la façade](https://www.chatelet.com/app/uploads/2025/04/entreprises-1280x600.jpg), [haut de la façade](https://commons.wikimedia.org/wiki/File:Th%C3%A9%C3%A2tre_du_Ch%C3%A2telet_Fa%C3%A7ade_(cropped).jpg), [Théâtre de la Ville](https://www.theatredelaville-paris.com/fr/lieux/theatre-de-la-ville-sarah-bernhardt) et [rénovation des baies](https://www.theatredelaville-paris.com/fr/le-theatre-de-la-ville/les-travaux-2016-2023).
- [Accès de Châtelet](https://www.ratp.fr/vos-lignes/vos-stations/chatelet), RATP. Positions et axes adaptés des données © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, notamment les nœuds 602612813, 677034819, 676795020, 676795021 et 699897450. Voir les [crédits du projet](../../CREDITS.md).

## Reproduction

Depuis la racine du dépôt, avec NumPy et Shapely 2.1 ou ultérieur, utiliser les contrôles fournis et les calques jusqu’à `guichets.ikh` inclus. Le premier appel ci-dessous est facultatif. Il demande en plus laspy avec prise en charge LAZ et les deux fichiers IGN d’origine. Le second permet une comparaison sans écraser la carte installée.

```sh
python3 tools/paris_navarre_survey.py DOSSIER_DES_DALLES
python3 tools/paris_navarre.py --output /tmp/navarre.ikh
cmp /tmp/navarre.ikh assets/paris/navarre.ikh
ctest --test-dir build -R '^(navarre|coeur|halles|chatelet)$' --output-on-failure
```

Le calque contient 28 026 triangles neufs dans 26 lots, dont quatre réemploient les indices de balcons retirés. Il démarre à 52 659 blocs, en ajoute 22 et laisse le premier nouvel index disponible à 52 681. En cas de changement du terrain de la porte, reconstruire ensuite `hallespie.ikh` à partir du nouveau sol. Le contrôle des signatures de dalles protège le raccord entre les deux calques.
