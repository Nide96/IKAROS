# Les passages du Village Saint-Paul

Le Village se traverse depuis la rue des Jardins-Saint-Paul jusqu’à la rue Saint-Paul par deux cheminements. Le passage central s’ouvre sous des poutres de bois. Plus au sud, une arche de pierre donne sur la cour Rabelais. Le chemin contourne les arbres avant de rejoindre la terrasse sous toile et la sortie en biais. Une allée pavée relie les deux traversées devant les galeries en retrait et les tables du bistrot.

## Parties reprises

Le [générateur](../../tools/paris_village.py) relit les calques du jeu jusqu’à `maraisnord.ikh`, puis Sens, Miron et Morland lorsqu’ils sont présents. Sur les 52 824 blocs de cette base, les deux blocs touchés sont génériques. Les murs proches de l’église et les reprises de `maraissud.ikh` appartiennent à d’autres blocs. Le terrain de sport, l’enceinte, les trottoirs, les rues et les toits restent hors de l’intervention.

| Bloc | Avant | Après | Détail |
| --- | ---: | ---: | --- |
| 17423 | 3 127 triangles | 3 167 triangles | 3 099 triangles conservés à l’identique. Découpe de 28 triangles répartis en 14 pans de murs. |
| 2296 | 490 triangles | 1 842 triangles | 71 triangles subdivisés en 1 423. Hauteurs interpolées sur leurs plans d’origine. |

Les pans du bloc 17423 sont recherchés par leurs extrémités, leur matériau et l’arête basse. Les indices suivants sont ceux de la première face de chaque paire sur la base de départ.

| Emplacement | Paires | Ouverture horizontale avant habillage |
| --- | --- | ---: |
| Centre, côté Jardins-Saint-Paul | 265, 367, 281, 371 et les deux côtés du mur commun 263 et 369 | 2,92 m |
| Centre, côté Saint-Paul | 319, 339 | 2,54 m |
| Rabelais, côté Jardins-Saint-Paul | 245, 249 | 2,86 m |
| Rabelais, côté Saint-Paul | 203, 211 | 2,60 m |
| Galeries sur la liaison entre les cours | 293, 305 | Deux retraits de 1,62 m de profondeur |

Les étages conservent leurs matériaux et leurs coordonnées de texture. Les deux faces du mur commun au centre sont ouvertes jusqu’au plafond. Les [ouvrages](../../tools/paris_village_cours.py) ajoutent les embrasures, les plafonds, les portails repliés contre les côtés, les colonnes de pierre et les murs de fond des deux galeries. Les dalles devant les commerces, le pavé de granit posé à joints décalés et le seuil rouge s’inscrivent dans le terrain. Le pavage s’arrête à 32 cm derrière la ligne des façades sur rue. Le contour et la surface du terrain sont contrôlés après stockage en simple précision. Les arbres du jeu restent en place.

## Relevés

Le [relevé](../../tools/paris_village_survey.py) extrait 18 fenêtres de la dalle 0653_6862 du [LiDAR HD de l’IGN](https://geoservices.ign.fr/lidarhd), sous [Licence Ouverte 2.0](https://www.etalab.gouv.fr/licence-ouverte-open-licence/). Les [4 435 retours retenus](../../tools/paris_village.json) sont classés en sol, bâtiments et végétation haute. Les coordonnées du jeu suivent Lambert-93 et IGN69 avec X = Est − 647 900, Z = 6 862 100 − Nord et Y = altitude − 26,90 m.

| Axe | Rue côté ouest | Cour côté ouest | Cour côté est | Rue côté est |
| --- | ---: | ---: | ---: | ---: |
| Centre | 8,30 m | 8,68 m | 7,63 m | 7,43 m |
| Rabelais | 7,94 m | 8,46 m | 7,555 m | 7,11 m |

Les valeurs sont les médianes de sol IGN aux abords des entrées. La pente existante du jeu suit ces variations. Les appuis se règlent directement sur les triangles du jeu pour conserver les raccords aux arbres et aux rues. Il subsiste localement un décalage d’environ 20 cm près des seuils. Les retours de toit et de végétation servent à vérifier les volumes conservés. Le laser aéroporté ne donne pas la hauteur libre sous les immeubles. Les hauteurs des plafonds partent des médianes côté cour, majorées de 2,91 à 3,26 m estimés sur les vues de rue.

Les axes du [centre ouest](https://www.openstreetmap.org/way/265188402), du [centre est](https://www.openstreetmap.org/way/807597642), de [Rabelais ouest](https://www.openstreetmap.org/way/265188400), de [Rabelais est](https://www.openstreetmap.org/way/265194504) et de la [liaison](https://www.openstreetmap.org/way/265187088) proviennent des [contributeurs d’OpenStreetMap, ODbL](https://www.openstreetmap.org/copyright). Les points de passage sont reportés sur les murs du jeu. L’entrée est de la cour Rabelais est décalée de 82 cm le long du mur intérieur pour dégager le retour du bâtiment. Le [plan du Village publié par Paris Commerces](https://www.pariscommerces.fr/realisations/commerces-village-saint-paul-paris-4e) donne l’enchaînement des cours. Les autres entrées du Village sortent de cette intervention.

## Vues de référence

Les images suivantes proviennent de Panoramax OpenStreetMap France sous [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/). Les liens renvoient aux originaux de consultation. Aucune photo ni marque commerciale n’est intégrée au jeu.

| Prise de vue | Éléments observés |
| --- | --- |
| jerome92370, 5 avril 2026, [rue des Jardins-Saint-Paul](https://panoramax.openstreetmap.fr/api/pictures/97dd3586-c775-4b0a-89eb-fe0d7a71d502/sd.jpg) et [arc surbaissé](https://panoramax.openstreetmap.fr/api/pictures/3f0d245d-3e60-42b5-be7a-b253fc0d4601/sd.jpg) | Pierre, linteaux et lanternes sur potences. |
| jerome92370, 29 mars 2026, [porche central](https://panoramax.openstreetmap.fr/api/pictures/d4463eb8-0e43-4cd7-9445-40e0dacefe3a/sd.jpg), [sortie vers la cour](https://panoramax.openstreetmap.fr/api/pictures/e7d08435-7acf-4e65-8134-7672e79e0c86/sd.jpg), [vers la rue Saint-Paul](https://panoramax.openstreetmap.fr/api/pictures/84642b33-6b94-49bb-a90a-287de6f00367/sd.jpg) | Sol en briques, solives sombres, portes et menuiseries verticales, galerie verte, caniveaux et bacs en bois. |
| jerome92370, 29 mars 2026, [galeries et bistrot](https://panoramax.openstreetmap.fr/api/pictures/6efaedcc-5121-40b2-9efb-bfa056c637ba/sd.jpg) et [allée centrale](https://panoramax.openstreetmap.fr/api/pictures/7445496c-819f-4745-b431-94b5906e4d32/sd.jpg) | Piliers massifs, marche en pierre, tables rondes et chaises pliantes. |
| jerome92370, 29 mars 2026, [cour Rabelais](https://panoramax.openstreetmap.fr/api/pictures/dc2d42ae-f131-4087-95e7-b1ecabdb1d20/sd.jpg) et [sortie est](https://panoramax.openstreetmap.fr/api/pictures/3ca8bdfb-ba50-4c7b-bd99-30d3af0d997a/sd.jpg) | Îlots plantés, terrasse abritée sous toile blanche, porte cochère et jardinières. |
| amicklew, 14 mai 2025, [rue Saint-Paul au sud](https://panoramax.openstreetmap.fr/api/pictures/5ef2e2b7-779c-4033-b4e5-81ac3354d88e/sd.jpg) et [au centre](https://panoramax.openstreetmap.fr/api/pictures/1418d1e4-a2a4-42ef-9461-be46e553d3a0/sd.jpg) | Entrées rectangulaires profondes et plaques rouges en façade. |

Les enseignes, les ouvrages de menuiserie et les plantations basses sont des interprétations. Les vitrines utilisent les intérieurs existants du simulateur. La représentation correspond aux passages ouverts. Les petits obstacles mobiles, notamment le potelet visible dans l’entrée est de Rabelais, sont omis pour le vol.

## Reproduction et contrôle CPU

NumPy et Shapely suffisent pour produire le calque depuis les mesures conservées. Pour vérifier aussi le relevé, placer la dalle `LHD_FXX_0653_6862_PTS_LAMB93_IGN69.copc.laz` dans le dossier `LIDAR` et utiliser laspy avec lazrs.

```sh
mkdir -p .work/controle-village
python3 tools/paris_village_survey.py "$LIDAR" --out .work/controle-village/mesures.json
cmp tools/paris_village.json .work/controle-village/mesures.json
python3 tools/paris_village.py --source assets/paris --out .work/controle-village/village.ikh
cmp assets/paris/village.ikh .work/controle-village/village.ikh
ctest --test-dir build -R '^village$' --output-on-failure
```

La copie sur base 52 824 donne 10 enregistrements, dont 8 blocs supplémentaires et 24 096 triangles ajoutés hors des deux blocs repris. Elle pèse 430 136 octets et son empreinte SHA-256 est `418288b6ef84dbf2039cae9a121196e945cb1a924ec289ed58d4184ea2174c75`. Les fichiers de mesures et de géométrie ont été régénérés à l’identique.

Le [test CPU](../../tests/village.cpp) exerce les quatre porches dans les deux sens et la liaison des cours avec le gabarit du drone puis une sphère de 90 cm de rayon. Il sonde le sol tous les 10 cm au plus, les obstacles, les loggias, les tables et les quatre toits. Les 4 995 contrôles sont passés sur cette copie isolée. Aucun résultat graphique n’en est déduit.

Le repère local est `Frame(5216.97, 426.31, -1.053)`, avec u vers le nord-est et v vers la rue Saint-Paul. Les points du test sont dans l’ordre (u, v, Y). Le couloir de liaison est libre à v = 3,45 m et Y = 9,70 m entre u = −35 et u = 2,70 m. La traversée Rabelais contourne les arbres en passant à u = −40,3 m avant de revenir vers le porche est.
