# Paris · Trains et quais des cinq gares

Les 47 quais doubles ont été élargis. Le bord est à 1,68 m de l’axe de voie dans le jeu. Avant déploiement du marchepied, il reste 27 cm pour un express et 29 cm pour un régional, contre environ 84 à 112 cm auparavant. Ces cotes sont des choix de simulation. Le marchepied laisse 3,6 cm jusqu’au quai une fois ouvert.

À [Austerlitz](austerlitz.md), quatre piliers traversaient les trains garés. Les deux rangées de trois appuis et leurs renforts sont maintenant centrés sur les quais. La voie aérienne conserve son tracé.

Le [chargement des gares](../../src/station_trains.hpp) décale les flancs, la dalle et les bandes de vigilance dans le maillage commun au rendu et aux contacts. Les [marches et les portes](../../src/rail.hpp) ainsi que les [trajectoires des voyageurs](../../src/voyageurs.hpp) utilisent la même distance au quai. Les archives IKH restent inchangées.

## Contrôles CPU

Sur 54 314 blocs, le [test ferroviaire](../../tests/rail.cpp) sonde les 94 bords tous les deux mètres. Cinq balayages longitudinaux par train couvrent l’intérieur de la caisse, sur toute la course pour les 12 rames mobiles et sur leur longueur pour les 14 rames garées. Les contrôles existants couvrent aussi les portes, les marchepieds, les bogies et les quatre métros.

```sh
cmake --build build --parallel 4 --target rail_test voyageurs_test reperes_test gares90_test gares92_test
ctest --test-dir build -R '^(rail|voyageurs|reperes|gares90|gares92)$' --output-on-failure
```

Les cinq tests passent. Aucune mesure graphique. Un sondage complémentaire sur la longueur totale des voies a relevé huit sections à éviter si les trajets changent. Les indices correspondent à `Yard::line(i, side, …)`, à partir de zéro.

| Gare | Sections à revoir hors des trajets actuels |
|---|---|
| [Nord](nord.md) | 0 et 1, des deux côtés, à partir de 166 m environ. La rame garée sur 1 côté positif se termine à 104 m. |
| [Est](est.md) | Aucune détectée |
| [Saint-Lazare](lazare.md) | 2 et 5 côté positif, 10 côté négatif. Conserver le déplacement existant vers 6 côté négatif. |
| [Montparnasse](montparnasse.md) | 9 côté positif au voisinage des piliers |
| [Austerlitz](austerlitz.md) | Aucune détectée après correction |

## Mesure en plein écran du 26 décembre 2026

Le [parcours](../../src/gares_course.hpp) suit une rame qui arrive à quai dans chaque gare. Chaque segment dure 18 secondes simulées avec huit pas de physique par image. Les cinq changements de point de vue et les 72 images de préparation par gare sont exclus des temps. Le [contrôle CPU](../../tests/gares.cpp) produit les 5 400 poses attendues.

Le bilan local confirme la Radeon 780M Graphics (RADV PHOENIX) sous Wayland et Vulkan, en plein écran 1 920 × 1 200, Extrême 110 %, scène et reflets à 2 112 × 1 320, TAA et MSAA 4×, sans limiteur. Un passage, temps de simulation et attente GPU compris. Le moteur a soumis des rames à chaque image. La mesure ne contrôle pas visuellement les textures et le scintillement.

| Gare | FPS moyens | P99 en ms | Images au-delà de 20,83 ms sur 1 080 |
|---|---:|---:|---:|
| Nord | 53,36 | 21,99 | 66 |
| Est | 50,06 | 22,56 | 259 |
| Saint-Lazare | 50,92 | 25,94 | 133 |
| Montparnasse | 67,45 | 17,20 | 0 |
| Austerlitz | 49,93 | 22,20 | 220 |

Ensemble, 53,64 FPS et P99 de 24,37 ms. L’image la plus lente est la première de Saint-Lazare, à 29,06 ms.

Pour répéter le test via le relais confirmé, garder le jeu au premier plan.

```sh
python3 tools/codex_780m.py demander --sdl-gpu --chrono-gares --passes 1 --attendre
```
