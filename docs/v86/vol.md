# Des Panoramas à Verdeau en FPV

## Vol libre dans les deux sens

Depuis la racine du jeu, choisir un [départ de rue](../../src/street_pads.hpp). La caméra FPV regarde le porche. Le drone attend au sol en GPS.

| Sens | Départ | Commande |
| --- | --- | --- |
| Vers le nord | Rue Saint-Marc, devant les Panoramas | `./jouer.sh --vulkan --extreme-110 --panoramas` |
| Vers le sud | Rue du Faubourg-Montmartre, devant Verdeau | `./jouer.sh --vulkan --extreme-110 --verdeau` |

**Vers le nord**, décoller à environ 2 m du sol, soit **12 m sur l’altimètre Seine** rue Saint-Marc. Garder l’axe des Panoramas entre les [vitrines](boutiques.md). Les grilles ferment les deux galeries transversales. À la sortie, franchir le boulevard Montmartre au-dessus de la circulation puis redescendre pour entrer dans Jouffroy.

Au fond de la première nef, **tourner à gauche pour descendre les dix marches**, puis à droite devant la Librairie du Passage. La rampe centrale a une collision. La visite passe au-dessus de cette rampe, à 12 m sur l’altimètre au palier haut et 10,3 m au palier bas. Franchir la rue de la Grange-Batelière, puis suivre Verdeau. Après la librairie Farfouille, obliquer à droite pour sortir.

**Vers le sud**, entrer dans Verdeau à environ **8 m sur l’altimètre Seine**, puis virer à gauche sous le porche. Traverser la rue de la Grange-Batelière. Dans Jouffroy, longer la librairie à gauche. Au fond, tourner à gauche, remonter les marches et prendre à droite sous la grande verrière. Après le boulevard Montmartre, les Panoramas conduisent à la rue Saint-Marc.

`R` ramène au départ choisi. Avant le décollage, `N` passe des Panoramas à Verdeau, puis au premier site du lanceur. Les 44 départs numérotés restent inchangés.

## Visite automatique

```sh
./jouer.sh --vulkan --visite-boulevards
```

Le [parcours](../../src/boulevards_course.hpp) part de la rue Saint-Marc. Le [pilote automatique](../../src/district_course.hpp) agit sur les commandes en Acro. La physique à 480 Hz gère les moteurs et les contacts. Le drone prend de la hauteur aux deux traversées de rue et fait demi-tour au-dessus du départ libre de Verdeau. Il revient plus bas dans les allées. Échap interrompt la visite.

| Repère | Aller | Retour |
| --- | ---: | ---: |
| Panoramas, rue Saint-Marc | 3,5 s | 188,5 s |
| Panoramas, boulevard Montmartre | 30,3 s | 161,7 s |
| Jouffroy, boulevard Montmartre | 38 s | 154 s |
| Jouffroy, palier haut | 57,4 s | 134,5 s |
| Milieu de l’escalier | 61 s | 131 s |
| Jouffroy, palier bas | 64,5 s | 127,4 s |
| Jouffroy, rue de la Grange-Batelière | 74 s | 118 s |
| Verdeau, rue de la Grange-Batelière | 77 s | 115 s |
| Coude de Verdeau | 91,9 s | 100 s |
| Verdeau, rue du Faubourg-Montmartre | 94,5 s | 97,6 s |

Les repères correspondent à l’état simulé le plus proche de chaque seuil. Le demi-tour a lieu à 96 s. Les 192 s de simulation représentent 92 160 pas de physique et 11 520 états enregistrés. La durée à l’écran dépend du débit du rendu.

## Contrôle CPU

```sh
cmake --build build --target boulevards_test
out=$(mktemp -d)
for flow in local calm peak
do
    IKAROS_TRAFFIC="$flow" build/boulevards_test --trace "$out/$flow.csv"
done
```

Sur la carte précédente, le drone heurtait la façade de la rue Saint-Marc à 3,45 s. Sur le nouveau calque, le [test de vol](../../tests/boulevards.cpp) passe avec les trois profils de circulation et produit trois traces identiques. Il suit **818,54 m** sans collision et franchit les **26 repères dans l’ordre**. L’écart horizontal maximal avec la ligne des passages atteint 13,35 cm. Dans les allées, le centre du drone reste entre 1,38 m et 3,02 m au-dessus du sol. Le test vérifie chacun des dix girons sur la droite du sens de vol pour écarter la main courante de la mesure de hauteur.

Les sondes traversent la hauteur attendue du vitrage à 55 cm de l’axe, en changeant de côté au retour. Elles rencontrent les [quatre verrières](verrieres.md) sur 5 020 contrôles.

| Verrière | Vers le nord | Vers le sud |
| --- | ---: | ---: |
| Panoramas | 931 | 931 |
| Jouffroy, nef du boulevard | 801 | 800 |
| Jouffroy, nef de la librairie | 346 | 347 |
| Verdeau | 432 | 432 |

Le test vérifie aussi le cadrage de six enseignes à l’aller. La cible doit se trouver à 2 à 6 m de la caméra, à moins de 23° de l’axe optique, avec une ligne de visée dégagée jusqu’à 25 cm de la devanture. Ce contrôle géométrique laisse à l’inspection des images la vérification de la lisibilité des lettres.

| Enseigne | Côté à l’aller | Repère approximatif | États cadrés |
| --- | --- | ---: | ---: |
| Stern | Gauche | 14 s | 46 |
| Grévin | Droite | 47 s | 43 |
| Pain d’Épices | Gauche | 50 s | 45 |
| Librairie du Passage | Droite | 65 s | 30 |
| Librairie JN Santon | Droite | 83 s | 44 |
| Librairie Farfouille | Gauche | 87 s | 46 |

## Chronométrage matériel

Pour le même parcours en plein écran, la commande du jeu est `./jouer.sh --vulkan --chrono-boulevards`. Le profil de la visite et du chronométrage est Extrême 110 %. Les rapports utilisent le code `boulevards`. Le site 51 du premier relevé devient le départ numéroté 47 à partir des [défis des passages](../v87/README.md). Le [vérificateur](../../tools/verifier_halles.py) compare la trace au vol CPU. Pour une mesure via la session du ThinkPad, suivre les [consignes du relais](../v16/relais-780m.md). Les contrôles CPU ci-dessus renseignent uniquement sur le comportement simulé.

## Vol de référence sur la Radeon 780M

Le rapport du 26 décembre identifie AMD Radeon 780M Graphics, RADV PHOENIX, Wayland et Vulkan. Le jeu a présenté **61,66 i/s en moyenne** en plein écran 1 920 × 1 200, Extrême 110 %, scène et reflets à 2 112 × 1 320, MSAA 4× et TAA, sans limiteur. Les 11 520 états concordent avec la simulation CPU. Le 99ᵉ centile atteint **20,36 ms**. L’image la plus lente prend **24,20 ms** à 173,67 s sur le tronçon `panoramas-retour`. Au total, 193 images dépassent 20 ms.

| Secteur, deux sens réunis | Images | Moyenne en i/s | P99 en ms | Maximum en ms |
| --- | ---: | ---: | ---: | ---: |
| Panoramas | 3204 | 58,65 | 20,88 | 24,20 |
| Jouffroy, les deux nefs | 3480 | 60,23 | 20,55 | 23,61 |
| Escalier et paliers | 840 | 67,43 | 18,28 | 20,02 |
| Verdeau | 2094 | 63,02 | 19,44 | 20,85 |
| Traversées de rue | 1260 | 66,11 | 18,40 | 19,44 |
| Départ, demi-tour et arrivée | 642 | 66,27 | 17,96 | 18,90 |

Une seule passe en plein écran. Sur la précédente géométrie, le vol s'arrêtait au premier mur. Cette mesure sert de référence pour une prochaine comparaison sur le même parcours. La courbe du vol regroupe les temps par douze images. Le tableau conserve les valeurs par image.
