# Lumière sous les porches de la rive droite

En entrant dans une cour, le pavé retrouve progressivement la lumière du ciel. Sous un porche, les murs et le plafond interceptent une partie de cette lumière. Le [calcul hors ligne](../../tools/local_light_bake.hpp) conserve pour chaque sonde six directions, avec une composante de ciel visible et un rebond diffus coloré. Il emploie la géométrie des passages, y compris les auvents et les détails fixes. Les véhicules, les passants et les arbres instanciés sont exclus de ce calcul.

## Six grilles supplémentaires

Les [positions et dimensions](../../src/gpu/local_light.hpp) sont celles des passages ouverts dans la carte. Les axes suivent les rues. Les quatre porches du Village et les deux cours partagent une grille. La grille de Morland suit le passage de l’Île-Louviers du boulevard à la sortie côté Seine. Sur le quai de la Mégisserie, seules les premières devantures sous store sont couvertes.

| Fichier | Grille X × Y × Z | Pas en mètres X × Y × Z | Octets bruts |
| --- | ---: | --- | ---: |
| `sens.ikz` | 55 × 17 × 27 | 0,46 × 0,435 × 0,46 | 605 880 |
| `beauvais.ikz` | 29 × 21 × 63 | 0,50 × 0,455 × 0,52 | 920 808 |
| `village.ikz` | 89 × 15 × 125 | 0,55 × 0,46 × 0,54 | 4 005 000 |
| `eginhard.ikz` | 51 × 15 × 21 | 0,48 × 0,425 × 0,43 | 385 560 |
| `morland.ikz` | 23 × 17 × 201 | 0,56 × 0,52 × 0,63 | 1 886 184 |
| `megisserie.ikz` | 75 × 15 × 21 | 0,545 × 0,446 × 0,452 | 567 000 |

Les 348 768 nouvelles sondes occupent 8 370 432 octets bruts, soit 7,98 Mio. Les treize grilles parisiennes totalisent 23 251 224 octets. Chaque texture utilise six couches de quatre octets par sonde. Le [contrôle de format](../../tests/gpu_local.cpp) limite chaque axe de texture à 1 024 texels, hauteur empilée comprise. Les volumes existants de Paris, Perth et du Val d’Or conservent leurs dimensions et leurs positions.

## Raccords

Le rendu lie une seule texture locale à la fois. Sens, le Village et Éginhard sont proches. Pour ces trois grilles, le fondu de la caméra s’étend de 12 à 21 m. Toutes les autres gardent le fondu de 32 à 56 m. Le [calcul de sélection](../../src/gpu/lighting.hpp) ajoute à la portée la distance du décalage selon la normale. Même en entourant les deux grilles les plus proches de sphères incluant ces marges, il reste plus de 10 m de séparation entre le Village et Éginhard.

Les composantes libres `z` et `w` du réglage de qualité transmettent les deux distances au [programme de rendu](../../src/gpu/lighting.glsl). Les composantes du relief et de la pénombre, les 160 octets du tampon et le format IKZ1 sont conservés. Le raccord aux limites de la grille garde une largeur de 1,20 m. Hors du volume, le rendu retrouve l’éclairage général de la carte. Les grilles restent facultatives en vol manuel.

## Vérification CPU

Le [test de contraste](../../tests/local_bake.cpp) relit les fichiers comprimés, interpole huit sondes par point et compare la réponse du ciel pour une normale verticale. Les deux points de chaque paire sont dans la partie de pleine intensité de la grille. Les valeurs suivantes proviennent du calcul isolé des six zones sur la carte de travail à 95 calques. Un résultat de 1 correspond à un ciel entièrement dégagé dans cette direction.

| Repère | Sous couverture | À découvert |
| --- | ---: | ---: |
| Sens, porte et cour | 0,086 | 0,290 |
| Beauvais, vestibule et cour | 0,000 | 0,233 |
| Village, centre ouest | 0,011 | 0,338 |
| Village, centre est | 0,002 | 0,256 |
| Village, Rabelais ouest | 0,015 | 0,327 |
| Village, Rabelais est | 0,004 | 0,306 |
| Éginhard, côté rue Saint-Paul | 0,000 | 0,350 |
| Éginhard, côté ruelle | 0,000 | 0,152 |
| Morland, boulevard | 0,078 | 0,472 |
| Morland, tour et jardin | 0,000 | 0,297 |
| Morland, côté Seine | 0,007 | 0,507 |
| Mégisserie, store et trottoir | 0,150 | 0,578 |

Ces valeurs arrondies décrivent la visibilité du ciel. La couleur finale dépend aussi du rebond, du soleil, de l’heure et des matériaux. Les douze comparaisons portent sur des écarts minimaux pour accepter les petites variations de géométrie. Les contrôles de sélection vérifient également le fondu, le décalage des normales, l’absence de recouvrement et le maintien du réglage de qualité. Les cinq variantes de programme fragment ont été compilées et vérifiées en SPIR-V sur CPU. Ces contrôles ne mesurent pas la vitesse de rendu du GPU.

Pour régénérer les données de Paris dans un dossier séparé, il faut une compilation avec Embree 4. Le test complet des repères attend également les fichiers de Perth et de la montagne, dans le même dossier avec les révisions correspondant à cette compilation.

```sh
cmake --build build --target ikaros_local_light local_bake_test gpu_local_test
mkdir -p .work/controle-lumiere
build/ikaros_local_light paris .work/controle-lumiere
build/ikaros_local_light perth .work/controle-lumiere
build/ikaros_local_light alpine .work/controle-lumiere
build/local_bake_test .work/controle-lumiere
ctest --test-dir build -R '^gpu_local$' --output-on-failure
python3 -m unittest tests.test_validation_vol
```
