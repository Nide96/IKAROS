# Noël rue de Rivoli

**IKAROS 0.17.1-dev · SDL3 GPU et Vulkan · 20 décembre 2026** · [Accueil](../../README.md) · [Données du benchmark](mesures-780m.csv) · [Crédits](../../CREDITS.md)

![Une navette dans la neige sous les guirlandes, avec les cyclistes et les passants côté Tuileries.](noel.webp)

## Prendre les commandes

Dans le dossier du jeu, avec les [dépendances](../../README.md), SDL 3.4 ou plus récent, Vulkan et `glslc`, lance la démo.

```bash
./jouer.sh --vulkan --noel --rivoli
```

Pour prendre les commandes au départ 17, appuie sur **Entrée**, **Croix** sur DualSense ou **A** sur Xbox. Pour piloter directement, utilise `./jouer.sh --vulkan --noel --paris 17`. Le profil moyen active la circulation et les décorations à Paris. L’option `--noel` choisit aussi la neige et l’heure bleue. Avec `--medium --rivoli`, la météo passe du soleil à la pluie puis à la neige sur une boucle de 30 secondes.

| Touche | Effet |
|---|---|
| F6 | Masquer ou rétablir les décorations sans interrompre la circulation |
| F5 | Alterner entre temps dégagé, pluie, neige et météo variable |
| L | Alterner entre soleil et heure bleue |
| T | Activer ou couper l’anticrénelage temporel |
| F9 | Afficher les FPS, le niveau de détail et le temps de calcul |
| P | Suspendre le vol et les déplacements dans la rue |

Les commandes de pilotage restent celles de la [version Vulkan précédente](../v23/README.md). Le [profil Moyen des trois cartes](../v27/README.md) ajoute le survol des rues de Perth après le panorama et un slalom au lac. Les parcours OpenGL restent inchangés.

## Ce qui change au niveau de la rue

| Les arcades au soleil | Les Tuileries sous la pluie |
|---|---|
| ![Fourgon, cyclistes et promeneurs devant les arcades.](jour.webp) | ![Éclairage des phares et guirlandes au crépuscule.](pluie.webp) |

- **8 789 véhicules en circulation** empruntent 821 circuits fermés, soit 480,6 km cumulés en comptant les portions communes. Le profil précédent simulait 1 268 voitures sur des segments droits. La nouvelle carte ajoute 4 565 véhicules stationnés, phares éteints. Les bateaux de la Seine gardent leurs propres trajets.
- **Rivoli** était exclue par un filtre de largeur de 5 m. La voie de 3 m à accès restreint accueille maintenant les taxis, fourgons et navettes de la simulation. Les 58 cyclistes suivent leur piste. 53 passants supplémentaires parcourent cinq promenades côté jardin. La version actuelle détecte aussi les contacts avec les passants et les cyclistes. Les véhicules en marche et à l’arrêt ont une enveloppe de collision adaptée à leur hauteur.
- **104 guirlandes** relient les lampadaires et les corniches, dont 16 traversées de Rivoli et trois des Champs-Élysées. Des étoiles et des couronnes s’illuminent aussi près de l’Opéra, d’Orsay et de Notre-Dame. Le décor est une création pour le jeu.
- **La neige** laisse apparaître deux bandes de bitume sous les roues. Ces traces suivent les circuits enregistrés, y compris dans les virages. Elles représentent le passage cumulé des véhicules et disparaissent au dégel.

## Quelles rues ont gagné du trafic ?

![Deux plans de Paris à la même échelle avec les milieux des tronçons proches d’un trajet, avant et après.](paris.svg)

Sur les 15 206 tronçons étudiés, **6 132** ont leur point médian à 5 m ou moins d’une trajectoire motorisée, contre **963** auparavant. Parmi les 7 716 tronçons de moins de 5 m de large, le nombre passe de 13 à 2 661.

Pour comparer les deux versions, on mesure la distance horizontale entre le milieu de chaque tronçon et le point de trajet le plus proche. Un milieu à 5 m ou moins compte une fois, même sur une voie à double sens. Le contrôle utilise les trajets échantillonnés et exclut le stationnement. Il indique la proximité d’une trajectoire, sans garantir qu’une voiture soit visible à chaque instant ou que deux voies parallèles soient distinguées. [Résultats à plusieurs distances](couverture.csv).

**Limites.** Au seuil de 5 m, 5 623 tronçons gagnent une trajectoire proche et 454 perdent celle de l’ancien profil. Des rues restent calmes, notamment les impasses, les voies sans retour compatible et celles dont le passage en 3D est trop étroit. Les fréquences, les lignes de navettes et le stationnement sont fictifs. Les véhicules se croisent selon un horaire prédéfini. Ils ne réagissent pas au drone et ne simulent ni les feux de circulation ni les bouchons.

## Répartition du travail

Le [générateur](../../tools/paris_traffic.py) lit la BD TOPO® © IGN déjà utilisée par la carte. Il respecte les sens de circulation, relie les intersections et ajuste le rayon des virages. Les tests de [dégagement](../../tools/paris_traffic_probe.cpp) confrontent les trajectoires au sol et aux obstacles de la carte. L’ordonnancement vérifie les conflits de gabarit à 16 Hz. Les positions et vitesses de passage sont précalculées, ce qui évite de chercher des itinéraires en plein vol.

Le CPU sélectionne les véhicules par cellules de 128 m autour de la caméra. Un fil de calcul prépare leurs positions et les animations pendant que le jeu traite la visibilité du décor. La physique à 480 Hz consulte les mêmes trajectoires autour du drone. Le changement de niveau de détail garde la même circulation.

Vulkan réutilise les modèles 3D et reçoit les positions des exemplaires visibles. Le rendu utilise le même instant pour les roues, les ombres, les phares et les reflets. Une grille de 8 m limite le calcul des lumières et des bandes de roulement aux pixels concernés. La sélection des arbres et l’animation des précipitations utilisent des shaders de calcul.

## Mesures sur la Radeon 780M

Trois passages de 30 secondes par parcours sous Wayland. Les six rapports identifient le périphérique Vulkan actif **AMD Radeon 780M Graphics (RADV PHOENIX)**, pilote RADV. Scène et reflets à 1 920 × 1 200, MSAA 4×, filtre temporel actif, synchronisation verticale désactivée.

| Parcours | FPS médians | 1 % bas | P99 | Pire intervalle | Images au-delà de 20,83 ms | Véhicules en mouvement à 150 m ou moins |
|---|---:|---:|---:|---:|---:|---:|
| Rue de Rivoli | 59,85 | 56,60 FPS | 16,92 ms | 19,93 ms | 0 sur 5 392 | 5 à 14 |
| Seine | 59,98 | 59,09 FPS | 16,68 ms | 19,83 ms | 0 sur 5 400 | 1 à 15 |

Les FPS, le 1 % bas et le P99 sont les médianes de trois passages. Les autres colonnes couvrent les trois vols réunis. Le comptage inclut les véhicules autour de la caméra, même ceux derrière un bâtiment ou dans une rue voisine.

Les vues de Noël à l’heure bleue sont capturées **après** le chronométrage. La mesure porte sur le profil moyen, en lumière de jour avec météo variable, dans les deux parcours automatiques. Elle ne couvre pas chaque rue ni toutes les combinaisons de météo et de lumière. Les intervalles incluent le limiteur à 60 FPS. La colonne `work_ms` des données brutes comprend le travail CPU et l’attente du rendu Vulkan, hors limiteur.

## Reproduire les contrôles

Les fichiers de jeu contiennent déjà [traffic.ikt](../../assets/paris/traffic.ikt). Pour reconstruire ou contrôler les circuits, il faut le cache IGN de [préparation de Paris](../../tools/paris_fetch.py), NumPy, SciPy, un compilateur C++20, GLM et zlib.

```bash
python3 tools/paris_traffic.py --output .work/controle-traffic.ikt
cmp assets/paris/traffic.ikt .work/controle-traffic.ikt
python3 tools/paris_traffic_audit.py
```

Les tests `gpu_traffic`, `gpu_cycles`, `gpu_promeneurs`, `gpu_festival`, `gpu_vans`, `gpu_lights` et `gpu_pilot` s’exécutent sur CPU. Le premier vérifie notamment les gabarits au cours des 128 phases du cycle de circulation de huit secondes.

Pour les mesures sur le ThinkPad, vérifier le [relais](../v16/relais-780m.md) et demander les trois passages sur chaque trajet.

```bash
python3 tools/codex_780m.py etat
python3 tools/codex_780m.py demander --sdl-gpu --medium --passes 3 --attendre
```

Sources géographiques © IGN, BD TOPO® et terrain, et © Ville de Paris pour les lampadaires. Les [crédits](../../CREDITS.md) et la [notice de Paris](../../assets/paris/NOTICE.txt) détaillent les autres sources, les transformations et les licences.
