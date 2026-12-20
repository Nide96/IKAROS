# IKAROS · Paris en mouvement sur la Radeon 780M

**SDL3 GPU et Vulkan · 0.17.1-dev · 20 décembre 2026** · [Jeu complet](../../README.md) · [Mesures](mesures-780m.csv) · [Détail par seconde](par-seconde.csv) · [Crédits](../../CREDITS.md)

![Rue de Rivoli à l’heure bleue, sous la pluie. Les réverbères éclairent la chaussée et les passants se mettent à l’abri sous un parapluie.](rivoli-bleu.webp)

## Essayer le profil moyen

Depuis les sources, avec les [dépendances du jeu](../../README.md), SDL 3.4 ou plus récent, un pilote Vulkan matériel et `glslc`, lance la démo des arcades.

```bash
./jouer.sh --sdl-gpu --medium --rivoli
```

La démo traverse les trois ambiances en 30 secondes. **Entrée**, **Croix** sur DualSense ou **A** sur Xbox te place au sol au départ 17. Relâche les sticks et les gâchettes, puis pousse le stick gauche vers le haut ou maintiens **Espace** pour décoller. En vol libre, le cycle météo dure trois minutes.

| Envie de voler… | Commande |
|---|---|
| Sous le pont d’Iéna puis vers la tour Eiffel en démo | `./jouer.sh --sdl-gpu --medium --paris --demo` |
| Au-dessus du parvis de Notre-Dame | `./jouer.sh --sdl-gpu --medium --paris 12` |
| Aux Tuileries, à côté des arcades | `./jouer.sh --sdl-gpu --medium --paris 17` |
| À Perth, au départ d’Elizabeth Quay | `./jouer.sh --sdl-gpu --medium --perth 1` |

**F9** affiche les FPS, le niveau de détail et le temps de travail lissé. **F5** alterne ciel dégagé, pluie, neige et météo variable à Paris. **L** passe du soleil à l’heure bleue. **T** bascule le filtre temporel. **F11** passe en plein écran. **F12** enregistre une capture dans `captures/`.

**F** parcourt GPS, Altitude, Angle, Acro et Sport. **B** bascule entre Sport et GPS. Les [commandes des manettes](../v22/README.md#essayer-la-variante) restent disponibles. Cette première version dynamique de Vulkan se limitait au vol FPV à Paris et Perth. Le [Val d’Or et les nouveaux vols à Perth](../v27/README.md) sont désormais disponibles avec le même profil. Le jeu par défaut, lancé avec `./jouer.sh`, conserve OpenGL, le Val d’Or, les menus complets, la poursuite, les défis et la Blackbox.

## Ce qui bouge

| Les Tuileries et les arcades | À deux mètres au-dessus de la Seine |
|---|---|
| ![Piétons et façades le long de la rue de Rivoli.](rivoli.webp) | ![Reflets de la tour Eiffel et du pont d’Iéna dans la Seine.](iena.webp) |

- À Paris, les voitures projettent des ombres de contact. Les phares, les feux de freinage et les réverbères éclairent le sol à l’heure bleue et pendant les intempéries. Les reflets s’intensifient sur le bitume mouillé. Une grille de cellules de 8 m limite les calculs aux sources proches de chaque point de la chaussée.
- Certains passants ouvrent leur parapluie sous la pluie. Quarante pigeons répartis sur dix secteurs battent des ailes, planent et s’écartent à l’approche du drone. La version actuelle détecte les contacts avec les passants. Les oiseaux restent décoratifs. Les voitures et les bateaux conservent leurs collisions.
- Les couronnes des arbres plient avec les rafales, les gouttes créent des rides et les sillages déforment le reflet des berges. Les ombres des arbres conservent leur position au repos. Le vent des arbres et le mouvement de l’eau fonctionnent aussi à Perth. La météo variable et les groupes de piétons et d’oiseaux sont propres à Paris.
- Après un atterrissage, le trafic continue pendant que le compteur de vol s’arrête. La pause immobilise la scène. Les effets météo restent visuels. Le pilotage et les collisions utilisent les mêmes pas physiques de 1/480 s à tous les niveaux de détail.

## Comment le jeu dépense la marge disponible

Le profil moyen plafonne le débit à 60 FPS. Le jeu attend la fin des commandes Vulkan et mesure le travail avant d’attendre l’échéance de l’image suivante. La régulation exclut le temps passé à attendre la surface d’affichage, les captures d’écran et les pauses. Après 90 images légères, elle peut relever le niveau. Quatre images consécutives au-delà de 20,83 ms peuvent le faire baisser. Une pointe isolée ne suffit pas.

| Détail visuel | Allégé | Normal au départ | Dense |
|---|---:|---:|---:|
| Portée des passants | 57 m | 93 m | 138 m |
| Portée des oiseaux | 72 m | 118 m | 168 m |
| Portée des voitures | 340 m | 650 m | 650 m |
| Portée du filtrage fin des ombres | 84 m | 122 m | 160 m |
| Gouttes de pluie au maximum | 3 750 | 5 625 | 7 500 |
| Flocons au maximum | 2 300 | 3 450 | 4 600 |

Le [rendu](../../src/gpu/renderer.hpp) écarte les surfaces cachées avant les calculs coûteux de matériaux. Les [indices 16 bits](../../src/gpu/indexed.hpp) regroupent les sommets strictement identiques en conservant l’ordre des triangles. Les [arbres](../../src/gpu/trees.comp) et les [précipitations](../../src/gpu/drops.comp) utilisent les shaders de calcul et les commandes de dessin indirect. Le CPU prépare en parallèle les animations et les quartiers.

Le [filtre temporel](../../src/gpu/temporal.frag) stabilise les détails du décor en mouvement. Il rejette les points qui ne correspondent plus à la profondeur précédente et repart de zéro après une coupure de caméra. Les instruments sont tracés après le filtrage. Ce traitement peut atténuer le scintillement sans le supprimer partout.

## Mesures sur le ThinkPad

Trois passages de 30 secondes par trajet, en alternance, avec contrôle du périphérique actif avant et après chaque vol. La scène et les reflets sont en 1 920 × 1 200, avec MSAA 4×, filtre temporel actif, météo variable et instruments masqués. Le jeu utilise **AMD Radeon 780M Graphics (RADV PHOENIX)** sous Wayland. La présentation est immédiate pendant le test. En jeu, le profil moyen privilégie le mode Mailbox quand il est disponible.

| Médianes des trois passages | FPS | 1 % bas | P99 | Pire intervalle des trois vols | Au-delà de 20,83 ms |
|---|---:|---:|---:|---:|---:|
| Rue de Rivoli | 59,99 | 59,88 FPS | 16,68 ms | 16,96 ms | 0 sur 5 400 |
| Seine et tour Eiffel | 59,99 | 59,44 FPS | 16,68 ms | 19,14 ms | 0 sur 5 400 |

La durée médiane du travail avant la pause du limiteur atteint 11,84 ms à Rivoli et 11,85 ms sur la Seine. Le niveau dense a servi pour 94,9 % des images.

![Temps de travail médian et maximum avant la pause du limiteur sur chaque seconde des deux trajets.](temps.svg)

La coupure de caméra à la 20ᵉ seconde change de quartier en une image. Avant la dernière optimisation, la première vue de la tour Eiffel prenait 22,18 ms en médiane. Avec le [préchargement des dalles](../../src/gpu/textures.hpp), cette vue prend 18,64 ms, soit une baisse de 16,0 %. Le cache réserve 29 Mio à Paris pour les routes et les photographies aériennes. Il prépare au plus une dalle par image pendant les périodes stables. Au changement de quartier, chaque passage a réutilisé 22 dalles directement sur le GPU. Les téléportations vers des zones absentes du cache peuvent encore nécessiter un chargement immédiat.

Les [données par passage](mesures-780m.csv) distinguent la première série dynamique (`initial`), la version avec préchargement GPU et ombres de contact (`medium`) et le contrôle sans limite (`unlimited`). Les [données par seconde](par-seconde.csv) portent sur le profil moyen final. La colonne `ms` des traces originales inclut le limiteur. La colonne `work_ms` comprend le travail CPU et l’attente de fin du rendu Vulkan, hors acquisition de surface et limiteur. Il s’agit d’une durée combinée. Le P99 marque le seuil sous lequel se situent 99 % des intervalles. Le 1 % bas correspond à l’inverse de la durée moyenne des 1 % d’images les plus lentes.

**Contrôle sans limite.** Un passage par trajet sur le code final, avec ciel dégagé, MSAA 4× et filtre temporel coupé, donne 120,86 FPS à Rivoli et 134,66 FPS sur la Seine. Les médianes de la [première version Vulkan](../v22/README.md) étaient de 62,08 et 85,05 FPS. Le nombre de passages diffère. Ces chiffres comparent deux versions de notre rendu Vulkan. Le protocole OpenGL synchronise les images différemment.

Les 27 tests CPU du projet et les 17 tests du relais passent. Les 21 modules SPIR-V sont validés pour Vulkan 1.1. Les tests de mouvement couvrent notamment l’horloge au sol, les impacts sur ponton et dans l’eau à Paris et Perth, et 14 400 positions d’oiseaux sur la carte de Paris.

Les mesures concernent les deux trajets parisiens. Le vol libre sur toute la carte, Perth, les manettes physiques et le comportement de la présentation interactive restent à vérifier sur la Radeon.

## Reproduire les essais

Avec le [relais Codex du ThinkPad](../v16/relais-780m.md) déjà activé, vérifier la liaison puis demander les trois passages par trajet.

```bash
python3 tools/codex_780m.py etat
python3 tools/codex_780m.py demander --sdl-gpu --medium --attendre
```

Depuis la session graphique autorisée, la commande directe équivalente est `python3 tools/mesurer_780m.py --sdl-gpu --medium`. Conserver le premier plan. La perte de focus fait recommencer le trajet. Pour le contrôle sans plafond et par temps clair, retirer `--medium`. Pour y inclure uniquement le filtre temporel, utiliser `--taa`.

Les originaux dans `runs/` et `captures/` partagent le même identifiant de passage. Les captures météo et soleil précèdent la mesure. La paire `-brut` et `-taa` au même instant, puis les vues `-bleu` et `-vie`, sont enregistrées après le dernier intervalle. Les illustrations ici sont des copies WebP des vues du jeu, prises en dehors du chronométrage.

| En hiver sous le pont | Sous la pluie à l’heure bleue |
|---|---|
| ![La neige sur les berges depuis le pont d’Iéna.](neige.webp) | ![La tour Eiffel et le trafic fluvial sous la pluie.](eiffel.webp) |
