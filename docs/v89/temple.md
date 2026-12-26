# Du passage Vendôme au square du Temple et aux Arts et Métiers

Depuis le **3 place de la République**, viser le porche en biais. Monter les six marches entre les mains courantes, puis lever les yeux. Le berceau vitré arrive en premier. Après une partie couverte, la grande verrière à deux pans précède la sortie rue Béranger. Dans l’autre sens, descendre de 1,05 m avant le dernier porche. Les deux portes sont ouvertes dans le jeu. Les 24 vitrines restent fermées.

Les trottoirs du square du Temple et ceux du musée constituent deux autres secteurs de travail. Le trajet complet entre ces secteurs reste à contrôler.

## Repères et limites

- **Vendôme** · Le passage mesure environ 57 m sur 4 m. La [grille de République](https://www.openstreetmap.org/node/711007598) donne un passage de 3 m mesuré perpendiculairement à l’axe de la galerie. L’axe suit les chemins [56983282](https://www.openstreetmap.org/way/56983282) et [372486666](https://www.openstreetmap.org/way/372486666). Les deux seuils et le trottoir est de Béranger sont raccordés au terrain. L’[escalier](https://www.openstreetmap.org/way/372486667) descend vers la place sur 2,02 m. Six marches de 17,5 cm et leur giron de 33,6 cm sont une interprétation entre les cotes extérieures. Le profil de chaque marche est inscrit dans les triangles de sol utilisés pour les collisions. Le nombre de travées, les marchandises, les impostes et la ferronnerie sont interprétés. La [cordonnerie](https://www.openstreetmap.org/node/12038064991) reprend le repère du numéro 8.
- **Square du Temple – Elie-Wiesel** · Quatre emprises de trottoir, cinq ouvertures entre des pans de grille verte et reprise du caniveau aux traversées. Quatre passages de 1 m suivent les largeurs indiquées par OpenStreetMap. L’ouverture de 3,20 m est estimée. Le kiosque, le bassin et la cascade existants sont conservés. Les grilles ne font pas le tour entier du parc.
- **Arts et Métiers** · Le trottoir sur Réaumur dessert l’entrée du **60 rue Réaumur**, devant le square du Général Morin. Le portail ouvert suit le tracé [56301527](https://www.openstreetmap.org/way/56301527). La grille du prieuré sur Saint-Martin reste fermée. Les accès privés, le chevet et les tours sont préservés. Ni le chemin privé au-delà du portail du musée ni ses salles n’ont été reconstruits.

### Relevé LiDAR

Les hauteurs du jeu correspondent aux altitudes IGN69 moins 26,90 m. Le [contrôle des coupes](../../tools/paris_temple89_survey.py) extrait les retours du sol classés 2 devant chaque porte puis les retours des toits à moins de 25 cm de l’axe. Les cotes intérieures sous toiture sont estimées.

| Position | Retours | Médiane | Modèle |
| --- | ---: | ---: | ---: |
| Rue Béranger | 46 | 11,405 m | 11,40 m |
| Place de la République | 75 | 10,340 m | 10,35 m |
| Faîtage des deux pans | 71 | 22,940 m | 22,94 m |
| Sommet du cintre | 33 | 21,460 m | 21,46 m |

Le berceau à douze facettes est symétrique. Les relevés latéraux sont asymétriques. À 1 m de part et d’autre de l’axe, le modèle atteint 21,10 m contre 21,09 m et 20,15 m pour les médianes. L’incertitude atteint donc 95 cm sur le flanc positif.

## Contrôles fonctionnels sur CPU

La [sonde de voirie](../v88/sonde.cpp) balaie une corde de 2 m dans les deux sens à 1,80 m au-dessus du terrain. Le [relevé ciblé](../../tools/paris_temple89_check.py) reprend le pas des [alertes initiales](../v88/alertes.csv) et ajoute quinze axes de trottoirs et d’allées. Le comptage concerne les stations, pas les obstacles distincts.

| Axe | Stations | Contacts avant | Contacts après |
| --- | ---: | ---: | ---: |
| Vendôme côté Béranger | 18 | 5 | 0 |
| Vendôme côté République | 5 | 2 | 0 |
| Trottoirs et allées | 470 | 3 | 3 |
| Total | 493 | 10 | 3 |

Les trois contacts de voirie inchangés correspondent à deux lampadaires du bloc 48246 sur la voie 1190149030 et à un arbre du bloc 41333 sur la voie 1190148965. Les grilles ont été ajustées côté square pour laisser libre la trajectoire longitudinale des piétons. Les profils de circulation et les trajets des acteurs ne changent pas. Le relevé porte sur les obstacles statiques.

Le [test temple89](../../tests/temple89.cpp) effectue 94 balayages libres, vérifie 798 appuis, 506 contacts avec les parois, 200 contacts sur les verrières et la fermeture du prieuré. Dans Vendôme, la coque traverse aux hauteurs de 42 cm, 1,65 m, 2,45 m et 3 m, dans les deux sens, sur l’axe et à 68 cm de chaque côté. Le contrôle des [superpositions de pierre et de zinc](../../tests/test_paris_verrieres.py) appliqué au calque ne trouve aucun conflit à 1 mm près. Les 36 423 triangles des blocs ajoutés ne contiennent ni doublon exact ni triangle dégénéré.

Quatorze cadrages ont été comparés avant et après sous Embree. Ils isolent la géométrie sans les textures des façades, les arbres instanciés ni les acteurs. Ces contrôles ne mesurent pas les performances graphiques.

| Vue | Œil X, Y, Z | Cible X, Y, Z | Champ horizontal |
| --- | --- | --- | ---: |
| République | 5478.612, 12, −1026.469 | 5474.157, 13, −1021.334 | 80° |
| Escalier | 5472.251, 11.8, −1020.964 | 5466.878, 12.1, −1018.263 | 80° |
| Berceau | 5453.213, 13, −1012.065 | 5457.664, 17, −1014.377 | 80° |
| Grande verrière | 5429.101, 13, −1002.329 | 5439.236, 17, −1006.604 | 80° |
| Square | 5273.4, 10.02, −792.1 | 5266, 9.52, −790 | 95° |
| Musée | 4829.9, 8.8, −937.5 | 4826.2, 8.01, −945.2 | 105° |

## Reconstruction

Le [générateur](../../tools/paris_temple89.py) et les [trottoirs](../../tools/paris_temple89_sol.py) repartent des 53 564 blocs après `vivienne.ikh`. Ils reprennent les bâtiments 14384 et 14385 et les dalles 1524, 1525, 1588, 1589, 1594, 1656, 1657, 1720 et 1721. La [découpe du terrain](../../tools/paris_guichets_sol.py) vérifie les arêtes exposées et la conservation des surfaces après quantification. L’[assemblage commun](../../tools/paris_quartiers89.py) réindexe les 30 ajouts avant installation sous le nom `templecour.ikh`.

```sh
mkdir -p .work/temple89
python3 -B tools/paris_temple89.py --out .work/temple89/temple89.ikh
python3 -B tools/paris_temple89_survey.py "$source_lidar"
g++ -std=c++20 -O2 -Isrc docs/v88/sonde.cpp -lz -o .work/temple89/sonde
python3 -B tools/paris_temple89_check.py "$source_osm/paris.osm.pbf" .work/temple89/sonde
```

## Sources

- Données © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, et LiDAR HD IGN, Licence Ouverte 2.0, dalles 0653_6863 et 0653_6864. Coordonnées locales en mètres Lambert-93, X = Est − 647900 et Z = 6862100 − Nord.
- [Passages et Galeries](https://passagesetgaleries.fr/passage-vendome/) pour les dimensions, les adresses et le statut privé du passage. [Paris Capitale](https://www.paris-cap.fr/passagevendome) pour les deux profils de verrière. [Paris la douce, mars 2019](https://www.parisladouce.com/2019/03/paris-passage-vendome-decrepitude-dun.html) pour le porche sur la place. La restitution représente le passage ouvert.
- [Ville de Paris](https://www.paris.fr/lieux/square-du-temple-elie-wiesel-2425) pour les grilles vertes et la signalétique. [Musée des Arts et Métiers](https://www.arts-et-metiers.net/musee/horaires-et-acces) pour l’accès public, [square du Général Morin](https://www.arts-et-metiers.net/musee/y-t-il-un-jardin-devant-le-muam-musee-des-arts-et-metiers) pour la distinction entre jardin et musée. Aucune photographie n’est redistribuée.
