# IKAROS 0.23 · Lumière, eau et panorama

Dans le lanceur, choisis **Vulkan**, puis **Image → Qualité**. Pour observer une façade, passe en vol libre. La caméra Cinéma reste utilisable avec tous les niveaux de qualité.

| Qualité | Usage | Scène et reflet | Ombres proches |
| --- | --- | --- | --- |
| Éco | Charge réduite | Sans MSAA, animations réduites | Profil léger |
| Équilibré | Valeur par défaut, adaptée au FPV | 100 % au départ, 90 % sous pression, 70 % pendant certaines rotations rapides à Paris | 1 536 × 1 536 |
| Standard | Rendu habituel | 100 % | 1 536 × 1 536 |
| Extrême 110 % | Éclairage cinématique à moindre coût | 2 112 × 1 320 sur l’écran du ThinkPad | 3 072 × 3 072 |
| Extrême 125 % | Plus de finesse sur les arêtes | 2 400 × 1 500 sur le même écran | 3 072 × 3 072 |
| Extrême 150 % | Finesse maximale | 2 880 × 1 800 sur le même écran | 3 072 × 3 072 |

Les pourcentages s’appliquent à chaque dimension du rendu. Pour un affichage en 1 920 × 1 200, le 110 % ajoute 21 % de pixels par surface complète, le 125 % en ajoute 56,25 % et le 150 % en ajoute 125 %. Passer de 125 % à 110 % réduit le nombre de pixels de 22,56 %. Le coût total dépend aussi de la géométrie et des autres passes. L’éclairage indirect, les rayons de lumière, les ombres et le traitement des matériaux sont identiques. La définition de la scène et du reflet reste fixe pendant les figures. Le moteur écarte la partie du reflet hors vue. La réduction à la taille de l’écran précède les instruments. La simulation reste à 480 Hz.

Les valeurs enregistrées 0, 1 et 2 conservent leur place. L’ancien Moyen du lanceur devient Équilibré et perd son limiteur. Standard conserve son fonctionnement. Pour préserver les choix existants, la valeur 3 reste associée à 150 %, la valeur 4 à 125 % et la valeur 5 sélectionne 110 %. L’ordre affiché reste croissant. En ligne de commande Vulkan, utiliser `--extreme-110`, `--extreme-125` ou `--extreme-150`. Les raccourcis `--cinematic` et `--extreme` sélectionnent toujours 150 %.

Par défaut, Équilibré et Extrême laissent le moteur calculer autant d’images que possible. Dans [Image → FPS max](../v74/README.md), **Sans limite**, **60 i/s** et **120 i/s** s’appliquent séparément du choix de qualité. Le matériel, le pilote et le mode de présentation peuvent toujours limiter le débit. Les plages de 50 à 65 et 25 à 40 images par seconde restent des repères pour comparer deux charges. La commande historique `--medium` et les anciens trajets de référence conservent leur régulation à 60 i/s.

## Mesures sur la Radeon 780M

En caméra FPV, **Extrême 110 %** est le premier choix à essayer pour conserver les effets cinématiques sur le ThinkPad. Sur les quatre séquences, la moyenne pondérée par la durée atteint 65,10 i/s contre 54,49 i/s à 125 %. Sur les 1 800 images FPV de chaque profil, aucune ne dépasse 20 ms à 110 %, contre 636 à 125 %. L’image la plus lente à 110 % prend 19,74 ms. Les caméras extérieures ont d’autres coûts.

| Vue FPV | 110 % | 125 % | P99 à 110 % | P99 à 125 % |
| --- | ---: | ---: | ---: | ---: |
| Paris, Seine | 61,87 i/s | 52,19 i/s | 18,45 ms | 22,22 ms |
| Paris, parvis du Sacré-Cœur | 61,23 i/s | 52,45 i/s | 17,73 ms | 20,60 ms |
| Perth, Elizabeth Quay | 76,72 i/s | 65,17 i/s | 15,97 ms | 17,73 ms |
| Val d’Or, chalet | 60,39 i/s | 49,22 i/s | 19,06 ms | 22,94 ms |

Ces moyennes proviennent d’un passage comparé par lieu le 24 décembre 2026 à 1 920 × 1 200 sous Vulkan et RADV, avec trafic, TAA et MSAA 4×. Les trois parcours principaux comptent chacun 540 images FPV par profil, dont un tonneau à l’heure bleue. Le parvis en compte 180 au soleil. Le test isole le rendu. Le débit en pilotage manuel peut varier.

Lors d’une série distincte à **125 % et 150 %**, la caméra Cinéma a donné respectivement 42,82 et 32,35 i/s sur la Seine, 74,10 et 56,92 i/s à Perth et 52,48 et 38,49 i/s au lac. Cette série précède une retouche de dix teintes du panorama et le renouvellement des fichiers de lumière locale à Rivoli et aux Halles. Les caméras chronométrées restaient à plus de 2,4 km de ces deux zones. Le premier essai historique plafonné à 30 i/s est exclu des résultats.

## Ce qu’on peut comparer

- Sur le parvis du Sacré-Cœur, regarde vers le sud au niveau des marches, puis monte d’une vingtaine de mètres pour dégager les arbres. La brume dépend de la distance, de l’altitude moyenne le long du rayon, de la météo et du soleil. Les modèles en fer de la tour Eiffel et en verre de Montparnasse restent visibles bien après 3 km. En air clair, la disparition progressive de l’horizon parisien commence à environ 5,19 km. La pluie réduit la visibilité.
- Place du Tertre, cherche la toile rouge au nord, les parasols et la rangée de tables du côté du Clairon des Chasseurs. Les ajouts suivent les murs mesurés. Les [vues du Tertre](../v63/reperes.md) et la [description de la place](https://parisjetaime.com/transport/place-du-tertre-p1989) guident les stores et le mobilier. Les textes, coloris et placements restent une interprétation. L’autre départ reproduit une vue depuis le parvis. La [vue du dôme de la basilique](https://www.paris.fr/pages/le-sacre-coeur-de-montmartre-qui-fete-ses-150-ans-n-a-pas-pris-une-ride-30567) correspond à une autre hauteur.
- À Rivoli, approche des joints et du pied des colonnes. En Extrême, le relief de la pierre et du bois se décale en fonction de l’angle de vue. Les ombres de contact calculées en profondeur, le filtrage des ombres animées et fixes et la diffusion des hautes lumières donnent davantage de volume. Ces opérations restent hors de l’historique temporel pour les effets de contact et de diffusion.
- Sous le pont d’Iéna, devant Elizabeth Quay et près du chalet, compare les reflets en lumière rasante et à l’heure bleue. La hauteur du contact provient du reflet non déformé. Extrême filtre plusieurs échantillons le long de la projection des vagues. L’eau conserve son mouvement propre.

Les effets calculés à l’écran dépendent du champ de vision. Une surface entièrement masquée ne contribue pas aux ombres de contact. Le traitement ne simule pas un éclairage global par lancer de rayons.

## Les 200 points de contrôle de Paris

Le [registre](../../tools/paris-200.csv) distingue les 100 lieux de l’audit et 100 repères complémentaires tirés de l’extrait Geofabrik du 23 décembre 2026, © [les contributeurs d’OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Chaque ligne donne un site, un rayon et un détail à examiner en vol. Le test vérifie la présence de données et la couverture de la grille fine pour les 200 zones. Une vérification photographique de chaque détail reste distincte de ce contrôle.

La grille de fond mesure 32 m et descend à 8 m dans 3 362 cellules, avec raccord sur les bords. La hauteur des toits n’entre plus dans l’interpolation du sol. Lors des mesures de phase 7, les volumes séparés utilisaient 51 846 emprises de la [série de toitures IGN](../v63/toitures.md). Parmi elles, 3 321 bénéficiaient d’une simplification plus fine près des repères. Les 6 960 faîtages du fond sont des approximations réservées aux emprises allongées. Les teintes et les rythmes de fenêtres du fond sont procéduraux. Le moteur utilise toujours les bâtiments détaillés de près. Les maillages de fond restent exclus des collisions et des ombres locales.

Depuis la [phase 10](../v73/README.md), les silhouettes caractéristiques de cinq emprises à Montmartre remplacent leurs toits génériques. La génération actuelle utilise aussi la teinte des façades et des orthophotographies.

### Reproduire les données hors ligne

Les commandes suivantes demandent les données de travail conservées après le [calcul des toitures](../../tools/paris_toits/README.md) et son environnement Python. Un clone seul suffit pour lire les deux archives livrées. Le dossier de sortie ci-dessous reste séparé des cartes installées.

```sh
mkdir -p .work/panorama
cmake --build build --target ikaros_panorama
build/ikaros_panorama tools/paris-200.csv .work/panorama/horizon.ikv .work/panorama/controle.csv .work/panorama/sol.dm
python3 tools/paris_toits/panorama.py .work/panorama/sol.dm .work/panorama/ilots.ikv
cmp .work/panorama/horizon.ikv assets/paris/horizon.ikv
cmp .work/panorama/ilots.ikv assets/paris/ilots.ikv
```

## Comparer les profils sur le ThinkPad

Le [relais local](../v16/relais-780m.md) vérifie la carte sélectionnée par le jeu, sous Vulkan et RADV, au démarrage puis à la fin de chaque carte. La fenêtre doit rester au premier plan. Si un test est déjà transmis, reprendre sa lecture avec son identifiant.

```sh
python3 tools/codex_780m.py etat
python3 tools/codex_780m.py demander --attendre --passes 1 --sdl-gpu --profils --extremes-110
python3 tools/galerie_profils.py IDENTIFIANT
```

Le protocole `profils-5` alterne 110 % et 125 % dans un seul processus par carte. Dans une demande distincte, remplacer `--extremes-110` par `--extremes` pour 125 % et 150 % (`profils-4`) ou retirer cette option pour Équilibré et 150 % (`profils-3`). La galerie peut réunir les trois séries en conservant les mesures de chaque passage séparées.

```sh
python3 tools/galerie_profils.py ID_110_125 --reference ID_125_150 --reference ID_EQUILIBRE_150 --controle .work/panorama/controle.csv
```

L’option facultative `--controle` ajoute au registre la couverture de chaque rayon et les niveaux relevés dans le repère vertical du jeu. Le maximum peut appartenir à un bâtiment voisin. Il ne donne pas directement la hauteur du monument.

Chaque profil parcourt les mêmes 180 poses par séquence, dans les deux sens d’alternance entre profils. Les poses échantillonnent trois secondes simulées. La durée réelle est libre. Les quatre caméras passent par trois éclairages ou météos sur chaque carte. Le passage supplémentaire de Montmartre utilise la caméra FPV. Les entrées du pilote et le calcul physique sont exclus de ce comparatif de rendu.

Ces trois protocoles exigent une présentation immédiate acceptée, zéro nanoseconde demandée au limiteur, MSAA 4×, TAA, trafic et dimensions cohérentes sur chaque image. La moyenne est le nombre d’images divisé par la durée réelle, attente de présentation et fin du rendu incluses. Le P99 est le 99ᵉ centile des durées. Le fichier `-charge.csv` indique, si disponible, le temps occupé par le moteur graphique du processus, lu via les [compteurs DRM](https://docs.kernel.org/gpu/drm-usage-stats.html). Le calcul exclut les compteurs ambigus. Cette durée ne renseigne ni sur la fréquence maximale ni sur la saturation de chaque unité de calcul.

Les 51 captures originales de chaque comparaison sont prises hors chronométrage. La sonde `-eau.csv` garde la caméra fixe, avance le temps à pas égal et relève les variations de luminance dans une bande basse de l’image, avec les mouvements de l’eau et du décor. Elle ne permet pas à elle seule de conclure à l’absence de scintillement. Les résultats historiques `profils-1` avec limiteur et `profils-2` à 125 % restent relisibles séparément.

