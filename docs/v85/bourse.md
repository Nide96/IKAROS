# Porte du Louvre, au pied de la Bourse de Commerce

La cuvette visible depuis le jardin correspond à la [sortie 8 de Châtelet–Les Halles](https://www.openstreetmap.org/node/5914444314). Le terrain suivait la profondeur de cette entrée, mais ses grands triangles reliaient le parvis à la cour basse sans représenter les marches. Le [générateur](../../tools/paris_bourse_sol.py) restitue les deux cheminements de part et d’autre de la rampe centrale en pierre, les deux escaliers mécaniques, les jardins en gradins, le mur courbe à bandeaux et son garde-corps. La descente reste praticable dans les deux sens jusqu’aux portes vitrées. Les escaliers mécaniques sont fixes. Les couloirs souterrains de la station restent hors du modèle.

## Implantation

Les trois volées de pierre suivent les chemins [569285574](https://www.openstreetmap.org/way/569285574), [1051141241](https://www.openstreetmap.org/way/1051141241) et [1051141243](https://www.openstreetmap.org/way/1051141243), soit 20, 15 et 15 marches. Les chemins [626482711](https://www.openstreetmap.org/way/626482711) et [626482712](https://www.openstreetmap.org/way/626482712) donnent les deux sens mécaniques. Les emprises 626482709, 626482710 et 626484093 renseignent les plantations et le [mur 626482707](https://www.openstreetmap.org/way/626482707) donne la courbure de la façade. © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, même extrait que [Montorgueil](../v84/README.md).

L’extraction du [LiDAR HD de l’IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0, provient de la [dalle 0651_6863](https://data.geopf.fr/telechargement/download/LiDARHD-NUALID/NUALHD_1-0__LAZ_LAMB93_KE_2025-06-06/LHD_FXX_0651_6863_PTS_LAMB93_IGN69.copc.laz). L’[empreinte du fichier](../../tools/paris_lidar.py) est commune à la reconstruction précédente des Halles. Les limites X 3 886 à 3 948 m, Z −602 à −562 m englobent 43 152 retours dont 23 034 de classe sol. En Lambert-93, X = Est − 647 900, Z = 6 862 100 − Nord et Y = altitude IGN69 − 26,9 m.

Profil depuis (3 896,75, −589,17) vers (3 912, −579,50), sur 66 cm de chaque côté de l’axe, en retenant les retours sous Y = 10 m.

| Distance au départ | Médiane IGN en jeu | Niveau retenu |
| --- | ---: | ---: |
| −1 à 0 m, parvis | 8,91 m | 8,92 m |
| 6 à 7 m, premier palier | 5,73 m | 5,73 m |
| 12 à 13 m, deuxième palier | 3,34 m | 3,34 m |
| 18 à 19 m, cour basse | 0,92 m | 0,91 m |

La [vue plongeante de France-Voyage](https://www.france-voyage.com/visuals/photos/quartiere-halles-36584_w600.webp) et la [contre-plongée de Jürgen Reichmann vers la colonne Médicis](https://www.juergen-reichmann.de/europa/f/paris_1er_arrondissement_3/1702941/) guident les bandeaux, les luminaires, les rampes et les plantations. Dates de prise de vue non vérifiées. Les proportions de ces détails, les vitrages, la largeur des marches et les 40 marches par escalier mécanique sont interprétés. Les photographies restent la propriété de leurs auteurs, sans redistribution.

## Vérification

Sur la dalle 1774 héritée du calque de la Bourse, 381 faces sont remplacées sur 717,90 m² par 643 faces de terrain. Le générateur vérifie après conversion en simple précision que l’union des triangles couvre le carré entier de 16 384 m² et que leur somme conserve la même aire. Les arbres du jardin et le bâtiment de la Bourse conservent leurs blocs.

Au retour de la boucle « Bourse 3 », huit marcheurs longent la bordure du nouveau parvis. Un échantillonnage de la trajectoire tous les 2 cm a révélé un écart maximal de 2,44 cm au sol. Le [profil de marche](../../src/street_motion.hpp) remonte de 1 cm à cette extrémité seule, sans déplacer la boucle. Sur les 1 706 positions contrôlées, le nouvel écart maximal est de 1,44 cm. Le seuil du test de population reste fixé à 2,2 cm.

Le [test CPU](../../tests/bourse_sol.cpp) contrôle 191 niveaux et 42 balayages directionnels avec le gabarit du drone. Les marches en pierre et la cour basse portent le drone. Les marches mécaniques sont des obstacles. La sonde vérifie aussi le contact avec la main courante, le mur, le garde-corps et les portes fermées. Pour le contrôle visuel, regarder depuis (3 919, 12,4, −594) vers (3 917, 9,3, −582), puis depuis la cour en (3 921, 3,8, −578) vers (3 910, 7, −586).
