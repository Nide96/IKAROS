# Paris à Noël et Sacré-Cœur

**IKAROS 0.17.1-dev · 20 décembre 2026** · [Accueil](../../README.md) · [Conduite et météo](../v24/README.md) · [Crédits](../../assets/paris/NOTICE.txt)

![Le Sacré-Cœur au-dessus des sapins, à l’heure bleue sous Vulkan](montmartre.webp)

Depuis la racine du jeu, lance le départ 15 pour essayer le nouveau parvis. Pousse la manette pour remonter entre les deux sapins, puis longe la façade pour passer sous le portique. Les portes au fond sont fermées. Le campanile se trouve derrière le grand dôme, côté nord.

```sh
./jouer.sh --vulkan --noel --paris 15
```

Le profil Noël active la qualité moyenne adaptative, le filtre temporel, la circulation, la neige et l’heure bleue. **F6** coupe ou rétablit les décorations, le supplément de lumière dans les fenêtres et l’éclairage de fête des monuments. **F5** change la météo, **L** change l’heure et **F9** affiche les performances. Pour observer les arcades en vol automatique, lance `./jouer.sh --vulkan --noel --rivoli`. La modélisation corrigée est commune à OpenGL et Vulkan. Les nouvelles illuminations utilisent le profil dynamique Vulkan.

## Les rues et les places

![Guirlandes suspendues et fenêtres éclairées à proximité de l’Opéra Garnier](illuminations.webp)

Le générateur associe des lampadaires espacés de 10 à 30 m. Il évite les traversées entre câbles, sonde le dégagement par rapport au terrain et aux obstacles, puis conserve une étoile seule lorsque les conditions de passage du câble ne sont pas réunies. Les 104 guirlandes précédentes restent en place. Le nouvel inventaire contient 3 690 guirlandes et 10 552 étoiles sur des mâts individuels, y compris les ancrages de bordure. Le jeu place aussi 24 sapins de 8 à 13 m avec des cadeaux et des lumières animées. Ces éléments décoratifs n’arrêtent pas le drone.

Sur le disque de vol, 17 779 des 27 838 lampadaires portent une nouvelle installation. Sur 793 carrés de 256 m contenant au moins un lampadaire, 784 en accueillent une. Le chiffre décrit la répartition des ancrages, sans garantir une guirlande à chaque coin de rue. [Voir le décompte à trois échelles](secteurs.csv).

![Positions des nouvelles guirlandes, étoiles et sapins dans le disque de vol](illuminations.svg)

Les positions des mâts proviennent de l’inventaire d’éclairage public de la Ville de Paris complété sur les quais. L’installation est fictive. Les couleurs varient par secteur. Un index de 128 m limite le travail du fil de calcul aux environs du drone. Vulkan réutilise quatre modèles de décor. Le processeur envoie deux vecteurs de quatre nombres par exemplaire. Les fenêtres des étages classiques reçoivent des lumières chaudes à l’heure bleue. Le calcul utilise les contours des baies et atténue les points lumineux à distance. Les sapins éclairent la neige au sol, avec la même grille locale que les lampadaires.

![Le sapin et la colonne de Juillet à Bastille](bastille.webp)

## Le Sacré-Cœur

Le périmètre du relevé couvre 3 780 cellules de 1 m communes aux deux versions. L’écart absolu moyen entre les hauteurs du modèle et la somme des modèles numériques de terrain et de hauteur du LiDAR HD IGN passe de 1,882 à 1,544 m. La médiane passe de 1,060 à 0,715 m. Les 32 autres monuments conservent leurs données. [Relevé comparatif](calage.csv).

Cette mesure porte sur le profil supérieur du bâtiment. Les mêmes hauteurs ont servi au calage. Les arcades, portes, niches et motifs ont été interprétés à partir des vues de la basilique. Les sculptures restent stylisées. Le sommet du clocher retrouve son chemin de ronde, son cône et son lanternon. Le perron a été remonté de 50 cm. Le trajet des passants a été décalé de 85 cm pour éviter la marche basse et son altitude a été recalculée.

![Avant et après à caméra fixe, OpenGL sur CPU](sacre-coeur.webp)

Les captures de ce comparatif utilisent le rendu de contrôle OpenGL sur CPU, avec les [mêmes caméras](cameras.txt). Les vues enneigées de cette page sont issues du jeu sous Vulkan sur la Radeon 780M.

- [Basilique du Sacré-Cœur, l’entrée et sa façade](https://www.sacre-coeur-montmartre.com/decouvrir/patrimoine-et-art-sacre/lentree-et-sa-facade/)
- [Basilique du Sacré-Cœur, le campanile et la Savoyarde](https://www.sacre-coeur-montmartre.com/decouvrir/patrimoine-et-art-sacre/la-savoyarde/)
- [Architecture adaptée de Codriver, données IGN et Ville de Paris](../../assets/paris/NOTICE.txt)

## Contrôles sur la Radeon 780M

Wayland, Vulkan RADV PHOENIX, 1 920 × 1 200, profil moyen adaptatif, MSAA 4× et anticrénelage temporel. Un passage complet par scène sur la dernière version testée.

| Scène | Images | FPS moyens | 1 % bas | P99 | Intervalle maximal | Intervalles > 20,83 ms |
|---|---:|---:|---:|---:|---:|---:|
| Rivoli · jour | 1800 | 59,99 | 59,83 | 16,69 ms | 16,82 ms | 0 |
| Seine · jour | 1800 | 59,99 | 59,48 | 16,68 ms | 18,78 ms | 0 |
| Montmartre · neige | 240 | 60,00 | 59,95 | 16,67 ms | 16,68 ms | 0 |
| Bastille · neige | 240 | 60,00 | 59,88 | 16,67 ms | 16,72 ms | 0 |
| Opéra · neige | 240 | 59,99 | 59,89 | 16,67 ms | 16,70 ms | 0 |

Les parcours habituels durent 30 s chacun en lumière de jour avec météo variable. Trois mouvements de caméra de 4 s chacun complètent le second parcours avec la neige et les illuminations à l’heure bleue. Leurs mesures sont séparées des deux trajets de référence. Le chronométrage inclut le limiteur à 60 FPS. Les images fixes sont enregistrées hors chronométrage. Les temps de travail intègrent le calcul CPU et l’attente de fin du rendu. Ils ne constituent pas une mesure isolée du GPU.

[Mesures par scène](mesures-780m.csv) · [Intervalles des trois vols de Noël](neige.csv)

## Reproduire les contrôles

Le jeu utilise l’[inventaire fourni](../../assets/paris/hiver.ikx). Pour vérifier la génération sans remplacer les fichiers du jeu, depuis la racine de la copie de travail sous Linux avec les dépendances du projet, GLM et zlib installés, exécuter les commandes suivantes.

```sh
cmake --build build --parallel 4 --target all ikaros_gpu
ctest --test-dir build --output-on-failure
c++ -std=c++20 -O3 -Isrc tools/paris_illuminations.cpp -lz -o build/illuminations
build/illuminations build/hiver.ikx
cmp build/hiver.ikx assets/paris/hiver.ikx
```

Avec le cache des données IGN de Paris, NumPy et SciPy, la commande `python3 tools/paris_illuminations_audit.py` reproduit le tableau des secteurs et la carte. Pour les mesures matérielles, voir le [relais du ThinkPad](../v16/relais-780m.md). Le profil `--sdl-gpu --medium` ajoute les contrôles à l’heure bleue dans `runs/noel-sdlgpu-paris-*.csv`. Chaque fichier porte le même identifiant que son rapport de la Seine.
