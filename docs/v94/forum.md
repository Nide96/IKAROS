# Forum des Halles · Cheminements sous la Canopée

Au départ 21, longer d’abord les arcades côté jardin, puis suivre les promeneurs entre les vitrines et les garde-corps. La courbe rejoint le parvis Pierre-Lescot, avant les deux rangées de bornes. Depuis le parvis, les deux itinéraires fonctionnent aussi en sens inverse.

## Le choix des trajets

Les **31 contacts** du [registre v93](../v93/alertes.csv) concernent **deux voies** © contributeurs OpenStreetMap, [173314679](https://www.openstreetmap.org/way/173314679) et [409117859](https://www.openstreetmap.org/way/409117859), ODbL 1.0. Ces tracés issus du relevé de 2016 passent aujourd’hui dans des vitrines ou du mobilier du jeu. Les clients existants ne les suivaient pas. Les [plans, photos et profils du parvis](../v91/canopee.md) donnent la base du raccord. Les nouveaux trajets représentent un choix de circulation dans le décor actuel. Ils ne constituent pas une mesure de fréquentation ni un déplacement du tracé OSM.

Le [moteur](../../src/forum.hpp) ajoute douze passants par aile sur deux voies de **124,88 m** chacune. Au jardin, les promeneurs passent côté patio pour laisser libres les courtes boucles des clients qui regardent les vitrines. Deux courbes tangentes de 13 m de rayon évitent les angles brusques. Chaque sens dispose de sa file. Aux arrêts, certains regardent en contrebas, d’autres désignent un étalage ou consultent leur téléphone. Les 27 clients et passants précédents et les quatre clients assis gardent leurs trajets et leur identité. Les boutiques et les vitrages gardent leur géométrie.

Le calcul utilise la même horloge pour l’image et le contact avec le drone. Un filtre en hauteur et en plan écarte les trajets éloignés avant le calcul des groupes. Le moteur n’interroge ni le relief ni les données OSM pour chaque pas en vol.

## Contrôle CPU

Sur les 54 088 blocs de la base v93, le [test des deux ailes](../../tests/forum94.cpp) vérifie 3 846 appuis, 15 360 balayages dans les deux sens et 3 000 poses contre le décor. Il vérifie 312 impacts sur les passants. Les 24 personnes rejoignent les deux extrémités pendant les 250 secondes simulées. Les distances minimales observées entre centres sont de 90 cm entre les nouveaux passants et de 1,02 m avec les autres circuits examinés. Les tests Forum, Halles et Châtelet passent aussi, y compris les deux vols de 4 800 et 7 200 images.

Le [contrôle transversal](forum_axes.cpp) conserve l’abscisse dans le repère des Halles de chaque point du relevé et mesure l’écart jusqu’au nouvel axe situé dans la même aile. L’écart maximal atteint 10,15 m. Sur chacun des 31 points projetés, un tronçon de 2 m à 1,80 m de hauteur est testé avec le volume du drone au centre et dans les deux files, dans les deux sens. Les 186 balayages passent sur le décor statique. **Les 31 contacts d’origine restent dans le relevé.** Un autre itinéraire peut éviter une vitrine sans que celle-ci perde sa collision. Ces essais ne mesurent pas la fluidité sur GPU.

```sh
mkdir -p .work/forum94
g++ -std=c++20 -O1 -Isrc docs/v94/forum_axes.cpp -lz -o .work/forum94/axes
.work/forum94/axes
ctest --test-dir build -R '^(forum94|forum|halles|chatelet)$' --output-on-failure
```
