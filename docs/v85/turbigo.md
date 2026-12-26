# L’éventail de Turbigo face à Saint-Eustache

Depuis le bas de Montorgueil, on peut monter au palier devant les Halles, tourner vers l’église en longeant la jardinière ou poursuivre jusqu’à la terrasse supérieure. En redescendant, l’angle du Florida annonce le [début de la rue Montmartre](montmartre.md).

## Relevés

Les axes [626349260](https://www.openstreetmap.org/way/626349260), [626349259](https://www.openstreetmap.org/way/626349259) et [626349257](https://www.openstreetmap.org/way/626349257) décrivent les trois pans de la première volée. Chacun indique **12 marches**. Les polygones 626349262 et 626357837 délimitent les paliers, le [polygone 1047716917](https://www.openstreetmap.org/way/1047716917) situe le retour de la jardinière Saint-Eustache. Attribution © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, même extrait que [Montorgueil](../v84/README.md).

Le [LiDAR HD IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0, provient de la [dalle 0652_6863](https://data.geopf.fr/telechargement/download/LiDARHD-NUALID/NUALHD_1-0__LAZ_LAMB93_KE_2025-06-06/LHD_FXX_0652_6863_PTS_LAMB93_IGN69.copc.laz). L’emprise X 4 115 à 4 169 m et Z −691 à −640 m dans le [repère local](bourse.md) contient 53 653 retours dont 24 730 de classe sol. L’orthophotographie IGN du quartier sert à vérifier l’emprise générale. Les photographies de la porte Saint-Eustache montrent un autre escalier, qui descend vers le Forum. Aucune photo au sol vérifiée ne permet ici de compter les marches du palier supérieur.

Les hauteurs ci-dessous sont les médianes de classe sol dans des disques de 54 cm de rayon, aux extrémités des axes OSM. Les trois valeurs suivent les pans d’ouest en est.

| Position | Mesures en mètres au-dessus de la référence du jeu | Hauteur retenue |
| --- | --- | ---: |
| Départ rue de Turbigo | 7,48 / 7,36 / 7,43 | 7,40 m |
| En haut de la première volée | 9,05 / 9,03 / 8,98 | 9,06 m |
| En bas de la volée supérieure | 9,11 / 9,10 / 9,12 | 9,06 m |
| Terrasse supérieure | 10,37 / 10,39 / 10,36 | 10,42 m |

Les chemins [626357834](https://www.openstreetmap.org/way/626357834), [626357841](https://www.openstreetmap.org/way/626357841) et [626357836](https://www.openstreetmap.org/way/626357836) annoncent respectivement 5, 5 et 12 marches sur trois pans contigus de même dénivelée. La seconde volée utilise **9 marches interprétées**, environ 15 cm de hauteur sur 33 cm de profondeur au centre. Les deux angles partagent ainsi chaque nez de marche. Les mains courantes, les couleurs des pierres et la végétation sont aussi interprétées. Côté est, le tracé s’adapte aux angles du bloc 15420. Le passage de service derrière le [portail à accès interdit](https://www.openstreetmap.org/node/5913301998) demeure fermé.

## Contrôle CPU

Le [générateur du pavage](../../tools/paris_montmartre_sol.py) appelle la [découpe de l’escalier](../../tools/paris_turbigo.py) sur la dalle 1712 après avoir posé la chaussée. Les marches, les paliers et les deux niveaux de la jardinière remplacent le terrain. Chaque contremarche possède sa face verticale. Les sommets de la limite extérieure gardent leur hauteur. Le contrôle des triangles compactés compare l’emprise et l’aire totale au carré de 128 m de côté.

Le [test](../../tests/turbigo.cpp) vérifie 79 niveaux et 28 balayages directionnels avec le gabarit du drone. Les parcours couvrent les trois pans de chaque volée, les deux côtés de la rampe centrale inférieure, la liaison entre paliers et la bifurcation vers Saint-Eustache. Un balayage transversal doit toucher la rampe. Deux vues utiles pour comparer les états successifs sont (4 145, 11, −680) vers (4 126, 8, −657) et (4 141, 24, −678) vers (4 141, 9, −670).
