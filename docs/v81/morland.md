# De Morland à la Seine

Le passage de l’Île-Louviers traverse l’ancienne cité administrative de la préfecture de Paris. Côté boulevard, on passe sous la longue façade vitrée pour rejoindre le jardin. Les galeries de pierre reviennent de part et d’autre des plantations. Au-delà du passage sous la tour, une allée franchit la halle entre deux rangées d’étals. Deux chemins latéraux contournent les vitrages. La porte oblique côté Seine termine la traversée. Le Pavillon de l’Arsenal, plus à l’ouest sur le boulevard, garde une entrée fermée.

## Intervention limitée aux parties génériques

Le [générateur](../../tools/paris_morland.py) relit les archives dans l’ordre du jeu jusqu’à `maraisnord.ikh`, puis les calques `sens.ikh` et `miron.ikh` présents dans le dossier source. Le contrôle initial des 89 calques déjà en place n’a identifié aucun aménagement dédié dans ces deux emprises. On sélectionne les triangles par leurs **trois sommets**, avec une vérification du nombre de faces et des matériaux de chaque bloc. Une coupe sur un bâtiment partagé se fait sur sa version la plus récente.

| Site | Faces génériques retirées | Origine |
| --- | ---: | --- |
| Morland | 1 968 | Coquilles, façades et couvertures des blocs 17453, 17454 et 17482. |
| Morland | 176 | Quatre cheminées automatiques et leurs 48 faces dans 7600, 128 faces de balcons et garde-corps. |
| Pavillon de l’Arsenal | 13 | La seule façade sur le boulevard dans 17452, avec son pignon. |
| Pavillon de l’Arsenal | 20 | Store et lambrequin dans 9933 et 12095, balcons et garde-corps dans 33873, 35363, 36853 et 38341. |

Les 2 177 faces retirées se répartissent sur 23 blocs. Les murs mitoyens des deux voisins côté Seine, soit huit triangles de façade et six de pignon, sont exclus de la coupe malgré leur alignement. Au Pavillon, les versants relevés précédemment, le reste de la halle et ses voisins sont conservés. Les deux parties du projet sont séparées du port de l’Arsenal. Aucun lampadaire, pont, quai, arbre existant, bâtiment de Sully ou aménagement de la Bastille n’est remplacé.

Dans les dalles 2488 et 2489, 318 triangles de terrain sont subdivisés en 2 100. Le contrôle de continuité compare les contours et les surfaces à la précision du stockage du jeu. Le sol reprend les hauteurs mesurées des deux cours et descend vers le portail sans modifier le quai. Les bords extérieurs se raccordent au relief antérieur sur 1,60 m.

## Sources et limites

Le [relevé](../../tools/paris_morland_survey.py) extrait 32 séries de points du [LiDAR HD de l’IGN](https://geoservices.ign.fr/lidarhd), dalle 0653_6862, Lambert-93 et IGN69, [Licence Ouverte 2.0](https://www.etalab.gouv.fr/licence-ouverte-open-licence/). Les [mesures](../../tools/paris_morland.json) détaillent les nombres de points, les hauteurs et l’empreinte de la source. Dans le repère du jeu, X = Est − 647 900, Z = 6 862 100 − Nord et Y = altitude − 26,90 m.

| Repère | Points | Y du jeu |
| --- | ---: | ---: |
| Entrée boulevard | 178 | 7,57 m |
| Jardin, quartile inférieur du sol | 8 668 | 7,71 m |
| Cour de la halle | 1 059 | 7,69 m |
| Sortie côté Seine | 116 | 6,715 m |
| Galeries du jardin | 1 970 | 13,56 m |
| Auberge | 3 326 | 32,19 m |
| Ailes ouest et est | 3 766 et 3 297 | 38,10 et 38,08 m |
| Terrasse et attique de la tour | 931 et 7 134 | 57,24 et 61,49 m |
| Halle et logements au-dessus | 213 et 2 215 | 17,30 et 28,56 m |
| Porte côté Seine | 1 696 | 31,03 m |
| Pavillon, faîtage conservé | 421 | 22,78 m |

Les classes 2 et 6 fournissent le sol extérieur et les volumes bâtis. Treize groupes de retours de végétation haute, classe 5 au 95ᵉ percentile, donnent des sommets entre 11,40 et 16,12 m. Les groupes de feuillage, l’implantation des troncs et les limites des massifs sont interprétés. Les points aériens ne déterminent pas les seuils sous les voûtes.

Les plans du [projet de David Chipperfield Architects](https://davidchipperfield.com/projects/morland) et les photographies de Simon Menges montrent les volumes suspendus, la trame des ailes, les verrières et les supports évasés. Les [indications de l’équipe](https://davidchipperfield.com/press-cuttings/morland-mixit%C3%A9-capital-in-paris-from-the-stone-cit%C3%A9-administrative-to-the-green-mixit%C3%A9) mentionnent 38 colonnes. Les profils utilisés dans [la géométrie du jeu](../../tools/paris_morland_architecture.py) simplifient les voûtes en surfaces courbes par segments. La [Ville de Paris](https://www.paris.fr/pages/morland-un-immeuble-d-un-genre-nouveau-21418) présente les usages de l’ensemble livré en 2022. Les hauteurs libres, luminaires, étals et serres sont des restitutions à partir de ces observations. La halle est représentée ouverte. Le jeu ne simule pas les horaires d’accès.

Les tracés © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, situent le [passage](https://www.openstreetmap.org/way/1032410581), [l’auberge](https://www.openstreetmap.org/way/1061393200), [le débouché du passage](https://www.openstreetmap.org/way/1061393201) et le [Pavillon](https://www.openstreetmap.org/way/56186898). Une ligne de cheminement dans ce relevé ne renseigne pas les heures d’ouverture ni le détail des vitrages.

| Vue examinée | Apport |
| --- | --- |
| [Boulevard Morland](https://panoramax.ign.fr/api/pictures/682e15e8-c3e2-4f48-8926-2cfdddbfc333/sd.jpg), immergis, 14 août 2025 | Colonne à pied carré, évasement de béton, grandes baies, suspension ronde et retrait du trottoir. |
| [Côté Seine](https://panoramax.ign.fr/api/pictures/ac5ab99a-ff8f-4522-98da-da3a9a92b425/sd.jpg), immergis, 26 juin 2025 | Alignement des façades latérales et des arbres. Cette vue oblique ne suffit pas pour l’entrée, complétée par la vue frontale des architectes. |
| [Pavillon de l’Arsenal](https://panoramax.openstreetmap.fr/api/pictures/b191b462-c7d2-408b-94de-210fc4afaeb7/sd.jpg), benoitdd, 25 juillet 2025 | Entrée cintrée, éventail métallique, pignon de pierre et retours de corniche. Un autocar masque une partie de la façade. |

Les deux premières vues proviennent de Panoramax IGN sous Licence Ouverte 2.0. La dernière vient de Panoramax OpenStreetMap France sous [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/). Le [chantier signalé en 2026](https://cdn.paris.fr/paris/2026/07/10/cr-du-cq-seine-14-avril-2026-YdFm.pdf#page=3) motive la fermeture du Pavillon. Le modèle garde la façade observée en 2025, sans reproduire les installations temporaires ni anticiper la livraison. Aucun cliché ni plan source n’est incorporé au jeu.

## Régénération et contrôle

Depuis la racine du dépôt, ces commandes créent des copies de contrôle. Les deux premières lignes après la création du dossier sont facultatives et nécessitent le fichier `LHD_FXX_0653_6862_PTS_LAMB93_IGN69.copc.laz` dans le dossier `LIDAR`, avec laspy et lazrs. La reconstruction courante demande NumPy et Shapely.

```sh
mkdir -p .work/controle-morland
python3 tools/paris_morland_survey.py "$LIDAR" --out .work/controle-morland/mesures.json
cmp tools/paris_morland.json .work/controle-morland/mesures.json
python3 tools/paris_morland.py --source assets/paris --out .work/controle-morland/morland.ikh
cmp assets/paris/morland.ikh .work/controle-morland/morland.ikh
ctest --test-dir build -R '^morland$' --output-on-failure
```

La copie de contrôle isolée après `maraisnord.ikh` part de 52 764 blocs. Elle produit 54 enregistrements, dont 29 blocs supplémentaires, et 85 486 nouveaux triangles d’architecture. Son empreinte SHA-256 est `800d74cde3b5df0b97b8e78d3eb38785e1136cab8be55bdcfa5469d9d21df65c` pour 1 256 233 octets. L’ordre complet avec Sens et Miron change les indices ajoutés et donc l’empreinte. Comparer les archives à base identique.

Le [test CPU](../../tests/morland.cpp) effectue 3 852 contrôles sur la copie isolée. Depuis le repère local (5329, 844, 0,881 rad), l’axe u suit le boulevard et v pointe vers la Seine. L’entrée est à (0, −63), le détour pavé du jardin à (−5,5, −38) et la sortie à (0, 56). Deux traversées dans chaque sens restent libres avec une enveloppe sphérique de 94 cm de rayon, à Y = 10,05 m jusqu’à v = 29 puis 9,10 m à la sortie. Le trajet droit passe au-dessus de plantes. La variante en diagonale suit le pavage. Le contrôle vérifie aussi les 38 piliers, la verrière fermée du Pavillon, la halle et ses deux contournements. Il ne mesure pas les performances graphiques.
