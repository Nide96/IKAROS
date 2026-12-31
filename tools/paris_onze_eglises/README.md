# Églises du 11ᵉ arrondissement

Le calque `ambroise.ikh` remplace les volumes génériques de trois églises. Chaque bâtiment a son propre plan, sa façade et sa coupe de toiture. Les volumes, baies et décors sont dessinés en géométrie native. Les cadrans restent fixes. Les statues et le dessin des vitraux sont des interprétations. Les intérieurs ne sont pas modélisés.

## Vérification et reconstruction

Depuis la racine du jeu, avec les archives de Paris et les calques jusqu’à `lointain.ikh` installés, vérifier les géométries sans modifier le fichier distribué.

```sh
PYTHONPATH=tools python3 -m paris_onze_eglises.build --check
```

Le contrôle régénère les triangles en mémoire et compare les 45 enregistrements décompressés, y compris les limites des blocs et le contenu préservé des immeubles voisins. Il accepte un décalage des identifiants ajoutés lorsque d’autres calques ont été insérés depuis `lointain.ikh`. L’ordre global des calques reste à vérifier dans le chargeur du jeu.

Pour produire séparément le calque avant assemblage et le relire, utiliser par exemple ces deux commandes.

```sh
PYTHONPATH=tools python3 -m paris_onze_eglises.build --output ambroise-brut.ikh
PYTHONPATH=tools python3 -m paris_onze_eglises.build --check --output ambroise-brut.ikh
```

Sans `--output` ni `--check`, le générateur écrit directement dans `assets/paris/ambroise.ikh`. Sa base brute correspond aux 56 585 blocs de la carte 0.68 à la fin de `lointain.ikh`. Si un autre calque s’intercale, l’assemblage doit décaler la base et les 38 nouveaux identifiants. Les sept identifiants remplacés restent fixes.

Le générateur utilise Python, NumPy, Shapely et SciPy. La génération initiale a été vérifiée sous Python 3.14.10 avec NumPy 2.6.0, Shapely 2.2.0 et SciPy 1.18.1. Elle se fait hors ligne. Les nuages de points et le fichier cartographique d’origine ne sont pas nécessaires pour reproduire le calque.

## Implantation

Les coordonnées horizontales sont exprimées en mètres à partir de Lambert-93. On utilise `x = E − 647900`, `z = 6862100 − N` et `y = altitude IGN69 − 26,9`. L’origine de chaque édifice est sur l’axe du portail. L’angle donne la direction du chœur dans le plan du jeu. Les points hauts proviennent des retours LiDAR observés dans les zones des clochers. Les croix en surplomb peuvent dépasser ces retours.

| Église | Origine x, z | Angle | Sol au portail y | Point haut observé y | Triangles permanents | Total toutes distances |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Saint-Ambroise | 6289,80 et −421,83 | −34,7° | 11,42 | 71,34 | 9 099 | 44 531 |
| Saint-Joseph-des-Nations | 6171,10 et −1322,90 | 146,4° | 20,67 | 71,41 | 6 179 | 29 647 |
| Sainte-Marguerite | 6680,49 et 499,47 | −21,9° | 9,00 | 43,12 | 2 734 | 11 582 |

Les volumes et les ouvertures principales restent dans la couche des structures. Le reste utilise la couche des détails architecturaux et ses variantes à 132 et 58 mètres. Les escaliers descendent sous le terrain du jeu. Les empreintes de terrain et les plantations sont conservées.

La sélection des volumes remplacés utilise les composantes connexes par sommets partagés de chaque bloc. Seules les composantes dont plus de 80 % des centres de triangles se situent dans le contour élargi de 65 cm sont retirées. Le générateur vérifie les nombres de triangles à remplacer avant écriture. Il retire aussi l’ancien clocher de Saint-Joseph et une cheminée générée sur l’église.

## Sources de travail

- Les trois contours de `plans.json` sont issus des chemins OpenStreetMap [63638108](https://www.openstreetmap.org/way/63638108), [113740328](https://www.openstreetmap.org/way/113740328) et [115804138](https://www.openstreetmap.org/way/115804138). © les contributeurs d’OpenStreetMap, [ODbL 1.0](https://www.openstreetmap.org/copyright). Les points sont projetés en Lambert-93 puis arrondis au centimètre dans le repère du jeu.
- Les coupes des nefs, les axes des tours et les hauteurs sont tirés des dalles locales 0654_6863, 0654_6864, 0653_6864 et 0654_6862 du [LiDAR HD de l’IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte Etalab 2.0.
- Saint-Ambroise. Le [jardin Truillot vu par la Ville de Paris](https://www.paris.fr/pages/un-nouveau-jardin-pour-le-11e-arrondissement-5072/) et la [vue d’ensemble de la façade](https://map.gralon.net/monuments-historiques/paris/eglise-saint-ambroise-paris-11e-arrondissement.htm) ont servi à dessiner les deux flèches en retrait, la galerie, les horloges et la rosace.
- Saint-Joseph-des-Nations. La [Ville de Paris](https://www.paris.fr/lieux/eglise-saint-joseph-des-nations-19448) et cette [vue de trois quarts du portail](https://www.billetweb.fr/saint-joseph-des-nations-visite-conference) montrent la tour axiale, les abat-sons et les pignons.
- Sainte-Marguerite. La [vue de la rue Saint-Bernard](https://monumentum.fr/monument-historique/pa00086534/paris-11e-arrondissement-eglise-sainte-marguerite) et celle du [clocher depuis le jardin](https://www.routard.com/photos/paris/1482836-eglise_saint_marguerite_vue_de_l_exterieur.htm) ont guidé le dessin du fronton, des oculi et du clocher en ardoise.

Les photographies de référence ne sont pas incorporées au jeu.
