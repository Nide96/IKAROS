# IKAROS 0.21 · Matériaux et lumière de proximité

Les phases 7 et 8 s’appliquent aux trois cartes du moteur **SDL GPU / Vulkan**. Choisis le profil **Moyen** dans le lanceur. La lumière du soleil, la météo et l’heure bleue restent réglables pendant le vol.

| Où voler | Ce qu’on peut observer |
|---|---|
| Paris · Rivoli, départ 17 | En rase-mottes, suis un cycliste entre la chaussée et les arcades. Observe les ombres sur les pavés et le contraste entre la pierre et la carrosserie. |
| Paris · Seine | Survole les Tuileries puis les toits. La lumière du ciel revient progressivement en montant au-dessus de la rue. |
| Perth · Elizabeth Quay, départ 1 | Suis les promeneurs de la passerelle côté est. Compare les dalles, l’herbe et le métal. En démo, contrôle la transition vers la rue à 26 s. |
| Val d’Or · Lac alpin | Survole la berge puis le ponton. Compare le bois au ras du sol, les rochers au soleil et la neige dans l’ombre des sapins. |

## Phase 7 · Réponse des surfaces

Les [huit matières](../../src/perth_materials.hpp) conservent les deux images sources et leurs niveaux de détail. Les canaux libres de la texture de pente encodent la rugosité et la visibilité du ciel dans les petits creux. Les estimations utilisent les différences de luminance de part et d’autre de chaque point, y compris au raccord des motifs. Ce sont des valeurs dérivées des images, sans mesure physique sur site.

Le [modèle de réflexion](../../src/gpu/lighting.glsl) combine la distribution GGX, le masquage de Smith-Schlick et le Fresnel de Schlick. Il distingue les surfaces métalliques des matières diffuses. Il s’applique notamment aux chaussées, aux murs, aux toits, aux véhicules, au bois et au relief. La transition vers le rendu distant se termine à 75 m en ville et à 95 m sur le terrain alpin et les acteurs. Les vitrages de monuments, l’eau et les éclairages décoratifs gardent leurs traitements dédiés.

## Phase 8 · Ombres et lumière indirecte

Le [moteur](../../src/gpu/renderer.hpp) garde la projection solaire de 640 m et ajoute une zone de 96 m en 1 536 × 1 536. L’espacement passe de 20,83 à 6,25 cm dans le plan de la lumière. Une transition entre 22 et 32 m maintient le raccord à l’intérieur des deux zones. Le recentrage après 14 m de déplacement suit la grille de la lumière pour limiter le scintillement. Un changement de soleil ou de feuillage hivernal invalide le cache.

Une [seconde projection](../../src/gpu/actors.hpp) reprend les positions et les rotations des roues de l’image courante, ainsi que les silhouettes animées, les vélos et les terrasses. Elle est vidée à chaque image. Elle exclut les disques de contact, les halos et la fumée. Les deux projections proches partagent la même grille et leur visibilité se combine par minimum. Les reflets dans l’eau conservent la projection large.

Le [précalcul](../../src/gpu/bake.cpp) se fait pendant la compilation, sur le processeur. Il projette le sol, les constructions et les couronnes d’arbres, puis [intègre le ciel visible et un rebond diffus coloré](../../src/gpu/bake.hpp) dans huit directions. Le jeu ne lit que les deux niveaux de la carte choisie. Les deux champs de 1 024 × 1 024 occupent ensemble 8 Mio une fois chargés. Les deux textures de profondeur proches ajoutent 18 Mio de données utiles, hors alignement et gestion du pilote.

| Carte | Pas central | Pas extérieur | Taille compressée sur cette compilation |
|---|---:|---:|---:|
| Paris | 4 m | 8 m | 6 556 103 octets |
| Perth | 2,50 m | 12 m | 2 961 639 octets |
| Val d’Or | 0,50 m | 4,50 m | 4 627 404 octets |

Le calcul représente le relief par une hauteur de sol et une hauteur maximale par colonne. Il peut donc simplifier les arches, les ponts et les passages couverts. La contribution décroît avec la hauteur et la distance. Les objets mobiles reçoivent la lumière indirecte précalculée. Leurs propres rebonds lumineux restent hors du modèle.

## Reproduction

Depuis la racine du dépôt, ces commandes compilent le moteur et vérifient les données sur CPU.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 7
ctest --test-dir build --output-on-failure --parallel 4
python3 -B -m unittest discover -s tests -p 'test_*.py'
```

Le [test des textures](../../tests/surfaces.cpp) contrôle les plages et les variations des huit matières. Le [test de lumière](../../tests/gpu_lighting.cpp) vérifie un ciel dégagé, un obstacle coloré, un arbre, la séparation du sol et du toit, l’identité du résultat sur un et six fils de calcul, les deux niveaux de chaque carte et le rejet d’un fichier de la mauvaise ville. Il contrôle aussi la stabilité de la projection et la marge du raccord.

Les fichiers `build/gpu/*.ikb` sont produits avec les shaders et inclus par la préparation du paquet Linux. Conserver ces fichiers à côté des programmes `.spv` en déplaçant le binaire. Le rendu OpenGL conserve son éclairage habituel.

La compilation finale passe les 54 tests CTest et les 46 tests Python. Les 34 modules SPIR-V ont été validés hors ligne pour Vulkan 1.1. Les quatre variantes de façades OpenGL passent le contrôle de syntaxe GLSL. Ces vérifications sur processeur ne mesurent pas la cadence du jeu.

## Rivoli · Fin des arcades

Le [générateur des façades](../../tools/paris_fronts.py) reconnaissait un passage ouvert uniquement si deux parcelles partageaient la même extrémité. Au débouché sur une rue, le [modèle initial](../../tools/paris_pack.py) ajoutait un panneau plein de 3,82 m entre le pilier et la boutique. La paroi latérale de l’immeuble traversait aussi le passage. Certains triangles occupaient presque le même plan, ce qui peut faire alterner les surfaces visibles d’une image à l’autre.

Le [correctif](../../src/rivoli_gallery.hpp) repère les 16 panneaux dans les blocs de la rue de Rivoli. Il retire le panneau de fermeture et découpe le retour de façade à la profondeur de la boutique et à la hauteur du plafond. Les fenêtres des étages conservent leurs coordonnées de texture. Le [chargement de Paris](../../src/metro.hpp) effectue la correction une fois et partage les blocs corrigés avec les collisions, les ombres et les deux moteurs de rendu. L’archive reste intacte.

Le [test de Rivoli](../../tests/rivoli.cpp) envoie dans chaque ouverture neuf segments de 1,62 m perpendiculaires au mur, à trois profondeurs et trois hauteurs. La même sonde appliquée à la version précédente rencontrait 144 obstacles sur 144. Après correction, les 144 segments sont libres. Les 16 piliers, les 16 retours de boutique et les 16 parties hautes testés restent solides. Le parcours des trois secteurs du Meurice reste franchissable.

La préparation élimine aussi 110 triangles identiques, attributs compris, sur 25 blocs corrigés au total. Le [filtrage des façades photographiées](../../src/paris_render.hpp) augmente progressivement aux angles rasants pour atténuer le scintillement des garde-corps. La vue de face conserve le réglage précédent.

Après le dernier vol de Rivoli, le [protocole de capture](../../src/gpu/main.cpp) reprend la vue de la démo à 15 s, fixe la caméra et laisse avancer le temps simulé à 60 Hz. Il attend huit images puis enregistre huit PNG successifs. Les huit fichiers ont des empreintes distinctes. Sur ce cadrage, les [sept écarts consécutifs mesurés dans quatre rectangles](angles.csv) sont nuls en luminance entière 8 bits. Les zones couvrent une corniche, les balcons, l’angle de façade et des arcades. Les coordonnées sont en pixels depuis le coin supérieur gauche. La luminance de contrôle vaut la partie entière de (54 R + 183 V + 19 B) / 256.

Cette vérification porte sur un huitième de seconde environ, caméra fixe, TAA actif. Elle ne quantifie ni le gain par rapport à l’ancien rendu, ni le scintillement en déplacement. Pour revoir le raccord en mouvement, lancer la démo de Rivoli et regarder à droite de la chaussée autour de la quinzième seconde.
## Essais sur la Radeon 780M

Le [relais Codex](../v16/relais-780m.md) a contrôlé le périphérique Vulkan sélectionné au démarrage puis à la fin de chaque parcours. Les rapports indiquent **AMD Radeon 780M Graphics (RADV PHOENIX)**, pilote RADV sous Wayland. Les vols durent 30 s, en 1 920 × 1 200, profil Moyen limité à 60 i/s, TAA, MSAA 4×, météo variable et animations actives. Les mesures de la [phase 6](../v50/README.md) utilisent les références de Rivoli et de la Seine, puis la [série D après le correctif de Perth](../v50/perth.md) pour les deux autres cartes.

| Version retenue | Images | Moyenne (i/s) | 1 % bas (i/s) | P99 (ms) | Max (ms) | Travail médian avant → après (ms) | Images > 20,83 ms | Mises à jour de la zone fixe |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Paris · Rivoli | 1800 | 59,99 | 59,86 | 16,68 | 16,78 | 12,24 → 12,56 | 0 | 55 |
| Paris · Seine | 1800 | 59,99 | 59,84 | 16,68 | 16,77 | 11,76 → 11,96 | 0 | 54 |
| Perth | 1800 | 59,99 | 59,91 | 16,68 | 16,74 | 11,12 → 11,46 | 0 | 28 |
| Val d’Or | 1800 | 59,99 | 59,91 | 16,68 | 16,72 | 11,55 → 11,51 | 0 | 29 |

Le [tableau des vols](vulkan.csv) conserve les identifiants des demandes et des rapports. La série `initial` ajoute les matériaux, les rebonds et les ombres statiques. La série `moving` à Paris ajoute les ombres mobiles et ajuste la couleur du soleil. Pour Perth et le lac, cette dernière configuration est déjà celle retenue. La série `7-8` identifie les quatre passages retenus, dont les deux trajets de Paris après le correctif des arcades.

Le travail exclut la limitation à 60 i/s et l’acquisition de la surface. Il regroupe le temps CPU et l’attente de fin du rendu. Le P99 et le maximum portent sur les intervalles complets entre images. Le 1 % bas est calculé sur les intervalles les plus longs. Ces valeurs ne donnent pas la durée d’exécution du GPU seul. Un passage par trajet et par version ne suffit pas pour isoler le coût de chaque effet.

Lors du passage intermédiaire à Rivoli, les images 1 291 et 1 572 ont duré 24,15 et 22,51 ms. L’acquisition de la surface a pris 8,66 et 9,01 ms, pour 15,48 et 13,50 ms de travail. Ces images restent comptabilisées dans la série `moving`.

À Perth, le premier affichage de la rue après 26 secondes prend 16,67 ms, dont 10,17 ms de travail. Les huit dalles sont réutilisées et 22 véhicules proches restent présents. Le travail maximal des 60 images à partir de la transition atteint 12,09 ms, contre 11,90 ms dans la série D de la phase 6.

Sur les 7 200 images des quatre vols retenus, la scène et les reflets restent à 100 % de leur résolution cible. L’intervalle le plus long atteint 16,78 ms à Rivoli.

Les [contrôles des caméras](cameras.csv) sont séparés des vols principaux. Chaque trajet comporte quatre vues de 300 images, en FPV, poursuite, cinéma et verticale. Les quatre vues FPV tiennent 59,99 i/s en moyenne. La vue cinéma sur la Seine concentre les 11 intervalles supérieurs à 20,83 ms sur les 4 800 images de contrôle. Elle atteint 58,19 i/s de moyenne avec un maximum de 27,09 ms, et la résolution des reflets descend à 90 % tandis que la scène reste à 100 %. La référence de la phase 6 atteignait 58,64 i/s dans cette vue, avec un maximum de 20,59 ms. Ce passage reste à surveiller.
