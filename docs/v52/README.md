# IKAROS 0.21 · Phase 9 · Stabilité en vol

Cette phase vise **Paris, Perth et le Val d’Or dans le moteur SDL GPU / Vulkan**. Pour retrouver les vols de référence, choisir le profil Moyen. À Paris, regarder à droite de la chaussée à 15 s dans la démo de Rivoli. Au lac, longer le chalet du ponton nord. À Perth, observer les arbres et les baies vitrées au passage en vue de rue à 26 s.

## Seine · caméra cinéma sur la Radeon 780M

Vol scripté de 5 s à 1 920 × 1 200, profil Moyen limité à 60 i/s, TAA actif. Le passage en caméra cinéma est chronométré à part du vol principal de 30 s.

| Version | Moyenne (i/s) | Pire intervalle (ms) | Images > 20,83 ms sur 300 | Travail médian (ms) | Reflet, min. |
|---|---:|---:|---:|---:|---:|
| Phase 8 | 58,19 | 27,09 | 11 | 16,33 | 90 % |
| Essai à un échantillon | 59,31 | 19,65 | 0 | 15,67 | 100 % |
| Dalles de 128 m, MSAA 4× | 59,12 | 24,04 | 3 | 12,68 | 90 % |
| Berges affinées à 8 m, MSAA 4× | 59,99 | 16,72 | 0 | 11,69 | 100 % |

Les 16 premières images du plan passent de 27,09 à 16,69 ms au maximum. Les [300 intervalles relevés](seine.csv) montrent aussi ce qui change plus tard, quand une rive entre dans le champ.

![Intervalles entre les images sur la Seine et zone du reflet avec les deux découpages des berges](seine.png)

Sur les 48 poses du début du plan rejouées en alternance à résolution constante, la zone médiane de rendu du reflet passe de 1 073 à 208 lignes. Le travail médian de la trame complète passe de **18,73 à 11,38 ms**, soit une baisse de 39,2 %. Les deux captures de comparaison de la dernière pose sont identiques dans les trois canaux de couleur. Ce contrôle visuel porte sur un seul cadrage.

## Vols sur les trois cartes

Le [relais Codex](../v16/relais-780m.md) a vérifié le périphérique Vulkan au démarrage puis à la fin de chaque trajet. Les quatre rapports identifient la **Radeon 780M Graphics (RADV PHOENIX)**, sous Wayland et RADV. Les vols principaux utilisent le profil Moyen à 1 920 × 1 200, TAA actif, MSAA 4× pour les deux vues, météo variable et plafond à 60 i/s.

| Trajet | Images | Moyenne (i/s) | 1 % bas (i/s) | Max (ms) | Travail médian, phase 8 → 9 (ms) | Scène / reflet, min. | Images > 20,83 ms |
|---|---:|---:|---:|---:|---:|---:|---:|
| Paris · Rivoli | 1 800 | 59,99 | 59,84 | 16,81 | 12,56 → 12,21 | 100 % / 100 % | 0 |
| Paris · Seine | 1 800 | 59,99 | 59,86 | 16,75 | 11,96 → 11,97 | 100 % / 100 % | 0 |
| Perth | 1 800 | 59,99 | 59,93 | 16,75 | 11,46 → 11,41 | 100 % / 100 % | 0 |
| Val d’Or | 1 800 | 59,99 | 59,83 | 16,89 | 11,51 → 11,57 | 100 % / 100 % | 0 |

### Stabilité du décor

Les [relevés en mouvement](stabilite.csv) comparent les deux réglages du filtre sur la version retenue. La ligne des arcades est un sous-ensemble de la vue de Rivoli. Chaque série comprend 40 triplets d’images. Les moyennes pondèrent chaque triplet par le nombre de points encore visibles.

| Zone | Déplacement moyen (px/image) | Écart moyen avant → après | Fortes variations avant → après | Variation relative de leur fréquence | Variation du contraste local |
|---|---:|---:|---:|---:|---:|
| Paris · Rivoli | 12,79 | 2,62 → 2,38 | 1,84 % → 0,97 % | -47,1 % | -5,6 % |
| ↳ Arcades | 14,51 | 3,09 → 2,76 | 2,52 % → 1,24 % | -50,7 % | -6,4 % |
| Paris · Seine | 2,17 | 3,63 → 2,98 | 3,29 % → 1,11 % | -66,3 % | -10,4 % |
| Perth | 13,83 | 2,05 → 1,84 | 1,48 % → 0,69 % | -53,3 % | -8,2 % |
| Val d’Or | 1,51 | 2,94 → 2,57 | 1,30 % → 0,41 % | -68,5 % | -7,8 % |

Sur la zone des arcades de Rivoli, 707 878 observations sont retenues dans chaque passe. La fréquence des fortes variations baisse de 50,7 % et le contraste local moyen diminue de 6,4 %. Les lignes fines apparaissent donc plus douces. Ces pourcentages se rapportent aux points suivis sur 0,7 s.

À l’arrêt à 15 s, le temps de simulation continue d’avancer après huit images de chauffe. Sur les huit captures suivantes, les [28 comparaisons de zones](angles.csv) donnent un écart maximal nul entre deux captures successives dans les trois canaux de couleur de la corniche, des balcons, de l’angle et des arcades.

### Calcul en parallèle et géométrie

Les compteurs de géométrie et de préparation concernent toute la session de la carte, contrôles et chauffe compris. Une page rechargée ne compte qu’une fois pour le contrôle des surfaces. Les deux itinéraires de Paris partagent des blocs. Leurs compteurs de doublons ne s’additionnent pas. Les nombres de pages transférées ci-dessous concernent uniquement les 30 s chronométrées.

| Trajet | Triangles examinés | Doublons retirés | Superpositions conservées | Pages anticipées / directes | Images avec deux pages en préparation |
|---|---:|---:|---:|---:|---:|
| Paris · Rivoli | 6 796 143 | 7 208 | 3 297 | 155 / 0 | 204 |
| Paris · Seine | 9 940 965 | 7 208 | 3 297 | 192 / 0 | 616 |
| Perth | 3 284 414 | 288 | 50 | 279 / 0 | 511 |
| Val d’Or | 550 294 | 0 | 0 | 0 / 0 | — |

Au lac, 345 prévisions ont été demandées et les listes ont été réutilisées 6 754 fois pour les vues directes et réfléchies. Ces compteurs attestent du travail préparé. Ils ne mesurent ni le taux d’utilisation des cœurs du processeur ni un gain de temps propre au parallélisme.

### Points à surveiller

- **Seine.** Sur le vol principal de 30 s, l’image 993 demande 16,68 ms de travail et arrive en 16,75 ms. Le temps de travail médian varie de 0,01 ms par rapport à la phase 8. Le gain mesurable concerne le plan cinéma chronométré à part.
- **Perth.** À 26,003 s, la première image en vue de rue prend 16,67 ms avec les huit dalles réutilisées. Le maximum sur 60 images à partir de cette transition vaut 16,68 ms.
- **Val d’Or.** Sur les 16 séquences de contrôle des caméras, seule la caméra cinéma du lac réduit la résolution du reflet. Elle le calcule à 90 % sur 190 des 300 images, avec la scène à 100 %. Moyenne de 59,58 i/s et maximum de 19,03 ms. La vue FPV reste à 59,99 i/s avec un reflet à pleine résolution.
- **Ensemble.** Aucun des 7 200 intervalles des vols principaux ni des 4 800 intervalles des contrôles de caméra ne dépasse 20,83 ms sur la dernière version. Les essais comparatifs qui forcent l’ancien calcul des reflets sont comptés séparément.

## Ce qui change

1. **Détails en mouvement.** Le [filtre temporel](../../src/gpu/temporal.frag) distingue une ligne fine d’un bord de façade en comparant la luminance de part et d’autre du pixel. En mouvement, il atténue le renforcement des contours sur ces lignes et tient compte de la profondeur et de la couleur de l’image précédente. Il conserve les traitements spécifiques de l’eau et des véhicules et rejette l’historique à chaque coupure.
2. **Surfaces superposées.** Le [contrôle des triangles](../../src/gpu/surfaces.hpp) compare les sommets, y compris les normales, la couleur, le matériau et les coordonnées de texture. Il accepte une permutation circulaire dans le même sens. Il retire les doubles exacts à l’intérieur d’un bloc urbain, d’une tranche de détail ou d’une portion du relief. Les faces de sens opposé ou de finitions différentes restent signalées et conservées. Les archives et les collisions gardent les [corrections de Rivoli](../v51/README.md). Ce contrôle ne détecte pas les triangles partiellement superposés ou presque coplanaires.
3. **Reflets.** Le [calcul de visibilité](../../src/gpu/reflection.hpp) écarte les zones sèches et les surfaces d’eau situées hors du champ de la caméra. Le [moteur](../../src/gpu/renderer.hpp) limite ensuite la géométrie et les pixels du reflet à une bande qui inclut la déformation des vagues et les filtres de texture. À Paris, les dalles de 128 m qui croisent la rive sont découpées en carrés de 8 m. Pour écarter un carré, les triangles au-dessus du fleuve doivent en couvrir toute la surface. À Perth, le moteur vérifie les paires de triangles du maillage du sol. Le lac utilise les limites des portions de relief. Les zones de carte inconnues restent susceptibles de contenir de l’eau. La scène et les reflets conservent le MSAA 4× sur la Radeon testée. La première cible de secours à 90 % est réservée dès le démarrage du profil Moyen. À 1 920 × 1 200, cela anticipe environ 66,4 Mio d’allocations utiles, hors alignement et gestion du pilote.
4. **Transitions de détail.** Pour [les arbres](../../src/gpu/trees.comp), deux silhouettes se partagent les échantillons de couverture dans une bande de ±9,5 % autour du seuil, ±5,5 % dans le reflet. Les [masques complémentaires](../../src/gpu/transition.glsl) ne dépendent pas de l’heure. Les ombres gardent une seule silhouette. Sur les monuments de Paris et les secteurs résidents de Perth, deux seuils distincts en approche et en éloignement évitent les bascules répétées à distance constante.
5. **Préparation sur CPU.** [Deux décodeurs](../../src/gpu/city.hpp) anticipent les quartiers selon la vitesse et les coupures prévues. Le fil de rendu conserve les appels graphiques et transfère au plus une page anticipée par image. Au lac, la carte réside en mémoire. Un [calcul en arrière-plan](../../src/gpu/terrain_prefetch.hpp) prépare les listes du relief pour la vue directe et le miroir jusqu’à 0,6 s et 18 m en avance. Une marge couvre les changements de trajectoire. Le test exact de visibilité reste appliqué et un virage hors marge rétablit la liste complète.

## Protocole de stabilité en vol

Le [test CPU](../../tests/gpu_stability.cpp) compare le décodage parallèle à une préparation séquentielle. Il contrôle aussi les niveaux de détail, les faces en conflit, le terrain visible avec et sans anticipation, un motif qui défile, une impulsion lumineuse connue et le rejet des points masqués.

Le [contrôle en vol](../../src/gpu/main.cpp) rejoue deux fois les mêmes 42 poses à 60 Hz après huit images de chauffe du filtre, avec météo claire. Les deux passes utilisent le même moteur de phase 9. Seule la correction adaptative du TAA change. Les lectures d’images sont hors chronométrage. La fenêtre couvre 0,7 s par parcours, dont une zone ciblée sur les arcades à Rivoli. Au lac, la caméra se déplace devant le chalet. À Perth, elle suit la rue après la transition à 26 s.

Le [calcul de stabilité](../../src/gpu/flight_stability.hpp) prend un point tous les quatre pixels sur les deux axes. À chaque image centrale, il projette ce point dans les deux images adjacentes, rejette les sauts de profondeur et conserve les déplacements de 0,25 à 32 pixels par image. Il écarte les codes de l’eau, du ciel et des véhicules suivis. La différence absolue entre la somme des deux luminances voisines et deux fois la luminance centrale estime la variation rapide. Le seuil des fortes variations vaut 16 sur une luminance de 0 à 255. Le gradient spatial moyen donne un repère de contraste local.

Le mouvement de la végétation, la profondeur quantifiée et l’interpolation peuvent aussi contribuer à cette mesure. Une baisse du contraste réduit elle-même le score. Les résultats décrivent les séquences échantillonnées et ne garantissent pas la disparition de tout scintillement pendant une figure rapide.

## Contrôle des reflets

La [référence de la phase 8](../v51/README.md) comporte 11 intervalles de plus de 20,83 ms sur les 300 images de la caméra cinéma de la Seine. Tous surviennent dans les 16 premières images. La plus lente atteint 27,09 ms, au moment où les reflets passent à 90 %. Ce rapprochement ne suffit pas à isoler le coût de l’allocation.

Un [premier essai](essai/cameras.csv) conserve les mêmes dimensions de texture avec un seul échantillon de couverture pour le reflet. La caméra cinéma atteint 59,31 i/s avec un maximum de 19,65 ms. Sur les 48 poses les plus coûteuses, le [test alterné](essai/miroir.csv) mesure un travail médian de 18,67 ms à quatre échantillons et de 16,35 ms à un échantillon. Les deux captures de fin de séquence montrent exactement les mêmes pixels RVB. Sur ce cadrage, le drone filme les toits du côté du Trocadéro. Une grande partie de la vue réfléchie était calculée hors champ.

La [deuxième version](intermediaire/cameras.csv) rétablit le MSAA 4× dans le reflet et limite le rendu aux dalles visibles. Les 16 premières images du plan restent sous 16,68 ms. Trois pics subsistent aux images 142, 165 et 196, en comptant depuis zéro. À la première bascule, le reflet passe de 213 à 888 lignes en une seule image. À la seconde, il passe de 199 à 765 lignes alors que le reflet est déjà à 90 %. La pire image atteint 24,04 ms. La caméra ne voit que la partie sèche de plusieurs dalles riveraines, alors que le calcul retient le fleuve sur toute leur surface.

La version retenue conserve quatre échantillons et affine le contour sur les berges, y compris les dalles incomplètes. Le contrôle CPU vérifie 129 823 rayons vers des emplacements potentiellement en eau, avec deux caméras et sept angles de roulis. Pour Paris, il recherche le triangle de terrain sous chaque point indépendamment de la grille de 8 m. Il vérifie la marge de déformation des vagues et la présence de chaque point dans la bande calculée. En rejouant les 300 positions de la caméra cinéma après dix images de chauffe, le calcul sur CPU reste entre 206 et 227 lignes sur les 1 200 de la texture.

La [comparaison isolée](miroir.csv) reprend 48 poses quatre fois dans l’ordre distance radiale, champ visible, champ visible, distance radiale. La qualité et les deux résolutions restent fixes, à 100 %. Les lignes mesurées comprennent la marge. Ces essais s’ajoutent aux [contrôles des caméras](cameras.csv) de 300 images par vue et aux [vols de 30 secondes](vols.csv). Seuls ces deux derniers protocoles laissent le profil Moyen s’adapter.

Les durées de travail comprennent le travail CPU et l’attente de fin du rendu, hors acquisition et attente délibérée pour limiter la cadence. Le maximum et le P99 décrivent l’intervalle complet entre les images. Il ne s’agit pas de mesures du temps GPU seul. Les réductions de durée ou de scintillement s’appliquent aux vols décrits ici, avec un seul passage par trajet et par version.

## Rejouer et contrôler

Pour retrouver la façade du signalement à 15 s, lancer la démo de Rivoli en profil Moyen.

```bash
./jouer.sh --vulkan --medium --rivoli
```

Pour rejouer les contrôles fonctionnels en local, depuis la racine du dépôt configuré et compilé avec la cible Vulkan disponible, utiliser les commandes suivantes.

```bash
cmake --build build --parallel 6 --target ikaros_gpu gpu_stability_test gpu_city_test alpine_scene_test
ctest --test-dir build --output-on-failure --parallel 4
python3 -B -m unittest discover -s tests -p 'test_*.py'
for shader in build/gpu/*.spv; do spirv-val --target-env vulkan1.1 "$shader" || exit 1; done
```

Les 55 contrôles CTest et 48 tests Python ont réussi. Les 34 modules SPIR-V ont été validés hors ligne. Ces vérifications fonctionnelles sur CPU sont indépendantes des mesures de cadence.

Les rapports de la dernière série portent les identifiants `735daae24d3494bb422de801` pour Rivoli et la Seine et `a5fcc855074e968bf3ef5c3c` pour Perth et le lac. Le [script d’analyse](../../tools/analyse_phase9.py) relit les deux bilans locaux du relais, vérifie la version commune, rapproche les durées des caméras et produit les quatre tableaux de résultats et les [empreintes des 17 traces](traces.csv). Il ne lance aucun nouveau vol.

```bash
python3 -B tools/analyse_phase9.py 735daae24d3494bb422de801 a5fcc855074e968bf3ef5c3c --out runs/phase9
```

Les fichiers bruts restent sur la machine de mesure. Pour une nouvelle série sur une autre installation, suivre le [protocole du relais](../v16/relais-780m.md), puis remplacer les deux identifiants par ceux des demandes terminées.
