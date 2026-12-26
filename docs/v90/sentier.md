# 2ᵉ · Les quatre galeries latérales des Panoramas

Décoller rue Saint-Marc avec `./jouer.sh --panoramas`. En arrivant sous le premier bandeau « Galerie Montmartre », prendre à droite sous l’ancienne grille, à environ 1,8 m du sol. Continuer jusqu’à la rue Montmartre ou tourner à gauche dans la galerie Saint-Marc. Au fond, suivre les Variétés vers la gauche, recroiser la nef et ressortir rue Vivienne. La galerie Feydeau rejoint la rue Saint-Marc à l’ouest. Cette boucle emprunte les deux croisements historiques de la nef à 25,3 et 58,4 m de l’origine locale.

Le [calque](../../tools/paris_sentier90.py) ouvre quatre accès sur rue et quatre traversées de grilles intérieures. Il conserve les jambages, les enseignes et la verrière principale. Les axes secondaires totalisent environ 259 m. Six verrières à deux pans couvrent 100,95 m. Le reste passe sous des immeubles ou des couvertures basses. Les 37 travées de vitrines ont un fond, une vitrine et des objets en relief. Les portes des commerces restent fermées. Le défi des Grands Boulevards, les trajectoires des piétons et les trois cartes gardent leurs réglages précédents.

## Relevés et interprétation

Les axes et les points de commerce proviennent du même extrait que [Montorgueil](../v84/README.md), © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Voies [Montmartre](https://www.openstreetmap.org/way/706396104), [Variétés ouest](https://www.openstreetmap.org/way/706396105), [Variétés est](https://www.openstreetmap.org/way/1309063307), [Feydeau](https://www.openstreetmap.org/way/706396106) et [Saint-Marc](https://www.openstreetmap.org/way/706396108). Les quatre nœuds d’entrée OSM sont 620894758, 620845452, 620845455 et 620845453. Les percements suivent les façades du modèle, avec le biais propre à chaque mur.

Le [relevé LiDAR](../../tools/paris_sentier90_survey.py) exploite les dalles IGN LiDAR HD 0651_6864 et 0652_6864, Licence Ouverte 2.0. Hauteurs en mètres dans le jeu, NGF IGN69 diminué de 26,90 m. Chaque échantillon de seuil couvre six mètres dans l’axe et quatre en travers. Le décile bas est calculé sur tous les retours du rectangle. La classe 2 indique combien reviennent du sol.

| Entrée | Classe 2 / total | Décile bas | Sol retenu |
|---|---:|---:|---:|
| Galerie Montmartre | 88 / 388 | 8,85 | 8,86 |
| Galerie des Variétés | 75 / 430 | 10,10 | 10,10 |
| Galerie Feydeau | 69 / 345 | 9,91 | 9,91 |
| Galerie Saint-Marc | 116 / 271 | 9,32 | 9,32 |

Les coupes tous les 2 m guident les faîtages, entre 18,65 et 19,86 m. Les tronçons sous toiture haute restent couverts. À Feydeau, la faible couverture des retours sur le toit bas ne permet pas de trancher sur le vitrage. Le plafond est opaque. Les hauteurs intérieures entre les seuils et les croisements sont interpolées. Largeur de 2,48 m, passage sous les enseignes à 2,635 m, ferronneries, étages et rythme des vitrines sont des interprétations. Les noms suivent notamment les points 620894718, 11805375069, 13893665433 et 1373984769 avec des ajustements aux travées. Les autres intitulés de métiers sont génériques. La palette et les éléments de façade prolongent les [références des Panoramas](../v86/boutiques.md). Aucune nouvelle prise de vue au sol n’a confirmé l’état précis des grilles ou la décoration des boutiques.

## Les 71 stations signalées dans le 2ᵉ

La [sonde](../v88/sonde.cpp) utilise la même corde de 2 m, à 1,80 m du sol, et les deux déports latéraux de 2 m. Avec ce seul calque sur la base de 53 672 blocs, le [relevé](../v88/releve.py) ramène les alertes de 71 à 24 et les contacts de 34 à 20, sans nouvelle station signalée dans le 2ᵉ.

| Voie | Avant | Après | Diagnostic |
|---|---:|---:|---|
| Passage des Panoramas | 30 | 0 | Les déports rencontraient le relief derrière les vitrines. Prolongement des sols sous les étalages, conservation du pavage central. |
| Galerie Montmartre | 11 | 0 | Deux embranchements, accès sur rue et trois verrières. |
| Galerie des Variétés | 3 | 0 | Passage au droit des enseignes, porche ouest et deux verrières. |
| Galerie Feydeau | 1 | 0 | Retour vers la rue Saint-Marc. |
| Galerie Saint-Marc | 2 | 0 | Raccord des deux branches est et verrière. |
| Passage Sainte-Foy | 4 | 4 | Dénivelé des [treize marches et du palier](../v89/foy.md). Aucun contact sur les quatre cordes. Conserver l’escalier. |
| Rue Ménars | 2 | 2 | Les deux cordes touchent la même couronne d’arbre, bloc 38601, triangle 331. Conserver l’arbre. |
| Galerie du Caire | 2 | 2 | Deux extrémités, blocs 14160 et 14186. |
| Passage du Caire | 3 | 3 | Une façade du bloc 14186 et deux du bloc 14212. |
| Galerie Sainte-Foy | 1 | 1 | Branche du Caire, bloc 14186. À distinguer du passage Sainte-Foy. |
| Cité Montmartre | 3 | 3 | Deux façades du bloc 14107. |
| Cité Beaurepaire | 1 | 1 | Façade du bloc 14162. |
| Impasse Saint-Denis | 2 | 2 | Deux faces du bloc 14188. |
| Passage de la Trinité | 1 | 1 | Face 325 du bloc 14214, largeur OSM de 1,60 m. |
| Cour Greneta | 1 | 1 | Face 75 du bloc 15502. |
| Passage du Ponceau | 1 | 1 | Face 40 du bloc 14212. |
| Cour du Roi François | 1 | 1 | Face 425 du bloc 14213. |
| Passage Lemoine | 2 | 2 | Façades des blocs 14236 et 14212. |

### Caire, prochaine reconnaissance

Pour chaque station, la cellule centrale occupe 1 m le long du tracé et 1,36 m en travers. Le relevé s’étend aussi à quatre cellules de chaque côté. Les altitudes et les retours expliquent pourquoi la suite demande une étude de tout le réseau.

| Voie OSM | X et Z | Face du modèle | Retours au sol / total | Décile bas et médiane |
|---|---|---|---:|---|
| 29976836 | 4341,76 et −1218,35 | 14160 / 737 | 3 / 12 | 11,57 et 19,33 |
| 1381330700 | 4357,77 et −1212,28 | 14186 / 427 | 6 / 9 | 11,28 et 11,31 |
| 29976836 | 4400,29 et −1242,54 | 14186 / 573 | 5 / 27 | 10,80 et 18,62 |
| 29920290 | 4409,92 et −1192,53 | 14186 / 315 | 0 / 41 | 24,12 et 26,12 |
| 1381330702 | 4509,78 et −1152,38 | 14212 / 231 | 5 / 23 | 8,68 et 16,52 |
| 1381330704 | 4532,12 et −1157,86 | 14212 / 270 | 10 / 29 | 8,13 et 9,65 |

Les profils à l’ouest montrent du sol et une couverture basse à proximité de bâtiments hauts. La galerie Sainte-Foy passe sous du bâti haut sans retour de sol dans la cellule. À l’est, la voie 1381330702 a des retours en hauteur malgré l’absence de mention de couverture sur cette portion OSM. Les six contacts sont bien des obstacles dans la simulation. Les retours au sol seuls ne déterminent ni la position des seuils ni les grilles ouvertes. Ces façades restent intactes dans ce lot.

## Vérification CPU et reconstruction

Le [test](../../tests/sentier90.cpp) vérifie 180 balayages de coque dans les deux sens, 3 159 appuis au sol, 1 626 contacts latéraux et 490 positions sur les deux pans des verrières avec contrôle du dégagement inférieur. Le [gabarit historique](../../tests/boulevards_gabarit.cpp) contrôle aussi les traversées aux jonctions des Panoramas. Ces balayages statiques ne mesurent ni la fluidité sur Radeon ni le comportement des passants. Les vues géométriques sur CPU ont guidé le contrôle des quatre portes. Les pignons des verrières sont rentrés de 18 mm par rapport aux raccords de zinc pour éviter les faces superposées. Les retours des linteaux sont coupés selon le biais des façades pour dégager les quatre enseignes en contre-plongée.

Le [vol Acro des Grands Boulevards](../../tests/boulevards.cpp) passe les 26 repères sur 818,539 m et 11 520 images de simulation. Écart latéral maximal de 13,35 cm. Ce vol emprunte la nef principale. Les quatre galeries annexes ont été contrôlées par balayage de coque.

Le générateur lit les calques jusqu’à `templecour.ikh` inclus. Il remplace trois dalles de terrain, trois blocs bâtis et quatre blocs d’ossature et de détail des Panoramas. Il ajoute 39 blocs. La reconstruction isolée est identique octet pour octet. Après assemblage, les indices des ajouts dépendent de l’ordre des calques.

```sh
python3 tools/paris_sentier90_survey.py "$dalle_0651_6864" "$dalle_0652_6864" > "$travail/profils.csv"
python3 tools/paris_sentier90.py --out "$travail/sentier.ikh"
```
