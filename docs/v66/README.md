# IKAROS 0.23 · Phase 3 · À hauteur de rue

[Feuille de route des phases 4 à 8](feuille-de-route.md) · [Préparer la phase 4 à Rivoli](phase-4.md)

Le vol commence aux Halles. Depuis une table de café, la caméra peut longer les auvents, remonter vers la Canopée et retrouver les promeneurs du jardin Nelson-Mandela. À Perth, le parcours traverse Murray Street avant de rejoindre les coureurs d’Elizabeth Quay.

## Ce qui change

| En vol | Où regarder | Détails et vérification |
|---|---|---|
| 1 079 implantations de mobilier, dont 44 arrêts et 420 bancs | Les Halles et Saint-Eustache, Haussmann, gare de l’Est, Bastille, centre de Perth, Elizabeth Quay et Riverside | [Inventaire, OSM2World et contrôle du terrain](mobilier.md) |
| 469 vitrines, 15 tables supplémentaires et 30 clients | Enseignes, rebords et profondeur des boutiques en vol rasant | [Matériaux et vitrines](vitrines.md) |
| 18 promenades, 105 personnes et 8 chiens par temps sec en mode Soleil | Coureurs, touristes, livreurs et occupants des bancs | [Horaires et météo](promenades.md) |
| 140 voyageurs sur 14 voies de service à Paris | Embarquement, descente et fermeture des portes dans cinq gares et au métro Bastille | [Échanges quai–rame](voyageurs.md) |
| 413 approches de circulation à Paris et 937 à Perth | File au feu rue de Sèvres, passages piétons boulevard de Sébastopol et sur Walcott Street, carrefour de Burwood Street | [Profils SUMO et voies rapides](sumo.md) |
| Chargement anticipé dans les virages | Seine et Elizabeth Quay | [Relecture comparée](anticipation.md) |

Les 1 079 implantations et les 469 commerces concernent sept secteurs. Les courbes de freinage et de redémarrage de SUMO sont précalculées. Le jeu reste autonome. La 2 CV circule occasionnellement à Paris sur son circuit de 9,026 km. Les deux cartes partagent les mêmes règles de contact et conservent leur sens de circulation respectif. Le contenu ferroviaire détaillé concerne Paris.

## Travail sur le processeur

La [préparation des acteurs](../../src/paris_life.hpp) répartit les tâches présentes autour du drone entre un et huit fils de calcul. Sur un processeur à 16 fils logiques, huit peuvent participer à la préparation d’une vue. Les groupes inactifs restent en attente. L’ordre de fusion des résultats conserve le même rendu et les mêmes contacts lors d’une relecture. Le lac évite les tâches propres aux villes.

Sur un Ryzen 7 PRO 8840HS, le test CPU a alterné les plafonds 1, 5, 8, 8, 5 et 1. Chaque valeur ci-dessous est la moyenne des deux médianes de préparation, en microsecondes. Le vol de Rivoli comporte 1 800 positions. Les points fixes utilisent 800 images après 100 de chauffe.

| Vue | 1 fil | 5 fils | 8 fils |
|---|---:|---:|---:|
| Rivoli en vol FPV | 470,4 | 200,1 | 192,8 |
| Rivoli en vue fixe | 1 051,9 | 269,3 | 280,2 |
| Elizabeth Quay | 222,8 | 101,6 | 101,4 |

Le passage de cinq à huit fils économise environ 7 µs sur le vol. La vue fixe de Rivoli coûte au contraire 11 µs de plus. Ces durées isolent la préparation des acteurs. Elles excluent la physique du drone, l’affichage et la majeure partie de la préparation du décor.

```sh
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
PYTHONPATH=tools python3 -B -m unittest discover -s tests -p 'test_*.py'
for mode in one five eight eight five one
do
    build/crowd_test --stream-"$mode"
done
```

## Vols sur la Radeon 780M

Vérification du 24 décembre 2026 avec la [session Codex sur le ThinkPad](../v16/relais-780m.md). Chaque rapport identifie le périphérique de rendu AMD Radeon 780M Graphics (RADV PHOENIX). Conditions communes sous Wayland et Vulkan, profil Moyen dynamique, 1 920 × 1 200, MSAA 4×, TAA actif, météo variable et limite de 60 images par seconde. Les chiffres ci-dessous mesurent les temps de trame du jeu, avec le limiteur. Un seul passage de 30 secondes par ligne.

| Vol FPV | Images | Moyenne (i/s) | P99 (ms) | Maximum (ms) | Au-delà de 20,83 ms |
|---|---:|---:|---:|---:|---:|
| Rivoli | 1 794 | 59,78 | 17,41 | 19,33 | 0 |
| Seine | 1 794 | 59,77 | 18,15 | 20,53 | 0 |
| Perth après correction | 1 800 | 59,99 | 16,68 | 16,75 | 0 |
| Lac, contrôle final | 1 800 | 59,99 | 16,69 | 16,75 | 0 |

Les parcours parisiens proviennent de la campagne complète. Le dernier contrôle de Perth et du lac est un lot distinct, après révision des traversées et promenades de Perth. Ces résultats ne forment pas une campagne unique. La scène et les reflets restent à 100 % pendant les vols FPV. Dans le test distinct de quatre caméras par carte, les reflets du lac passent à 90 % sur 190 des 300 images de la caméra Cinéma au dernier contrôle. La définition de la scène reste à 100 %.

À Paris, les [relevés précédents](../v65/README.md) comptaient deux images au-delà de 20,83 ms à Rivoli et quatre sur la Seine. Dans la fenêtre de 23,90 à 26,70 s sur la Seine, le maximum passe de 21,28 à 19,34 ms. Le point à suivre se situe à 28,73 s avec 20,53 ms. À Perth, le maximum entre 25,60 et 26,40 s est de 16,68 ms.

Les chargements anticipés de blocs passent de 242 à 112 à Rivoli et de 216 à 110 sur la Seine. Aucun chargement de bloc au dernier moment sur ces deux vols. La médiane du travail par image hors limiteur **augmente** de 14,44 à 14,88 ms à Rivoli et de 13,19 à 13,68 ms sur la Seine. Il reste moins de marge à certains endroits malgré la baisse des pics observés. Un seul passage ne suffit pas pour conclure à un gain systématique.

### Mémoire et stabilité de l’image

Sur 54 vues appariées à Paris et 42 à Perth, la médiane des écarts de mémoire vidéo résidente entre les deux phases vaut +24,13 Mio à Paris et −16,00 Mio à Perth. La mémoire résidente du processus varie de +30,77 Mio et +3,62 Mio. Relevés par client graphique amdgpu et processus, hors écran et sans chronométrage. Pour chaque vue, la première lecture est écartée, puis la médiane de cinq relevés est calculée. Les réservations du pilote varient par paliers. Ces écarts ne mesurent ni la mémoire totale du système ni l’économie exacte d’un composant.

À Rivoli, le taux de fortes variations de luminance sur les arcades reste à 1,15 % sur 40 triplets d’images. La vue de la Seine reste à 0,91 %. La mesure compare des zones fixes appariées et exclut le ciel, l’eau et les objets animés. Elle ne suffit pas à exclure un scintillement visible sur les éléments en mouvement.
