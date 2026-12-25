# IKAROS 0.23 · Phase 4 · La lumière à hauteur de rue

À Paris, choisir Rivoli, départ 17, puis longer les boutiques face aux Tuileries. La lumière reçue sous la voûte dépend désormais de la hauteur et de l’orientation de chaque surface. En vol rasant, la vitrine, les produits et le mur du fond défilent à des vitesses différentes. Les passages sous la passerelle d’Elizabeth Quay et devant le chalet du Val d’Or emploient le même système d’éclairage.

Cette phase concerne la version locale en développement. Elle conserve le moteur graphique d’IKAROS, la simulation à 480 Hz et les commandes du joueur. Les nouveaux volumes et le masque du miroir utilisent SDL GPU et Vulkan. Les corrections de géométrie et de coordonnées des façades profitent aussi aux parties communes du jeu. OpenGL garde son éclairage habituel.

## Trois travaux intégrés

| Travail | Effet attendu en vol | Vérification |
|---|---|---|
| [Matériaux et vitrines](matieres.md) | Les fibres suivent les montants, les joints et les filets de laiton s’atténuent à distance. Le filtre suit la profondeur apparente des présentoirs. | Les 181 vitrines des 32 rangées sont couvertes. Le mur de retour est exclu. Une nouvelle séquence latérale distingue vitrage et seuil. |
| [Lumière indirecte](cuisson.md) | Le dessous de la voûte, le pilier et le sol reçoivent des parts de ciel différentes. Le soleil, les lampes, la circulation et les ombres mobiles restent dynamiques. | 1 008 114 sondes dans quatre zones sur trois cartes, 512 rayons par sonde. Les sorties sur un et six fils du Ryzen sont identiques octet par octet. |
| [Fluidité](fluidite.md) | Les jonctions des arcades perdent les surfaces superposées. Dans le miroir parisien, le moteur évite le dessin des zones que l’eau ne peut pas refléter. | 24 piliers en double retirés, 189 conservés. Comparaison à pose fixe sur les huit repères parisiens, puis contrôle en pleine résolution. |

## En vol sur la Radeon 780M

Le [bilan des optimisations de fluidité](regularite.md) distingue les premiers relevés, le témoin instrumenté et la version retenue. Lors du dernier contrôle, les 7 200 images de vol et les 4 800 images des caméras sont restées sous 20,83 ms. La préparation des textures de Paris et Perth se déroule en parallèle du rendu des reflets. Au lac, les berges et le relief limitent les calculs invisibles depuis le drone.

### Première campagne après redémarrage

Le 24 décembre 2026, le jeu a confirmé **AMD Radeon 780M Graphics (RADV PHOENIX)** au démarrage et dans chaque rapport. La campagne après redémarrage comporte un vol FPV de 30 s par trajet sur le ThinkPad, en plein écran sous Wayland, à 1 920 × 1 200, profil Moyen dynamique, météo variable, TAA, MSAA 4× et limite à 60 i/s. La scène et les reflets sont restés à 100 % pendant les vols. Le niveau de détail a varié entre 1 et 2.

| Trajet | Images | Moyenne | P99 | Maximum | Images > 20,83 ms | Travail médian, phase 3 → 4 |
|---|---:|---:|---:|---:|---:|---:|
| Rivoli | 1 761 | 58,67 i/s | 28,49 ms | 48,37 ms | 34 | 14,88 → 12,41 ms |
| Seine | 1 728 | 57,59 i/s | 40,85 ms | 50,13 ms | 64 | 13,68 → 12,67 ms |
| Perth | 1 798 | 59,93 i/s | 16,68 ms | 45,33 ms | 1 | 11,29 → 11,65 ms |
| Val d’Or | 1 777 | 59,22 i/s | 27,02 ms | 42,33 ms | 24 | 11,57 → 11,76 ms |

Le P99 est le temps en dessous duquel se situent 99 % des intervalles entre images. Le travail exclut la temporisation à 60 i/s et inclut l’attente de fin du rendu mesurée par le processeur. La [référence historique](../v66/phase-4.md#passages-ciblés) et la phase 4 ont été mesurées à des moments différents. La phase 3 comptait zéro intervalle au-delà de 20,83 ms sur 7 188 images. La première séance de phase 4 comptait 123 dépassements sur 7 064 images. Sur les dix repères ciblés, seules les fenêtres de la Seine autour de 24,23 et 24,95 s dépassent ce seuil.

Les contrôles des seize caméras sont distincts des quatre vols. La scène est restée à 100 %. Au lac, la caméra Cinéma a réduit les reflets à 90 % sur 205 de ses 300 images. La part de fortes variations de luminance sous les arcades diminue de 1,148 % à 0,978 % sur 40 triplets compensés en mouvement. Le gradient moyen passe de 5,48 à 5,39. Ce contrôle écarte le ciel, l’eau et les objets animés.

### Comparaison ciblée sur la Seine

Une deuxième séance a alterné les versions dans l’ordre **3, 4, 4, 3**, avec deux passages de 25 s chacune, de 4,20 à 29,20 s après préchauffage. Les copies instrumentées emploient le même chronométrage, le même profil et la même définition. La phase 3 conserve les adaptations de compatibilité Vulkan. Les statistiques ci-dessous regroupent les images des deux passages de chaque version.

| Version | Images | Moyenne | P99 | Maximum | Travail médian | Travail > 16,67 ms |
|---|---:|---:|---:|---:|---:|---:|
| Phase 3 | 2 987 | 59,72 i/s | 18,17 ms | 19,27 ms | 13,41 ms | 266 |
| Phase 4 | 3 000 | 59,97 i/s | 16,75 ms | 17,53 ms | 12,49 ms | 3 |

Sur cet extrait, la phase 4 économise 0,91 ms de travail médian par image, soit 6,8 %. Aucun des 5 987 intervalles ne dépasse 20,83 ms. Les fortes pointes de la première séance ne se sont reproduites sur aucune des deux versions. Leur cause reste à établir. Les contrôles suivants ont conservé le début des vols et [séparé la préparation, la soumission et l’attente](regularite.md#relire-un-passage).

## Où la lumière change

Le [champ d’éclairage général](../v51/README.md) reste disponible sur toute la carte. Quatre petites grilles le complètent près des arcades du Meurice, de la terrasse des Halles, du pont d’Elizabeth Quay et du chalet est. Le calcul tient compte du ciel visible et d’un rebond diffus sur la géométrie fixe. Les sondes ne reproduisent ni les rebonds multiples, ni la transmission du verre, ni un renvoi coloré par l’eau animée. Elles utilisent le premier rebond et le ciel pour moduler la partie diffuse du rendu.

Le [shader](../../src/gpu/lighting.glsl) interpole les directions de la surface. La transition occupe les 1,20 derniers mètres de la grille, puis l’effet s’atténue entre 32 et 56 m de la caméra. Seules les données de la carte courante sont chargées, soit 9,35 Mio à Paris, 6,72 Mio à Perth ou 7,00 Mio au lac avant l’allocation par le pilote. Les quatre fichiers compressés occupent 6,11 Mio sur disque.

Le [lecteur du format IKZ1](../../src/gpu/local_light.hpp) contrôle la carte, le nom de la zone, la grille, la révision de la géométrie et l’intégrité du flux. Une zone invalide conserve l’éclairage général. Sous Vulkan sur la Radeon 780M, le passage de jour et du soir devant la galerie présente les mêmes images de secours sans fichiers, puis avec un fichier périmé et un autre tronqué. Le générateur utilise Embree 4 pendant la fabrication des données. Le jeu reste indépendant de cette bibliothèque.

## Contrôle Vulkan

Le premier prototype attribuait le même emplacement à la texture 3D d’éclairage et au tampon des lampadaires. Sur ce prototype, le pilote a signalé une perte du périphérique Vulkan. Le correctif sépare les liaisons 13 et 14 du groupe 2. Le [contrôle au chargement](../../src/gpu/fragment_layout.hpp) vérifie que les emplacements et les catégories de ressources correspondent au contrat SDL avant de transmettre les modules au pilote. Le [test de régression](../../tests/gpu_local.cpp) reproduit la collision sur une copie du programme compilé en mémoire.

Le jeu demande maintenant Vulkan 1.1, en accord avec la cible de compilation des shaders. Sur la série de vérification de la Seine, la couche de validation signale zéro erreur et deux avertissements de compatibilité future liés aux barrières de textures 3D de SDL et à l’extension de maintenance 9. Aucun changement de pilote n’a été nécessaire.

## Vérifications reproductibles

Après configuration avec les dépendances SDL GPU, depuis la racine du dépôt, ces commandes compilent le moteur et exécutent les contrôles sans lancer un vol.

```sh
cmake -S . -B build
cmake --build build --parallel 5 --target ikaros_gpu ikaros_clearance
cmake --build build --parallel 5
ctest --test-dir build -j 3 --output-on-failure
PYTHONPATH="$PWD/tools" python3 -B -m unittest discover -s tests -p 'test_*.py'
build/deuche_test --sweep
build/ikaros_clearance assets/paris/traffic.ikt assets/paris/junctions.ikj 64 --cycle
build/ikaros_clearance assets/perth/traffic.ikt assets/perth/junctions.ikj 64 --cycle
```

La configuration avec Embree passe 81 tests CTest et 116 tests Python. La configuration sans Embree conserve le chargement des fichiers. Les 35 programmes SPIR-V ont été validés pour Vulkan 1.1. Les dix départs de la 2 CV parcourent 9 025,83 m sans franchissement au rouge. Les contrôles de circulation couvrent 413 approches à Paris et 937 à Perth sur 8 192 instants par ville.

[Plan initial de la phase 4](../v66/phase-4.md) · [Feuille de route](../v66/feuille-de-route.md) · [Relais de mesure du ThinkPad](../v16/relais-780m.md)
