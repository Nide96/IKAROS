# IKAROS · Premier vol avec SDL3 GPU et Vulkan

**0.17.0-dev · 20 décembre 2026** · [Retour au jeu](../../README.md) · [Mesures de la Radeon 780M](mesures-780m.csv) · [Crédits des cartes et logiciels](../../CREDITS.md)

![La Seine et la tour Eiffel depuis la caméra FPV du jeu.](seine.webp)

## Essayer la variante

Depuis les sources, garde les [dépendances du jeu](../../README.md) et prévois SDL 3.4 ou plus récent, un pilote Vulkan matériel et `glslc` (Shaderc). CMake utilise aussi `spirv-val` s’il est installé. Le lanceur compile le programme `ikaros_gpu` et ses shaders dans `build/`. La version OpenGL reste disponible avec `./jouer.sh`.

| Vol | Commande depuis la racine du projet |
|---|---|
| Longer les arcades en démonstration | `./jouer.sh --sdl-gpu --rivoli` |
| Survoler la Seine puis voir la tour Eiffel | `./jouer.sh --sdl-gpu --paris --demo` |
| Décoller à Notre-Dame | `./jouer.sh --sdl-gpu --paris 12` |
| Décoller à Elizabeth Quay | `./jouer.sh --sdl-gpu --perth 1` |
| Voir les options sans ouvrir de fenêtre | `./jouer.sh --sdl-gpu --help` |

Chaque démo boucle sur 30 secondes. **Entrée**, **Croix** ou **A** replace le drone au départ du vol manuel, au sol. À Rivoli, il s’agit du départ 17. Relâche les sticks et les gâchettes, puis pousse le stick gauche vers le haut ou maintiens **Espace** pour décoller. En GPS, le stick droit ou les flèches servent à se déplacer. Pour passer directement de GPS à Acro, appuie trois fois sur **F** ou trois fois sur la direction droite de la croix.

| Action | Clavier | DualSense | Xbox |
|---|---|---|---|
| Démo ou pilotage | Entrée | Croix | A |
| GPS, Altitude, Angle, Acro, Sport | F | Droite | Droite |
| Sport ou GPS | B | L1 + Haut | LB + Haut |
| Changer de départ avant le décollage | N | L1 + Droite | LB + Droite |
| Dégagé, pluie, neige, variable à Paris | F5 | L1 + Bas | LB + Bas |
| Soleil ou heure bleue | L | L1 + Gauche | LB + Gauche |
| Afficher les instruments | H | Gauche | Gauche |
| Repartir au sol | R | Carré | X |
| Pause et aide | P | Options | Menu |

**F9** affiche le débit avec les instruments. **F11** bascule en plein écran. **F12** enregistre un PNG dans `captures/`. **M** coupe le son et **Échap** quitte le jeu. Ajoute `--eco` pour désactiver le MSAA en vol libre ou en démonstration.

## Captures de la Radeon

| Rue de Rivoli à 7 s | Sous la pluie à 12 s |
|---|---|
| ![Les façades de la rue de Rivoli au soleil.](rivoli.webp) | ![Passage au ras des façades sous la pluie, instruments visibles.](pluie.webp) |

![Sous le pont d’Iéna à 5 s, en hiver.](neige.webp)

Les quatre vues viennent du jeu à 1 920 × 1 200. La vue de la tour Eiffel en haut de page correspond à la 24ᵉ seconde. Les PNG d’origine sont enregistrés avant le chronométrage. La copie WebP sert à la documentation. Les vues sous la pluie et sous la neige montrent le rendu avec les instruments. Les mesures ci-dessous portent uniquement sur les trajets au soleil sans instruments.

## Ce qui fonctionne

Le [programme expérimental](../../src/gpu/main.cpp) utilise le périphérique Vulkan sélectionné par SDL GPU. Il reprend les cartes existantes, les [trajectoires communes](../../src/city_routes.hpp), les réglages Acro et les collisions. Le [pilotage](../../src/gpu/pilot.hpp) effectue des pas physiques de 1/480 s sur le fil du jeu. La préparation des animations et le décodage anticipé des quartiers utilisent des fils de calcul séparés.

Le [rendu](../../src/gpu/renderer.hpp) emploie une profondeur inversée pour le vol, des ombres solaires, les photographies de façades, les textures des monuments et un reflet planaire de l’eau. Les voitures, les piétons et les bateaux parisiens partagent leur position entre la vue principale et le reflet. La météo de Paris reste visuelle. Une carte des toits protège les galeries des précipitations.

La [zone de reflet](../../src/gpu/reflection.hpp) dépend du champ de vision, de l’inclinaison de la caméra et de la distance minimale à l’eau. À Paris, les dalles complètes de 128 m entièrement au-dessus du fleuve permettent d’exclure des lignes de pixels. Une dalle absente ou incomplète peut contenir de l’eau. À Perth, seul l’horizon limite la zone. La projection et la résolution du reflet restent inchangées.

## Limites de cette version

Cette page décrit le premier essai. La [version pour les trois cartes](../v27/README.md) ajoute le Val d’Or, le filtre temporel et des mesures matérielles à Perth.

Le rendu Vulkan couvre le vol libre FPV à Paris et Perth. Les menus complets, le Val d’Or, les défis chronométrés, la poursuite, la Blackbox et la relecture restent disponibles dans le jeu OpenGL. Lors d’une chute dans l’eau, la caméra Vulkan s’arrête à la surface. Le filtre temporel d’OpenGL reste à porter, ce qui peut rendre les détails fins plus instables en mouvement.

Les tests CPU couvrent les 19 départs parisiens, les 6 départs de Perth, la caméra, le pilotage, les collisions, la manette Xbox virtuelle, le chargement des quartiers et des textures et les limites du reflet. La validation sur la Radeon couvre les deux démonstrations parisiennes. Le vol à Perth et les manettes physiques restent à tester avec cette variante.

## Mesures sur la Radeon 780M

| Trajet | FPS médians | 1 % bas | P99 | Intervalles au-delà de 16,67 ms |
|---|---:|---:|---:|---:|
| Rue de Rivoli | 62,08 | 42,22 FPS | 21,80 ms | 1 894 sur 5 581 (33,9 %) |
| Seine et tour Eiffel | 85,05 | 47,89 FPS | 19,26 ms | 682 sur 7 667 (8,9 %) |

![À Rivoli, les deux premières secondes sont les plus coûteuses. Sur la Seine, les ralentissements sont plus nombreux après le changement de caméra à 20 s.](cadence.svg)

Le tableau reprend les médianes de trois passages de 30 secondes par trajet. Les proportions cumulent les trois passages. À Rivoli, les deux premières secondes concentrent le plus de retards. Sur la Seine, la première image de la tour Eiffel prend 24,10 ms en médiane. Sur les six passages, seuls les six derniers intervalles, un par trajet chronométré, dépassent 33,33 ms. Ils incluent l’attente de fin de mesure. Le maximum avant cette attente est de 26,99 ms.

Le [relevé complet](mesures-780m.csv) distingue le premier essai avec un reflet intégral (`full`, un passage par trajet) et la série optimisée (`band`, trois passages). Le premier essai donnait 55,43 FPS à Rivoli et 83,96 FPS sur la Seine. Les quatre vues témoins ont conservé la même empreinte SHA-256 sur les deux versions. Ce contrôle porte sur quatre instants précis. Le [détail par seconde](par-seconde.csv) donne les volumes et les temps de la série optimisée, chaque intervalle étant compté dans la seconde où il commence.

Le ThinkPad utilise Wayland, SDL 3.4.22 et le pilote RADV. Le jeu vérifie au début et à la fin de chaque parcours que le périphérique actif est **AMD Radeon 780M Graphics (RADV PHOENIX)**. Le protocole refuse les moteurs logiciels. La scène et les reflets utilisent 1 920 × 1 200, MSAA 4×, sans VSync ni filtrage temporel. Les démos interactives utilisent la synchronisation verticale par défaut.

Les intervalles mesurés vont d’une soumission d’image à la suivante. L’attente des commandes restantes est incluse dans le dernier échantillon de chaque passage. Le P99 indique le temps sous lequel se situent 99 % des intervalles. Le 1 % bas est calculé à partir du temps moyen du centième le plus lent. Le test OpenGL synchronise chaque image et inclut d’autres effets. Ces deux protocoles ne permettent pas d’isoler le gain de l’API graphique.

### Reproduire le contrôle

La série finale a validé 13 248 intervalles. Les 22 tests CPU, les 14 tests du relais et la validation des 14 modules SPIR-V passent sur le poste de développement.

Depuis la session graphique du ThinkPad autorisée pour le GPU, lance `python3 tools/mesurer_780m.py --sdl-gpu`. Depuis une autre session, utilise le [relais local](../v16/relais-780m.md). Chaque passage doit garder le premier plan pendant 30 secondes. Le programme recommence le trajet si la fenêtre perd le focus. Les rapports et les intervalles sont dans `runs/sdlgpu-*.txt` et `runs/sdlgpu-*.csv`. Les clichés portent le même nom dans `captures/`, avec le suffixe `-meteo` pour la seconde ambiance.

Pour vérifier uniquement la compilation, les tests CPU et la logique du relais, utilise ces commandes depuis la racine du projet.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4 --target all ikaros_gpu
ctest --test-dir build --output-on-failure
python3 -B -m unittest discover -s tests -p test_codex_780m.py
```
