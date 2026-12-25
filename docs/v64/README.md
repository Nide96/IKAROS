# IKAROS 0.23.0-dev · Phase 1 · Mémoire et géométrie à Paris

Les vols Vulkan de Paris utilisent deux caches calculés pendant la compilation. L’utilisateur garde ses réglages et ses cartes. Les archives de collision, les coordonnées des bâtiments et le moteur OpenGL restent inchangés.

## Textures

Le [préparateur BC7](../../tools/bake_facades.cpp) utilise quatre tâches CPU au maximum pour convertir les 72 photographies de façades. Chaque couche de 768 × 768 possède dix niveaux, image de base comprise. Le dernier niveau est un échantillon centré comme lors de la réduction linéaire de 3 × 3 à 1 × 1. Le shader utilise cette valeur pour ajuster l’exposition à toutes les distances.

Le [chargeur](../../src/gpu/renderer.hpp) vérifie le format accepté par le périphérique actif, la signature des données source et l’intégrité du cache. Les blocs BC7 sont lus directement dans le tampon de transfert. Le jeu peut charger les photos en RGBA8 si la compression est indisponible ou si le cache est absent, périmé ou incomplet. Les 29 couches qui codent le relief et la réflectance des monuments restent en RGBA8 dans un tableau séparé. Sur OpenGL, photographies et reliefs continuent à partager le tableau d’origine.

| Données de texture, niveaux inclus | RGBA8 d’origine | Avec BC7 |
|---|---:|---:|
| 72 photographies | 216 Mio | 54 Mio |
| 29 couches de relief | 87 Mio | 87 Mio |
| Ensemble | 303 Mio | 141 Mio |

Les 162 Mio représentent l’écart entre les données utiles. La VRAM résidente varie aussi avec les allocations du pilote et le chargement des quartiers.

## Ordre de dessin

Le [préparateur de géométrie](../../tools/bake_order.cpp) travaille sur les blocs indexés de la couche de détail 2. Il exclut les pages présentant des conflits de surface et respecte les limites de visibilité, les matériaux et leurs variantes. Les surfaces découpées gardent leur ordre. Il retient les séquences qui réduisent d’au moins 5 % le nombre simulé de transformations de sommets avec 32 entrées de cache, sans régression simulée à 16 et 64 entrées.

Sur la carte utilisée pour cette phase, 598 blocs sont retenus, soit 1 700 679 triangles. Sur cette sélection, la simulation passe de 3 893 767 à 3 108 686 transformations. Le résultat varie avec le contenu de la carte. Il ne prédit pas le nombre d’images par seconde.

Les deux fils de décodage partagent une table en lecture seule. [Le lecteur IKO1](../../src/gpu/draw_order.hpp) vérifie chaque permutation et la signature du bloc filtré avant de l’utiliser. Une incohérence conserve l’ordre d’origine. Les collisions, le sol, les arbres et les autres cartes ne passent pas par cette optimisation.

## Reproduire les contrôles CPU

Depuis la racine du dépôt, sur une configuration avec SDL GPU et glslc disponibles, les commandes suivantes ne créent aucun périphérique graphique.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4 --target ikaros_launch gpu_city_cache_test gpu_textures_test
ctest --test-dir build -R '^(gpu_city_cache|gpu_textures)$' --output-on-failure
```

[Le test des caches](../../tests/gpu_city_cache.cpp) contrôle l’intégrité des blocs BC7, la conservation de chaque pixel de relief, de chaque triangle réordonné et de ses attributs. Il teste aussi les fichiers absents ou tronqués, les signatures invalides et le retour à l’ordre d’origine.

Les fichiers `gpu/paris.i7c` et `gpu/paris.iko` accompagnent les shaders dans le paquet Linux. Ils ajoutent environ 57,3 Mio avant compression du paquet. Les archives originales restent nécessaires pour OpenGL et le chemin de secours. [Les deux petites bibliothèques de préparation](../../tools/third_party/README.md) ne sont pas chargées en vol.

## Vérification en vol

Le rapport Vulkan donne le format effectivement utilisé, le nombre de blocs admissibles et le nombre de blocs réordonnés chargés au cours du test. Ce dernier inclut les chargements anticipés. Le comparer à la même version de carte à résolution, qualité, météo et trajets identiques. Une moyenne proche de la limite à 60 i/s ne suffit pas pour conclure à une accélération.
