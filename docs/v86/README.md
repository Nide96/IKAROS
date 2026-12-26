# Des Panoramas à Verdeau par le passage Jouffroy

[Plan de vol](vol.md) · [Commerces et librairies](boutiques.md) · [Couvertures et horloges](verrieres.md)

## Décoller

| Vol FPV | Commande depuis la racine du jeu |
| --- | --- |
| Départ libre rue Saint-Marc, vers les Panoramas | `./jouer.sh --vulkan --extreme-110 --panoramas` |
| Départ libre rue du Faubourg-Montmartre, vers Verdeau | `./jouer.sh --vulkan --extreme-110 --verdeau` |
| Aller-retour de 192 secondes simulées en Acro | `./jouer.sh --vulkan --visite-boulevards` |

Les deux départs libres se font au sol en GPS. À l’aller, suivre la devanture de Stern, franchir le boulevard Montmartre puis entrer dans Jouffroy. Devant l’hôtel Chopin, virer à gauche, descendre les marches au-dessus de la main courante et tourner à droite. Passer devant la Librairie du Passage, traverser la rue de la Grange-Batelière et entrer dans Verdeau. Préparer le dernier virage à droite au niveau de Farfouille. Pour le retour, le [guide](vol.md) donne les hauteurs de vol et les temps de passage dans l’autre sens.

Les six porches sont ouverts. Les deux embranchements latéraux des Panoramas s’arrêtent aux grilles. Les devantures ont des vitrines en profondeur et des portes fermées. On compte 65 travées avec porte, 75 vitrines seules et quatre grilles. Plusieurs travées peuvent appartenir à la même adresse. L’aménagement intérieur des magasins, les clients et les visites du musée restent hors de ce calque.

## Relevé et interprétation

Le [relevé](../../tools/paris_boulevards_survey.py) utilise les axes et points de commerce © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, et la dalle LiDAR HD IGN 0651_6864 en Licence Ouverte 2.0. Les [mesures](../../tools/paris_boulevards.json) conservent le nombre de points, les axes dans le plan du jeu et l’empreinte de la dalle. Pour convertir les hauteurs IGN69 vers le repère Seine, retrancher 26,90 m. Les médianes de sol proviennent des points classés 2 près des seuils.

| Tronçon | Entrée sud | Sortie nord | Faîtage | Largeur intérieure modélisée |
| --- | ---: | ---: | ---: | ---: |
| [Panoramas](https://www.openstreetmap.org/way/152319685) | 9,88 m | 10,77 m | 19,73 m | 3,24 m |
| [Jouffroy, nef sud](https://www.openstreetmap.org/way/108264426) | 10,38 m | 9,86 m estimés | 21,42 m | 3,72 m |
| [Jouffroy, nef nord](https://www.openstreetmap.org/way/655016267) | 8,21 m | 7,41 m | 17,64 m | 3,12 m |
| [Verdeau](https://www.openstreetmap.org/way/108264420) | 7,07 m | 5,88 m | 18,32 m | 3,44 m puis 3,04 m au coude |

Le [tronçon de l’escalier](https://www.openstreetmap.org/way/655016265) donne le sens, la main courante et dix marches. Le palier bas dispose de 15 retours de sol. Faute de points au palier haut, on retient 16,5 cm par marche et 36 cm de giron. Le [sol](../../tools/paris_boulevards_sol.py) intègre les nez de marches, les contremarches sur 8 mm de profondeur, les paliers, les joints et les losanges. Les profils intérieurs sont interpolés. La cote du coude de Verdeau est estimée à 6,24 m. Les largeurs et les formes détaillées des quatre verrières restent des interprétations. La longueur totale vitrée modélisée est de 218,30 m.

Les [porches et paliers](../../tools/paris_boulevards_detail.py) reprennent des repères visibles dans les publications suivantes, consultées le 26 décembre 2026.

- Les piédroits des Panoramas chez [Fearless Female Travels](https://fearlessfemaletravels.com/beautiful-paris-covered-passages/), l’arc et les lanternes de Jouffroy chez [JTB](https://www.jtb.co.jp/kaigai_opt/srh/prddetail/p200011979/) et le bandeau sombre de Verdeau chez [Miss Parfaite](https://www.missparfaite.com/blogs/le-journal/passage-verdeau).
- La disposition de l’escalier, de la rampe et de la sortie rouge du musée dans [Le Parisien du 6 mai 2023](https://www.leparisien.fr/culture-loisirs/sortir-region-parisienne/balades-a-paris-5-passages-couverts-ou-flaner-le-week-end-06-05-2023-EOCA43MLWJDYZHHAN5LZJR6XYM.php) et [The Parisian Guide](https://www.theparisianguide.com/s/passage-jouffroy/). La menuiserie de l’hôtel est inspirée de la vue de [Parisian Moments](https://parisianmoments.com/paris-shops-and-galleries/hotel-chopin-passage-jouffroy-print).

Les dates de prise de vue ne sont pas toutes connues. Les photographies appartiennent à leurs auteurs. Le jeu ne les embarque pas. Les gravures des quais, la flèche au bas des marches et les nez de marche contrastés sont des créations pour la lecture du virage en FPV. Voir aussi les références pour les [étalages](boutiques.md) et les [quatre verrières](verrieres.md).

## Intégration dans Paris

Le [calque 103](../../assets/paris/boulevards.ikh) suit [galeries.ikh](../../assets/paris/galeries.ikh) dans [metro.hpp](../../src/metro.hpp). Les 53 367 blocs précédents servent de base. Le [générateur](../../tools/paris_boulevards.py) réécrit 14 blocs et en ajoute 99. La carte locale atteint **53 466 blocs**.

- Les blocs 14037, 14038, 14039, 14067 et 14068 portent les volumes à découper. Deux blocs sont partagés entre les galeries. Les découpes successives opèrent sur la géométrie restante et contrôlent l’empreinte d’entrée. L’ouverture monte jusqu’au ciel au droit des verrières. Sous les immeubles, les étages restent au-dessus des porches.
- Cinq tuiles de sol assurent la continuité avec la voirie. Deux blocs de Montorgueil portent la plaque de la rue Saint-Marc et son lettrage, décalés ensemble de 1,56 m latéralement. Deux autres blocs reprennent le store à côté de Verdeau.
- Les nouveaux blocs comptent 27 828 triangles permanents, 46 511 au seuil de 132 m et 69 923 au seuil de 58 m. Les tracés des enseignes, les livres et les petites pièces ne s’affichent qu’à proximité.
- Le [volume de lumière orienté](../../src/gpu/local_light.hpp) suit le couloir des passages. Ses 902 187 sondes occupent 21 652 488 octets après décompression. Le fichier livré pèse 3 537 759 octets. Le [test de lumière](../../tests/gpu_local.cpp) compare la visibilité du ciel en vol sous chaque verrière et sous le porche voisin. L’éclairage de Paris et de Perth a été recalculé avec Embree.

## Reproduction du calque

Python 3.11 ou plus récent, NumPy et Shapely 2.1 permettent de générer le calque depuis les mesures fournies. Pour reproduire également le relevé, installer laspy avec son lecteur LAZ, puis placer la [dalle IGN](https://data.geopf.fr/telechargement/download/LiDARHD-NUALID/NUALHD_1-0__LAZ_LAMB93_KE_2025-06-06/LHD_FXX_0651_6864_PTS_LAMB93_IGN69.copc.laz) dans le répertoire indiqué. Les deux comparaisons ont produit des fichiers identiques.

```sh
out=$(mktemp -d)
python3 tools/paris_boulevards_survey.py .work/paris/data/lidar --out "$out/boulevards.json"
cmp "$out/boulevards.json" tools/paris_boulevards.json
python3 tools/paris_boulevards.py --out "$out/boulevards.ikh"
cmp "$out/boulevards.ikh" assets/paris/boulevards.ikh
```

Si le calque installé change, suivre la [procédure de recalcul](../v82/controle.md) avant de mesurer le jeu. Les trois cartes partagent toujours la physique à 480 Hz.

## Vérifications du 26 décembre

- Les 28 segments du [relevé initial](../v82/contacts.csv) pour les trois passages, dont 23 avec les six sondes bloquées, reviennent tous à zéro. La [sonde](../v82/sonde.cpp) utilise le niveau du sol recalculé et teste les deux sens.
- Le [test de gabarit](../../tests/boulevards_gabarit.cpp) contrôle l’axe et les lignes décalées de 70 cm à droite et à gauche, dans les deux sens, à 35 cm, 1,80 m, 2,38 m et 3 m. Le centre au ras des marches est réservé à la rampe. Les 210 balayages, les 3 984 contrôles de sol, les 2 706 contacts avec les parois et les dix contacts de rampe réussissent.
- Le [test de vol](../../tests/boulevards.cpp) suit le même parcours en circulation locale, calme et dense. Il passe 26 repères et contrôle le vitrage en 5 020 points. Les trois traces sont identiques. Une inspection complémentaire de la projection des toitures sur 153 650 points ne révèle aucun trou.
- Contrôles CPU, 149 tests CTest, 177 tests Python et 231 empreintes de ressources validés. La comparaison de géométrie des 21 vues utilise les mêmes caméras avant et après le calque. Embree y affiche les volumes avec un éclairage de contrôle, sans les textures ni les acteurs du jeu.
- Vulkan Extrême 110 % en plein écran sur AMD Radeon 780M Graphics, 11 520 images conformes à 61,66 i/s en moyenne. Voir le [détail par tronçon](vol.md).
- Aperçus des trois cartes sur 780M hors écran, dont 200 lieux parisiens et 80 vues de détail. Les 21 vues des nouveaux passages sont intégrées au comparatif. Le lettrage et les boiseries sombres de Stern se distinguent moins dans l’ombre que sous la lumière uniforme de contrôle.
