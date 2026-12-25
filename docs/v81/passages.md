# Traversée de la rue Éginhard

Depuis la rue Saint-Paul, on voit la fontaine au bout de la ruelle. Le drone franchit l’arc de pierre, passe sous le plafond plat et longe les baies cintrées face à la grille du jardin. Pour sortir rue Charlemagne, il faut tourner à gauche avant la fontaine. Dans l’autre sens, on remonte entre les deux portails en fer et les vitrines avant de tourner à droite.

## Origine de la fermeture

Le tracé OpenStreetMap suit [l’entrée](https://www.openstreetmap.org/way/56159574), le [passage sous l’immeuble](https://www.openstreetmap.org/way/56159571), [la ruelle](https://www.openstreetmap.org/way/56159588) puis le [retour vers Charlemagne](https://www.openstreetmap.org/way/56159575). Le segment couvert de 8,20 m allait de X 5 287,84, Z 365,32 à X 5 280,37, Z 361,94. La carte dressait deux façades jusqu’au sol aux points X 5 287,1, Z 365,0 et X 5 279,6, Z 361,6. Chaque façade arrêtait les sondes au centre et à 0,56 puis 1,15 m de part et d’autre, à cinq hauteurs entre 1,23 et 4,52 m au-dessus du terrain.

Le [générateur](../../tools/paris_eginhard.py) retrouve les triangles **502, 503, 506 et 507** du bloc 17449 de `metro.iks` par comparaison de tous leurs attributs avec la dernière version chargée. Leur empreinte SHA-256 initiale est `44478a4b9d6df7c947c7396218fb65fae7f5e5d7f398fdc9a94f0ffb8a322c54`. La reprise des parties basses conserve les sommets supérieurs, les deux murs mitoyens et la toiture. Les autres faces, dont les coupes précédentes du secteur Saint-Paul, restent inchangées. Sous le bâtiment, les piédroits dégagent 2,96 m entre les parements et la sous-face atteint Y 11,56 m. Ces dimensions sont des interprétations des photos adaptées aux murs existants.

Le [modèle](../../tools/paris_passages_detail.py) comprend le passage, les plaques, les appliques sans nouvelle source lumineuse, la grille du jardin, les vitrines et la fontaine avec sa niche et son bassin sec. Les deux accès, les parois, le plafond et le bassin conservent leurs collisions à distance. Le pavage et le caniveau reprennent environ 152,47 m² de la dalle 2233. Seuls des triangles de sol générique de matériau 5, sans marquage, couleur 175, 170, 155, sont admissibles. Les deux chaussées voisines restent intactes.

## Relevés

Les vues suivantes sont celles de jerome92370, [Panoramax OpenStreetMap France](https://panoramax.openstreetmap.fr/), 11 novembre 2025, [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/). Les photographies servent de repères visuels et ne sont pas redistribuées.

| Partie | Vues examinées | Repères utilisés |
| --- | --- | --- |
| Rue Saint-Paul | [Arc et plaque](https://panoramax.openstreetmap.fr/api/pictures/954525e5-13b1-4a9a-b974-f326cb08ccba/sd.jpg), [axe](https://panoramax.openstreetmap.fr/api/pictures/1f36836f-f4e6-4ffd-b393-bdcb89629cae/sd.jpg) | Arc surbaissé, linteau, deux bornes, caniveau au centre |
| Sous le bâtiment | [Retour intérieur](https://panoramax.openstreetmap.fr/api/pictures/bfdac373-ab14-421e-bf5c-a695b23e2341/sd.jpg), [sortie](https://panoramax.openstreetmap.fr/api/pictures/bbd8eb50-8c66-46f9-9792-8fb7e3c62d42/sd.jpg) | Plafond clair, panneaux moulurés côté nord, applique, perspective jusqu’à la fontaine |
| Coude | [Baies et grille](https://panoramax.openstreetmap.fr/api/pictures/b50f82f7-89e4-42a8-87c6-0016392c7e5c/sd.jpg), [fontaine](https://panoramax.openstreetmap.fr/api/pictures/759f1dd6-82b3-42cf-93c0-94009f411ff5/sd.jpg) | Porte verte, ferronnerie du jardin, volutes de pierre, vasque et volet voisin |
| Retour | [Portails](https://panoramax.openstreetmap.fr/api/pictures/6ac1ba12-cfd3-423e-aed1-e59a7de967c4/sd.jpg), [sortie rue Charlemagne](https://panoramax.openstreetmap.fr/api/pictures/12029728-75bf-415d-b0bc-983dc7072138/sd.jpg) | Impostes rayonnantes, oculus et bornes basses |

Le [relevé LiDAR HD IGN](../../tools/paris_passages_survey.py) exploite la dalle `LHD_FXX_0653_6862_PTS_LAMB93_IGN69.copc.laz`. Les coordonnées du jeu suivent X = E − 647 900, Z = 6 862 100 − N et Y = altitude IGN69 − 26,90 m. Le [résumé reproductible](../../tools/paris_passages.json) conserve l’empreinte de la dalle et les effectifs de chaque fenêtre.

| Zone | Classe IGN | Retours | Médiane Y en mètres |
| --- | --- | ---: | ---: |
| Seuil Saint-Paul | 2 | 23 | 7,880 |
| Sortie du passage | 2 | 27 | 8,140 |
| Grille du jardin | 2 | 86 | 8,400 |
| Coude | 2 | 38 | 8,680 |
| Fontaine | 2 | 20 | 8,755 |
| Vers Charlemagne | 2 | 40 | 8,590 |
| Toit du passage | 6 | 88 | 29,900 |
| Toit près du jardin | 6 | 59 | 19,360 |

Le faisceau aérien ne traverse pas l’immeuble. Le niveau du sol sous le porche est interpolé entre les deux seuils et se raccorde au terrain existant sur les côtés. Les deux fenêtres de toiture documentent les volumes conservés.

## Contrôles en vol

Le [test CPU](../../tests/passages.cpp) effectue 240 contrôles sur les données chargées par le jeu, dans les deux sens et avec le gabarit du drone. Il vérifie l’axe piéton, les dégagements latéraux, la sortie du coude, la présence du plafond, les façades au-dessus du passage, le fond de la ruelle et les six hauteurs du sol. Les positions suivantes en mètres tiennent compte de l’écart de 47 cm entre l’axe cartographique et le centre des murs du modèle.

| Repère | X | Y | Z |
| --- | ---: | ---: | ---: |
| Depuis Saint-Paul | 5292,93 | 10,05 | 368,14 |
| Sous le porche | 5282,18 | 10,05 | 363,27 |
| Jardin | 5272,16 | 10,25 | 358,74 |
| Avant la fontaine | 5262,23 | 10,50 | 354,25 |
| Vers Charlemagne | 5258,25 | 10,50 | 362,91 |
| Sortie | 5255,61 | 10,50 | 368,29 |

Le contrôle du secteur Rivoli–Saint-Antoine côté Seine a croisé les parois verticales chargées par le jeu et 5 574 segments de 2 102 chemins OpenStreetMap, soit 65,19 km après découpage, trottoirs et pistes inclus. Un second passage a testé 15 905 portions de 5 m au maximum au centre et à 70 cm de chaque côté, à 1,80 et 3 m au-dessus du terrain. Les contacts sur une seule ligne, les entrées d’immeubles, les impasses, les arbres et les escaliers exigent un examen individuel. Les parcours souterrains et privés sont exclus. Cette méthode permet de repérer les murs transversaux et ne garantit pas chaque dégagement latéral.

La nouvelle géométrie laisse libres les quatorze portions centrales de la rue Éginhard aux deux hauteurs. Le [passage Saint-Paul](https://parisrevolutionnaire.org/passage-saint-paul/) voisin se termine contre l’église. Son extrémité reste fermée.

### À examiner côté nord de Rivoli

Face au Louvre, les galeries piétonnes du **côté nord de Rivoli** sont hors du périmètre de cette intervention. Le contrôle a repéré des parois dans les blocs 13410, 13416 et 14017. Les [vues IGN du 8 mai 2025](https://panoramax.ign.fr/api/pictures/eb141b51-c30b-4b34-8050-3ac38c7b044e/sd.jpg) de immergis, Licence Ouverte 2.0, confirment les arcades à hauteur de Louvre–Rivoli.

| Chemin à contrôler ultérieurement | Repères X et Z en mètres |
| --- | --- |
| [1197114622](https://www.openstreetmap.org/way/1197114622) | 3472,6 et −569,2 puis 3606,8 et −501,3 |
| [1197114614](https://www.openstreetmap.org/way/1197114614) | 3629,6 et −490,1 puis 3646,7 et −481,7 |
| [1197114618](https://www.openstreetmap.org/way/1197114618) | 3698,2 et −455,6 puis 3732,8 et −438,1 |

## Régénération

Après installation des archives précédentes dans l’ordre du jeu, le résumé LiDAR fourni suffit pour générer le calque. La première commande recalcule ce résumé si la dalle est disponible localement.

```sh
python3 tools/paris_passages_survey.py "$IGN_LIDAR_HD" --out tools/paris_passages.json
python3 tools/paris_eginhard.py --source assets/paris --out assets/paris/passages.ikh
```
