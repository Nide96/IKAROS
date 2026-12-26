# Louvre et Tuileries · deux niveaux de vol

**Sous le pont du Carrousel**, se décaler de 3,34 m vers la Seine en abordant la culée, puis passer entre le mur et la borne noire. Le chemin de halage retrouve le niveau de ses deux seuils. La voûte, le tablier et les appuis du pont restent en place. La borne du bloc 45313 descend de 1,48 m sur son nouvel appui sans bouger horizontalement.

**Avenue du Général Lemonnier**, la descente depuis Rivoli débouchait sur une falaise. Les deux rampes rejoignent désormais le tunnel sous la terrasse sur un profil de 269 m, dont 170 m couverts. Les deux sens de vol passent par le tube principal et par la file de service. Les grilles bordent le haut de la tranchée. Les marquages font partie de la chaussée, sans plan de peinture superposé. Les barreaux fins sont réservés aux vues proches. La signalisation routière, les piles centrales, les trois ventilateurs et les luminaires sont des éléments de décor fixes. Le raccord latéral vers le parking, la circulation motorisée dans le souterrain et l’éclairage dynamique de ses lampes restent à traiter. Le tunnel des Tuileries sur le quai Aimé Césaire est un autre ouvrage.

**Place du Louvre**, le trottoir longe une bande plantée et une bordure à hauteur distincte de la chaussée. Onze jeunes arbres de la place et douze du port conservent leurs positions, leurs essences et leurs orientations. Le modèle réduit abaissait les premières branches jusqu’à hauteur de tête. Le [générateur](../../tools/paris_berges92.py) prolonge chaque fût avec un tronçon physique et ajuste la couronne. Les quais des Tuileries et Aimé Césaire, l’allée du Bord de l’Eau et la promenade en aval du Carrousel reçoivent quatre raccords de sol de 12, 11, 36 et 38 m.

## Les 102 stations examinées

Résultat de la [sonde](../v88/sonde.cpp) sur ce seul calque après les quatre quartiers v91. Les 37 alertes levées incluent 25 contacts supprimés. Aucune nouvelle alerte. Les écarts mesurés à deux mètres du chemin restent inscrits dans le relevé dès que la sonde franchit le bord de l’ouvrage.

| Voie | [Avant](../v91/alertes.csv) | Après | Explication |
|---|---:|---:|---|
| Port du Louvre | 48 | 33 | Six raccords et quatorze contacts corrigés, dont cinq stations également en dévers. Les 33 cas sont détaillés ci-dessous. |
| Quai Aimé Césaire | 32 | 31 | Raccord à la grille corrigé. Les 31 transects restants franchissent le garde-corps vers la voie basse, entre X 2796,40 et 2876,30. |
| Pont Royal | 1 | 1 | La mesure transversale quitte le tablier à X 2975,46. Appui vérifié sur la chaussée. |
| Place du Louvre | 11 | 0 | Chaussée et trottoir différenciés, couronnes relevées. |
| Allée du Bord de l’Eau | 5 | 0 | Pied du mur de terrasse repris aux deux inflexions. |
| Avenue du Général Lemonnier | 3 | 0 | Pente et murs de la tranchée rétablis. |
| Quai des Tuileries | 2 | 0 | Pied de mur et bordure raccordés côté Concorde. |
| **Total** | **102** | **65** | **27 contacts avant et 2 après.** |

Les 33 stations du port se répartissent en quatre groupes.

- À X 2973,65, le trait OSM touche la naissance de l’arche du pont Royal. Le [test du port](../../tests/port91.cpp) passe côté Seine, à 2,23 m de l’axe.
- À X 3015,96, un arbre inventorié à X 3016,12 et Z −372,16 occupe le chemin. Le test contourne le tronc côté fleuve.
- De X 3333,22 à 3364,15, douze sondes touchent la rampe de liaison du [quai v90](../v90/quais.md). Les deux niveaux doivent rester distincts.
- De X 3423,61 à 3452,08, puis de 3531,46 à 3559,45 et de 3611,97 à 3688,36, les 19 sondes transversales atteignent la pente de rive. À X 3642,69 par exemple, le sol vaut 1,88 m sur l’axe, 1,83 m à 50 cm vers la Seine et environ 0 m à deux mètres. Le test vérifie les appuis sur le chemin et à 45 cm de décalage. Élargir le chemin jusqu’à la seconde sonde empiéterait sur le fleuve.

## Sources et part d’interprétation

- © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Tunnel [14882405](https://www.openstreetmap.org/way/14882405) et [655981043](https://www.openstreetmap.org/way/655981043), rampes 14882406 et 318380798, file latérale 655981041 et 655981044. Chemin couvert [54201555](https://www.openstreetmap.org/way/54201555), accès 54201721 et 54201553. Place 1330489192, quais 179123285 et 468885444, allée 96233361 et 964866607.
- IGN LiDAR HD, Licence Ouverte 2.0. Même repère Lambert-93 et IGN69 que le [relevé des quais](../v90/quais.md), dalles 0650 et 0651, rangées 6862 et 6863. Premier quartile des retours de terrain à 48 cm du point étudié. Sous les deux ouvrages, le laser voit surtout la couverture. Les seuils guident l’interpolation du niveau bas. L’épaisseur du plafond, les bordures, le rythme et la forme des montants sont interprétés.
- [Ville de Paris, arbres](https://opendata.paris.fr/explore/assets/les-arbres/), ODbL 1.0, inventaire du jeu. Contrôle de l’étagement des retours IGN sur 1,40 m autour de chaque implantation. Place du Louvre, les sommets retenus sont entre 5,38 et 7,48 m au-dessus du sol. Sur le port, la proximité du mur et de grands arbres mêle les échos. Les hauteurs de 5,20 à 6,10 m des jeunes sujets y sont estimées par alignement.
- Chabe01, [avenue du Général Lemonnier, vues 1 à 4 du 27 juillet 2025](https://commons.wikimedia.org/wiki/Category:Tunnel_de_l%27avenue_du_G%C3%A9n%C3%A9ral-Lemonnier), [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/). Repérage des trois disques d’interdiction et du panneau de stationnement côté nord, des grilles, des poteaux groupés à la bifurcation, des ventilateurs et de la disposition des éclairages. Aucune image embarquée. Pour le pont du Carrousel, les mesures s’appuient sur les profils de rive et la voûte du jeu. Aucun nouveau cliché rapproché de sa culée.

## Reproduction et contrôles sur CPU

Avec l’environnement Paris, avant assemblage, exécuter `python3 tools/paris_berges92.py --out .work/berges92/berges92.ikh`. La base s’arrête à `follereau.ikh` avec 53 887 blocs. Le nom intégré est `berges.ikh`. Le calque intermédiaire comporte 26 enregistrements, dont 9 nouveaux blocs à réindexer en cas de changement d’ordre.

Les 11 dalles de terrain conservent leurs limites jointives. La tuile 1896 réutilise la [coupe de rive v91](../v91/port.md) à 16 cm au-dessus de l’eau sur 44 m. Les sommets immergés sont identiques et l’écart maximal du trait de rive vaut 0,087 mm pour un seuil de rejet de 0,2 mm. Sur les autres dalles humides, les triangles touchant le fleuve sont inchangés.

Le [test berges92](../../tests/berges92.cpp) contrôle 3 738 appuis, 19 528 balayages dans les deux sens et 69 contacts attendus. Il passe par quatre lignes de vol dans le tunnel à 42 cm, 2 m et 3,64 m du sol, ainsi que par trois lignes sous le Carrousel. Les tests `quais90`, `port91`, `guichets` et `ponts` passent aussi sur cette carte de 53 896 blocs. Les vues géométriques sur CPU ne mesurent ni la lumière finale ni les performances de la Radeon.

### Recalage des marcheurs après assemblage

Les tests `paris_life` et `crowd` ont relevé un décalage atteignant 6,1 cm au retour de la boucle du beffroi. Le profil de sol correspondait à l’ancien bord du trottoir. Un balayage latéral tous les 10 cm a permis de déplacer la boucle de 80 cm vers l’est, perpendiculairement à son axe. Sur les deux sens et trois positions latérales, les appuis échantillonnés tous les 6 cm restent à moins de 1,2 cm du profil et ne heurtent aucun obstacle. Les six piétons conservent leurs horaires, leur vitesse et leur nombre. Les seuils de contrôle sont inchangés.
