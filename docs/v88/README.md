# Vivienne et Colbert à hauteur de drone

Relevé du 26 décembre 2026. [Priorités par arrondissement](priorites.md)

## Essayer les passages

Depuis la racine du jeu, choisir une des trois commandes.

```sh
./jouer.sh --vulkan --visite-vivienne
./jouer.sh --vulkan --extreme-110 --paris 50
./jouer.sh --vulkan --extreme-110 --paris 51
```

La visite FPV parcourt les cinq accès dans les deux sens en 166 s, y compris le détour par la rue de la Banque. En pilotage libre, les départs 50 et 51 sont rue des Petits-Champs. Appuyer sur **F4** pour passer au défi. Depuis le lanceur, choisir **Vol → Paris → Défis chrono**. La carte des départs propose aussi **X**. En course, **R** reprend le secteur en cours et rend la tentative assistée. Un vol complet sans assistance peut enregistrer un record.

| Départ et défi | Ligne chronométrée | Bronze | Argent | Or |
|---|---|---:|---:|---:|
| 50 · Vivienne · Mosaïques | 89 m, porte basse côté Banque puis remontée sous le berceau | 8,5 s | 6,0 s | 4,9 s |
| 51 · Colbert · Rotonde | 71 m, seuil sous le porche, puis porte haute à gauche de la statue | 6,8 s | 4,8 s | 4,0 s |

Chaque chrono utilise un seul sens, quatre portes et trois secteurs. En vol libre, descendre les marches de Vivienne puis tourner à gauche devant Jousseaume pour rejoindre la rue Vivienne. À Colbert, laisser le socle à droite et ressortir par le bras ouest. Le départ libre 51 a été avancé d’un mètre vers le porche pour échapper au passage des voitures. Les portes chronométrées restent fixes.

## Relevés et interprétation

Les [mesures](mesures.csv) séparent la médiane des retours et la cote du modèle. La [sonde](../../tools/paris_vivienne_survey.py) exploite la dalle LiDAR HD IGN 0651_6864 sous Licence Ouverte 2.0. Les hauteurs du jeu valent IGN69 moins 26,90 m. Huit intervalles de verrière couvrent les nefs, six à Vivienne et deux à Colbert. Le sommet vitré de la coupole est à 23,96 m, son fleuron vers 24,25 m, pour une médiane à 24,205 m sur 82 points proches du sommet. Les seuils de Vivienne sont à 9,91 m, 10,50 m et 8,73 m. Ceux de Colbert sont à 9,67 m et 8,85 m, contre 8,90 m relevés à l’ouest.

Le [tracé](../../tools/paris_vivienne.py) suit les chemins 220149430, 220149429 et 220149427, la statue 687994258 et le repère Jousseaume 9732529253. Données © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. L’ouverture de Colbert au drone est propre au simulateur. Le chemin porte une restriction d’accès dans l’extrait.

Les [décors](../../tools/paris_vivienne_detail.py) reprennent des repères identifiables. Les marchandises, les couleurs des vitrines, les sept marches de 16 cm, les moulures et le modelé d’Eurydice sont interprétés. La petite rotonde de Vivienne est simplifiée en verrière courte. Colbert associe vitrines d’exposition, livres et estampes autour de la rotonde de 15 m à douze pans et 48 nervures. Les portes des commerces sont fermées. Aucun nouveau circuit de clients n’est ajouté.

Repères visuels et documentaires consultés le 26 décembre 2026, sans redistribution des images.

- [Galerie Vivienne](https://passagesetgaleries.fr/galerie-vivienne/), [photographies de la librairie Jousseaume](https://www.librairiejousseaume.fr/photos) et [Caves Legrand](https://www.caves-legrand.com/faq). Les présentations en vitrine ne constituent pas un inventaire commercial daté.
- [Panorama de Colbert, Paris 1 Panthéon-Sorbonne](https://patrimoine.pantheonsorbonne.fr/architectures/galerie-colbert), fichier daté du 19 juin 2018, [catalogue des lieux, p. 28](https://www.economie.gouv.fr/files/2023-03/Catalogue_lieux_ouverts_evenements_Paris080323_compressed.pdf?v=1672248465#page=28) et [accès INHA](https://www.inha.fr/horaire-acces/).

## Scintillement aux extrémités

La découpe de toiture laissait son habillage de zinc dans le plan des tympans de pierre. Ceux-ci avancent désormais de 24 mm sous la nervure terminale. Le plafond rejoint le nouveau plan. Le tambour de Colbert, les corniches, les impostes et la sous-face des linteaux sont aussi repris. Le Grand-Cerf et le Bourg-l’Abbé reçoivent le même retrait entre matériaux. Les trois passages des boulevards avaient déjà ce retrait et bénéficient des corrections du linteau commun. Aucun changement de TAA, MSAA, résolution, reflets ou physique.

Le [test sur les calques compressés](../../tests/test_paris_verrieres.py) cherche les recouvrements verticaux zinc et pierre à 1 mm près. Il échoue sur les anciens fichiers galeries et vivienne et passe après modification. Un second contrôle [par lancer de rayons Embree](tympans.cpp) vise 180 × 120 points fixes par tympan depuis onze positions espacées de 48 mm. Un point est compté si la première surface visible passe de la pierre au zinc ou inversement. Les [positions](tympans.txt) donnent le nom, le centre XZ, le décalage XZ de la caméra, le bas, le haut et la demi-largeur.

| Extrémités testées | Avant | Après |
|---|---:|---:|
| Vivienne, grande verrière côté Banque et côté marches | 112 et 133 | 0 et 0 |
| Colbert, première verrière côté rue et côté rotonde | 67 et 31 | 0 et 0 |

Ce contrôle isole un conflit de géométrie. Les reflets dynamiques et les fines nervures en mouvement restent à observer sur écran. Les vitres et l’horloge du Bourg-l’Abbé masquent son tympan dans ces vues. Le test géométrique reste pertinent derrière elles.

```sh
g++ -std=c++20 -O2 -Isrc docs/v88/tympans.cpp -lembree4 -lz -o /tmp/ikaros-tympans
/tmp/ikaros-tympans < docs/v88/tympans.txt
PYTHONPATH=tests python3 -m unittest test_paris_verrieres
```

## Intégration et contrôles

Le calque 104 suit boulevards.ikh. Deux blocs bâtis 14012 et 14013 et deux blocs de terrain sont repris. Les 98 ajouts portent Paris à 53 564 blocs. Les trois calques successifs ont été régénérés à l’identique après installation. Paris et Perth ont été recalculés avec Embree après reconfiguration de CMake, dont 551 425 sondes pour ce nouveau volume.

Le [test de vol](../../tests/vivienne.cpp) contrôle l’axe et les déports de 68 cm aux hauteurs 0,42, 1,65, 2,45 et 3 m, dans les deux sens. Les résultats CPU distinguent les balayages du drone, les appuis et les chocs attendus aux parois, au vitrage et au socle. Les références en circulation calme et dense sont identiques sur les 9 960 images. Les aperçus Vulkan précèdent la correction des tympans et le décalage du départ libre 51. Les vues CPU de la visite incluent le correctif.

## Vol de contrôle sur la Radeon 780M

Vulkan RADV sous Wayland, plein écran 1 920 × 1 200, Extrême 110 %, scène et reflets à 2 112 × 1 320, TAA et MSAA 4×, sans limiteur. Un passage complet par version. Les deux traces de référence sont identiques et le rendu suit les 9 960 images prévues. La mesure concerne la visite automatisée, distincte des deux défis.

| Version | Moyenne | P99 | Image la plus lente | Au-delà de 20 ms |
|---|---:|---:|---:|---:|
| Avant correction des tympans | 60,088 i/s | 19,860 ms | 29,811 ms à 46,12 s (marches) | 89 |
| Après correction | 58,868 i/s | 20,010 ms | 31,196 ms à 46,12 s (marches) | 102 |

Les deux maxima tombent sur l’image 2766 (X 3674,024, Y 11,463, Z −1096,228), au niveau des marches. Sur le second passage, le rapport y indique 16,66 ms d’enregistrement et 14,42 ms d’attente. Aucune image ne dépasse 33,33 ms dans les deux séries.

Un passage par version ne suffit pas pour isoler le coût de la correction. Les images du lanceur proviennent du premier rendu Vulkan. Le contrôle des changements de matière utilise les deux versions de la géométrie sur CPU.

150 tests CTest et 181 tests Python réussis. Les 240 entrées du manifeste Linux sont vérifiées.
