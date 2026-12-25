# IKAROS 0.23 · Phase 11 · Démarrage

Le lanceur Linux indique la destination, le profil et l’étape en cours jusqu’à la première image. Sur ce ThinkPad, **la première image à Rivoli arrive 934 ms plus tôt lorsque Mesa a déjà préparé les shaders**.

## Mesures du 25 décembre 2026

| Départ | Cache Mesa | Avant | Phase 11 | Temps gagné |
| --- | --- | ---: | ---: | ---: |
| Paris · Rivoli | Vide | 2 732 ms | 1 644 ms | 39,8 % |
| Paris · Rivoli | Réutilisé | 1 593 ms | 660 ms | 58,6 % |
| Perth · Elizabeth Quay | Vide | 1 994 ms | 1 178 ms | 40,9 % |
| Perth · Elizabeth Quay | Réutilisé | 1 236 ms | 594 ms | 51,9 % |
| Lac · Val d’Or | Vide | 601 ms | 313 ms | 47,9 % |
| Lac · Val d’Or | Réutilisé | 470 ms | 272 ms | 42,0 % |

Un processus neuf par case, un passage par condition. Les gains sont calculés avant arrondi. Le chronomètre part juste avant l’initialisation SDL et s’arrête quand le GPU a terminé la première image. Il inclut la création du périphérique, la préparation des ressources, le quartier de départ et le rendu. Le lanceur, le son, les périphériques d’entrée et la présentation physique à l’écran sont hors mesure.

Les deux versions suivent les mêmes poses FPV en Acro à 480 Hz. La référence a été instrumentée sur une copie de la version précédente. La nouvelle mesure utilise le [test intégré](../../src/gpu/startup_benchmark.hpp) dans le jeu compilé en Release. Les deux utilisent la Radeon 780M Graphics sous Wayland et RADV, hors écran, en Extrême 110 % sans limiteur. Image de sortie de 1 920 × 1 200, scène et reflets de 2 112 × 1 320, ombres de 3 072, MSAA 4×, TAA, éclairage local et animation du monde actifs.

### Ce que coûte la première image

À Rivoli avec le cache rempli, après la préparation de la scène, le premier passage de rendu prenait 643,8 ms. Le nouveau parcours consacre 147,6 ms au quartier et 96,2 ms au rendu, soit **243,9 ms ensemble**. Ce temps est déjà inclus dans les 659,7 ms du démarrage. Sur les 63 images suivantes, la médiane passe de 18,57 à 18,43 ms et le maximum de 38,23 à 27,45 ms. À Perth et au lac, les médianes de ces 63 images restent à moins de 0,13 ms des valeurs précédentes. Ce court contrôle ne mesure pas les performances sur un vol prolongé.

Les créations de pipelines Vulkan et les travaux CPU se chevauchent. Leurs durées ne s’additionnent donc pas. Sur cette série, les 26 créations à Paris ont pris au total 1 214 ms à froid puis 2,32 ms à chaud. Le cache de Mesa reste suffisant pour les lancements suivants. Les deux villes ont encore un coût important à froid.

## Trois changements

- **Préparation des décors.** [Les lectures et l’index de collisions](../../src/perth.hpp) avancent en parallèle. L’ordre des contacts est préservé. Sur quatre mesures CPU par version, la médiane de cette étape descend de 478 à 167 ms pour Paris et de 804 à 333 ms pour Perth. La compilation des programmes graphiques se déroule en même temps que [les travaux CPU](../../src/gpu/renderer.hpp) sur les maillages, les matériaux et la végétation. Au lac, le relief, les textures et le ciel peuvent avancer séparément.
- **Premier quartier parisien.** Jusqu’à six [décodeurs temporaires](../../src/gpu/city.hpp) préparent les blocs visibles autour du vrai point de départ. Le moteur conserve la sélection et l’ordre de dessin. Les transferts restent sur le fil de rendu. Deux décodeurs assurent ensuite le suivi en vol comme auparavant. Les tests comparent les données produites pour 504 blocs à Rivoli.
- **Passage du lanceur au vol.** Les [étapes du jeu](../../src/startup_progress.hpp) alimentent la [barre de progression](../../src/menu/startup.hpp). Le pourcentage indique la progression dans les étapes et ne prédit pas le temps restant. Le panneau se ferme au premier envoi réussi d’une image. En mode Auto, un échec au démarrage de Vulkan permet la reprise sous OpenGL avec un canal distinct. Le vol ne redémarre jamais après confirmation de l’image. Une ancienne version du moteur peut toujours démarrer sans ce canal.

## De jouer.sh au lanceur

Sur un lancement interactif depuis les sources, [jouer.sh](../../jouer.sh) ouvre une [petite fenêtre de préparation](../../src/menu/prepare.cpp). Quand Ninja a du travail, elle affiche le nombre de tâches achevées sur le total annoncé. Elle cède la place au menu à sa première présentation. Au tout premier lancement, le script doit d’abord construire l’afficheur. Les outils en ligne de commande et les mesures n’attendent pas cette fenêtre. `IKAROS_NO_SPLASH=1 ./jouer.sh` permet de la désactiver.

Le répertoire de compilation conserve les programmes SPIR-V déjà compilés. [Les dépendances](../../CMakeLists.txt) distinguent les données de carte, les matériaux et les sources de shader. Seuls les trois programmes de fragments qui incluent les matériaux générés en dépendent. Pendant la mise à jour des guichets du Louvre et le changement de météo par défaut, les empreintes et dates de modification des 42 fichiers SPIR-V sont restées identiques. Les données de la carte et les volumes de lumière associés ont bien été mis à jour.

Ce contrôle est distinct du cache Mesa de pipelines mesuré plus haut. Une modification du pilote, des shaders ou de leurs paramètres peut encore entraîner du travail au prochain lancement. Les mesures du tableau précèdent les reprises des ponts, de l’avenue et du Louvre.

## Contrôles et reproduction

La validation compare neuf vues à 0, 1 et 38 secondes de simulation. Six images sont identiques pixel par pixel. Sur 20 736 000 pixels, 22 présentent un écart maximal de 1 sur 255. Les 42 fichiers SPIR-V sont inchangés. Les champs lumineux recalculés pour Paris et Perth conservent les mêmes valeurs. Seule leur signature de version change.

Les 100 contrôles CTest et les 144 tests Python ont réussi. Un essai fonctionnel complémentaire sur la 780M a contrôlé la transition du lanceur sous Vulkan et OpenGL dans un écran Wayland virtuel de 1 280 × 800. Les exécutables d’essai quittent le vol après la première image confirmée.

Avec le [relais Codex](../v16/relais-780m.md) du ThinkPad déjà confirmé, une seule demande suffit.

```sh
python3 tools/codex_780m.py demander --sdl-gpu --demarrage --passes 1 --attendre
```

Le [contrôle](../../tools/mesurer_demarrage.py) crée un répertoire Mesa vide par carte puis le réutilise pour le second processus. Le cache du joueur et le cache de fichiers du système restent intacts. « À froid » désigne donc ici le cache des shaders, sans redémarrage du système. Les statistiques de Mesa couvrent chaque processus entier, y compris les captures effectuées après les 64 images à chaud. Le lecteur vérifie l’identité au démarrage et dans le rapport, les résolutions, les 64 horodatages et les empreintes des fichiers. Pour relire une demande, utiliser `python3 tools/codex_780m.py attendre IDENTIFIANT`.
