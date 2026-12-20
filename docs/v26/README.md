# Les arbres de Paris en vol à basse altitude

**IKAROS 0.17.1-dev · 20 décembre 2026** · [Comparaison interactive](comparatif.html) · [Mesures](mesures-780m.csv) · [Crédits](../../assets/paris/NOTICE.txt)

| Avant | Après |
|---|---|
| ![Tuileries, anciennes couronnes](tuileries-avant.webp) | ![Tuileries, feuillage ajouré](tuileries.webp) |
| ![Tuileries, ancienne neige](tuileries-neige-avant.webp) | ![Tuileries, rameaux dénudés](tuileries-neige.webp) |
| ![Anciens alignements des Champs-Élysées](champs-avant.webp) | ![Nouveaux alignements des Champs-Élysées](champs.webp) |
| ![Montmartre avant la refonte](montmartre-avant.webp) | ![Montmartre après la refonte](montmartre.webp) |

Depuis la racine du jeu, `./jouer.sh --vulkan --medium --paris 17` démarre à Rivoli, au bord des Tuileries. Tourne vers le jardin et utilise **F5** pour changer de météo. Pour survoler Montmartre à l’heure bleue, lance `./jouer.sh --vulkan --noel --paris 15`.

## Ce qui change

Dans le rendu Vulkan de Paris, des branches en relief remplacent les six volumes fermés qui formaient chaque couronne. Les nouveaux [troncs](../../src/paris_arbres.hpp) présentent un pied évasé, des fourches à différentes hauteurs et une écorce dont le dessin suit le bois quand il bouge. Les extrémités des [rameaux](../../src/paris_rameaux.hpp) réagissent au vent. Par temps de neige, les feuilles s’effacent progressivement, les brindilles restent visibles et la neige passe entre les branches dénudées. Le changement de saison suit la météo du simulateur. Les 24 sapins de Noël conservent leurs guirlandes sur des branches aux extrémités irrégulières.

Le moteur génère trois textures au démarrage. Chacune sépare le bois des feuilles et repère la face supérieure des rameaux pour la neige. Quatre-vingts petits plans orientés dans l’espace portent ces motifs sur chaque arbre. Les deux niveaux de détail gardent les mêmes plans aux mêmes positions. Le raccourcissement du dessin à distance porte sur la géométrie du bois. Les reflets reprennent les mêmes couronnes. Les ombres solaires sont calculées au repos.

Le rendu OpenGL et les anciennes formes de collision du drone restent inchangés. Le contact avec le feuillage peut donc se produire dans une trouée visible, surtout en hiver. La branche de rendu de Perth n’utilise pas les nouveaux feuillus.

## Inventaire

Le fichier [essences.ike](../../assets/paris/essences.ike) complète les positions déjà présentes dans la carte. La correspondance repose sur les coordonnées projetées exactes. La hauteur et la position des 143 393 arbres restent celles du fichier IKS3. Les 108 897 correspondances avec l’inventaire municipal incluent 106 523 circonférences utilisables. Le rayon du tronc reste borné entre 48 % et 158 % du rayon de référence pour conserver des proportions plausibles.

Les noms latins Platanus, Aesculus et Tilia permettent d’affecter le bon modèle à 51 088 arbres. Parmi ces arbres, 33 888 changeaient de modèle lors du premier recalage. Les autres genres et les arbres ajoutés à partir des données de hauteur gardent une silhouette de substitution. Quand la table est absente, le jeu utilise les indices d’origine. Pour la reproduire avec le cache Paris Data du projet, lancer `python3 tools/paris_essences.py --output /tmp/essences.ike` puis `cmp /tmp/essences.ike assets/paris/essences.ike`.

## Vérification matérielle

Les captures proviennent du ThinkPad sous Wayland, avec la Radeon 780M identifiée par Vulkan et RADV PHOENIX. Profil moyen adaptatif, 1 920 × 1 200, MSAA 4×, filtre temporel et limiteur à 60 FPS. Le comparatif isole la refonte des feuillus. Les sapins décoratifs avaient déjà leurs nouvelles branches sur le vol de référence.

Les trajets de Rivoli et de la Seine durent 30 secondes chacun. Six travellings de 4 secondes complètent le second trajet. Les vues des Tuileries utilisent exactement le même trajet sous la neige et au soleil. Chaque vue a été mesurée une fois dans chaque version. Les captures sont prises séparément. Les intervalles entre images incluent l’attente du limiteur. Ils décrivent les vols testés et ne permettent pas d’estimer le débit maximal sans limiteur.

| Trajet | FPS avant | FPS après | 1 % bas après | Pire intervalle après | Intervalles > 20,83 ms après |
|---|---:|---:|---:|---:|---:|
| Rivoli | 59,99 | 59,99 | 59,78 | 16,99 ms | 0 |
| Seine | 59,99 | 59,99 | 59,39 | 18,97 ms | 0 |
| Tuileries sous la neige | 60,00 | 59,99 | 59,77 | 16,75 ms | 0 |
| Tuileries au soleil | 59,99 | 59,99 | 59,88 | 16,72 ms | 0 |
| Champs-Élysées | 60,00 | 60,00 | 59,97 | 16,68 ms | 0 |
| Montmartre | 59,99 | 59,99 | 59,97 | 16,68 ms | 0 |
| Bastille | 59,99 | 60,00 | 59,98 | 16,67 ms | 0 |
| Opéra | 59,99 | 59,99 | 59,89 | 16,70 ms | 0 |

Pour refaire le test avec le [relais du ThinkPad](../v16/relais-780m.md), utiliser `python3 tools/codex_780m.py demander --sdl-gpu --medium --passes 1 --attendre`. Les échantillons des trois vols consacrés aux arbres se trouvent dans `runs/arbres-sdlgpu-paris-*.csv`. Ils restent séparés des mesures de Noël et des deux parcours de référence.
