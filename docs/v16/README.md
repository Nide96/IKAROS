# IKAROS 0.14.0-dev · Rivoli et profils Acro

[Comparer Paris et Perth avant et après](comparatif.html) · [Examiner les routes et les reflets](voirie.html) · [Voir le vol au départ](paris-depart.png) · [Consulter le chrono](paris-bilan.png) · [Sources et licences](../../CREDITS.md)

![Secteur 2 à Rivoli, à 76 km/h devant les vitrines](paris-defi.png)

## Jouer

Depuis la racine du projet, avec les [dépendances de compilation](../../README.md) installées, lance `./jouer.sh --rivoli`. La préversion téléchargeable 0.13.0-rc.1 conserve ses anciens parcours.

Tu commences en stationnaire, caméra FPV, mode Sport et vent nul. Avance de 3 m pour déclencher le chrono dans l’anneau turquoise. Chaque porte dorée termine un secteur de 45 m. Monte légèrement, descends à la deuxième porte, puis remonte à la dernière. Le centre de chaque anneau est à 9,55 m, 7,85 m puis 9,75 m au-dessus de la Seine. Tu as 80 cm de marge autour du centre. Le guidage indique la correction à faire.

| Action | Clavier | DualSense | Xbox |
|---|---|---|---|
| Lancer le défi depuis la ligne Paris du menu | F4 | Carré | X |
| Alterner en vol entre le défi et le vol libre à Paris | F4 | L1 + Carré | LB + X |
| Reprendre le secteur après un échec | R | Carré | X |
| Repartir du début au bilan | Entrée | Croix | A |

Une reprise au deuxième ou au troisième secteur compte comme entraînement. Le record de session retient uniquement les trois secteurs enchaînés sans assistance. Le retour en vol libre se fait au site 17. Le vol complet de contrôle a pris **6,823 s**, avec des commandes simulées et les collisions actives. Les passages sont interpolés entre deux positions de la physique à 480 Hz. Les temps de secteur affichés sont arrondis séparément. La Blackbox conserve les valeurs détaillées et la relecture.

## Personnaliser le vol Acro

En vol libre, mets le jeu en pause, puis appuie sur **K** et **Tab** au clavier, deux fois sur **R1** avec une DualSense ou deux fois sur **RB** avec une Xbox. Les réglages s’appliquent en Acro sur les trois terrains. Le défi de Rivoli reste en Sport.

![Courbe de réponse et vitesse de roulis en Acro](acro-courbe.png)

| Réglage | Effet |
|---|---|
| [Caméra FPV](acro-camera.png) | Inclinaison de 0 à 60° et champ vertical de 55 à 110°. La monture d’origine est inclinée de 0,113 radian, soit environ 6,5°. |
| Roulis, tangage et lacet | Consigne maximale de 60 à 1 000°/s, indépendante pour chaque axe. La réponse réelle dépend de la puissance et de l’inertie du drone. La mention « châssis » conserve les valeurs de l’atelier. |
| Expo | De 0 à 90 %. Une courbe plus marquée adoucit les petits mouvements. La manette reprend initialement la calibration générale et le clavier conserve sa réponse d’origine. |
| [Gaz](acro-gaz.png) | Centrés pour un stick à ressort, bruts pour une radio sans rappel, ou valeur de `flight.cfg`. Le graphique indique la poussée théorique à 22,2 V. |

Utilise les flèches ou la croix directionnelle pour choisir puis ajuster une ligne. **V**, Triangle ou Y inverse l’axe. **K**, Carré ou X rétablit la ligne sélectionnée. Réinitialiser une vitesse rétablit aussi le sens de rotation de cet axe.

Le profil clavier est dans `local/acro-clavier.cfg`. Chaque identifiant SDL possède un fichier `local/<GUID>.cfg.acro`, distinct de la calibration. Deux manettes de même GUID partagent un profil. Au branchement, les sticks doivent revenir au neutre. Un fichier incomplet ou hors limites rétablit les valeurs d’origine.

Les contrôles ont comparé le vol avant et après ajout des profils sur quatre châssis, cinq modes et deux réglages de gaz. Les 38 400 pas de simulation donnent les mêmes positions, vitesses, orientations, vitesses angulaires et régimes moteur avec les réglages par défaut. La reconnexion a été vérifiée avec des manettes SDL virtuelles. Une vraie radiocommande USB reste à tester.

## Comparer le rendu

Ouvre [comparatif.html](comparatif.html) dans un navigateur local avec les PNG du dossier. Déplace la séparation à la souris, au toucher ou avec les flèches du clavier. Les vues de la course sont propres à la 0.14.

| Vue | 0.13.0-rc.1 | 0.14.0-dev |
|---|---|---|
| Sous les arcades | [Avant](avant-galerie.png) | [Après](paris-galerie.png) |
| Façades de Rivoli | [Avant](avant-arcades.png) | [Après](paris-arcades.png) |
| Elizabeth Quay à l’heure bleue | [Avant](avant-perth.png) | [Après](perth-bleu.png) |

Les captures proviennent du jeu, à caméra et lumière identiques pour chaque paire. Le rendu hors écran utilise OpenGL avec Mesa llvmpipe en qualité Élevé à 100 %. Les vues de Paris font 1 024 × 576, celles de Perth 960 × 600 et le défi 1 200 × 675. Les données géographiques et les photos restent celles du projet. Les matériaux et les ornements ajoutés par le moteur sont des approximations.

- **Rivoli** · Pierre, soubassements, plafonds, joints et reflets de vitrines retravaillés. Les détails fins des garde-corps et des façades sont filtrés à distance. Le rendu et les collisions utilisent la même correction des murs mitoyens qui descendaient dans le passage du Meurice.
- **Paris et Perth** · Ombres de proximité, occlusion des surfaces, reflets sur l’eau et éclairage du feuillage retravaillés. Dans le trafic, les ombres de contact privilégient les douze voitures les plus proches à moins de 75 m.
- **Chargement à Paris** · En qualité Élevé, le moteur prépare progressivement les dalles voisines de voirie et de photographie aérienne. Après un saut de caméra, il charge en priorité les bâtiments visibles et une marge de 40 m. Les 90 m de réserve suivants arrivent par groupes de trois blocs par image.

## Cible de fluidité en ville

Sur la Radeon 780M à 1 920 × 1 200, le réglage automatique démarre Paris et Perth en Élevé à 100 % avec une cible de **60 FPS**. **F11** passe en plein écran. **F6** alterne entre les cibles 60 et 25 FPS et active l’adaptation. **F7** permet de conserver une définition fixe. **Maj + I** affiche la courbe des 240 dernières images.

| Repère | Comportement |
|---|---|
| `A60` | Cible de 16,67 ms par image. Deux groupes consécutifs de 30 images comportant chacun au moins quatre images au-dessus de 18 ms déclenchent une baisse de qualité. |
| `A60/R` | Les reflets pleine définition passent d’abord à 75 % par axe. Si le retard persiste, la résolution de la scène baisse ensuite. Le HUD reste natif. Quand la charge retombe, la scène retrouve sa définition avant les reflets. |
| `A25` | Cible économique de 40 ms par image. |
| `FIXE` | Échelle choisie maintenue. |

## Mesures et limites

Le contrôle du 20 décembre 2026 sur la Radeon 780M concerne **la version précédente, 0.13.0-rc.1**, avec les contrôles matériels locaux. Chaque parcours a duré 30 secondes, une fois, en 1 920 × 1 200 natif, Soleil, MSAA 4×, reflets à 100 % et VSync désactivée.

| Référence 780M avant modifications | Moyenne | 1 % bas | P99 | Pire image | Images au-delà de 16,67 ms |
|---|---:|---:|---:|---:|---:|
| Rivoli | 92,59 FPS | 67,37 FPS | 12,522 ms | 21,00 ms | 5 / 2 778 |
| Pont d’Iéna et tour Eiffel | 110,77 FPS | 57,70 FPS | 11,845 ms | 49,66 ms | 13 / 3 323 |

### 0.14.0-dev sur Radeon 780M avant la correction des saccades

Le 20 décembre, le script a effectué trois passages de 30 secondes sur chaque trajet, avec les mêmes réglages fixes que la référence. Les six rapports indiquent Wayland, AMD Radeon 780M Graphics et radeonsi. [Détail des six mesures](mesures-780m.csv).

| Trajet | Médiane des FPS moyens | 1 % bas médian | P99 médian | Pire image sur les 3 essais | Images au-delà de 16,67 ms |
|---|---:|---:|---:|---:|---:|
| Rivoli | 88,91 | 59,27 | 14,761 ms | 22,60 ms | 26 / 8 043 |
| Iéna et tour Eiffel | 107,53 | 58,21 | 13,375 ms | 62,89 ms | 30 / 9 679 |

Sur 17 722 images, 56 dépassent le budget de 60 FPS. Les trois seules images au-dessus de 33,33 ms correspondent au saut de caméra d’environ 438 m, à 20 s du parcours de la Seine. Elles prennent 62,36, 62,89 et 57,16 ms. Sur chacune, les 22 dalles sont prêtes et 256 ou 257 blocs 3D sont envoyés en une fois. Le chargement et la soumission des ombres occupent ensemble de 38,76 à 39,99 ms côté processeur.

La reconstitution des poses de caméra à partir des intervalles des CSV retrouve 48 recentrages de l’éclairage. Ils coïncident avec 40 des 56 images lentes, dont les trois sauts vers Eiffel. Cette corrélation ne permet pas de mesurer séparément le coût des lampadaires. Les colonnes correspondantes du premier fichier de synthèse sont des estimations.

### Correction locale après ces mesures

Le moteur calcule désormais les halos des lampadaires de Paris dans une texture OpenGL. En qualité Élevé, il prépare jusqu’à trois blocs voisins par image quand la file de chargement normale est vide. Ces blocs restent hors du rendu et des ombres jusqu’à leur activation. La réserve est plafonnée à 128 Mio de données de géométrie, hors frais du pilote. Ce choix demande davantage de mémoire et de transferts pendant le reste du vol.

En rejouant les horodatages des trois essais de la Seine hors écran, le moteur a réutilisé respectivement 255, 256 et 255 blocs à la coupure. Il restait un seul bloc à transférer dans chaque essai. La réserve est restée sous 89 Mio sur les six trajets. Le contrôle visuel à 960 × 540 produit la même image de la tour Eiffel avec et sans réserve. Ces contrôles fonctionnels utilisent le rendu logiciel et ne donnent aucun chiffre de performances matérielles.

### 0.14.0-dev sur Radeon 780M après la première correction

Le 20 décembre, trois nouvelles passes de 30 secondes par trajet ont repris les mêmes réglages. Les six contextes OpenGL indiquent AMD Radeon 780M Graphics, radeonsi et Wayland. Les compteurs DRM n’ont pas fourni de relevé indépendant exploitable. [Détail des six nouvelles mesures](mesures-780m-apres.csv).

| Trajet | Médiane des FPS moyens | 1 % bas médian | P99 médian | Pire image sur les 3 essais | Images au-delà de 16,67 ms |
|---|---:|---:|---:|---:|---:|
| Rivoli | 88,23 | 63,58 | 14,583 ms | 22,77 ms | 8 / 7 979 |
| Iéna et tour Eiffel | 106,11 | 68,14 | 13,495 ms | 25,43 ms | 6 / 9 550 |

**La première image de la tour Eiffel passe de 62,36 à 24,63 ms en médiane, soit une baisse de 60,5 %.** À chaque transition, le moteur réutilise 255 ou 256 blocs et n’en transfère qu’un. Les 22 dalles sont prêtes. Le temps médian de chargement et de soumission des ombres côté processeur passe de 39,89 à 12,63 ms.

Sur les 17 529 images, 14 dépassent le budget de 60 FPS, contre 56 sur 17 722 auparavant. Neuf se situent dans les deux premières images des essais, trois au changement de plan vers Eiffel et deux en cours de vol à Rivoli. Aucune ne dépasse 33,33 ms. Sur les 48 mises à jour de l’éclairage enregistrées par `lamp_refresh`, seules les trois qui coïncident avec le changement de plan dépassent le budget.

Les 1 % bas progressent de 7,3 % à Rivoli et de 17,1 % sur la Seine. Les FPS moyens médians reculent respectivement de 0,8 % et 1,3 %. Ces deux séries montrent un gain de régularité sur les passages les plus lents. La transition vers Eiffel dépasse encore 16,67 ms dans les trois essais.

### 0.14.0-dev avec préparation des textures sur la Radeon 780M

**La première image de la tour Eiffel prend désormais 13,56 ms en médiane**, contre 24,63 ms après la première correction et 62,36 ms au départ. Les trois passages durent 13,49, 13,90 et 13,56 ms. En incluant les douze images qui précèdent et les douze qui suivent chaque changement de plan, la plus lente des 75 images prend 14,92 ms. Les trois passages restent sous les 16,67 ms visées dans cette fenêtre.

[Explorer la transition image par image](transition-780m.html) · [Détail des six mesures](mesures-780m-dalles.csv)

Le relais Codex du ThinkPad a exécuté trois passes de 30 secondes par trajet le 20 décembre 2026. Les six rapports confirment AMD Radeon 780M Graphics, radeonsi et Wayland. Les réglages restent identiques aux essais précédents en 1 920 × 1 200, qualité Élevé, échelle fixe à 100 %, Soleil, MSAA 4× et VSync désactivée.

| Trajet | Médiane des FPS moyens | 1 % bas médian | P95 médian | P99 médian | Pire image sur les 3 essais | Images au-delà de 16,67 ms |
|---|---:|---:|---:|---:|---:|---:|
| Rivoli | 86,18 | 61,61 | 13,510 ms | 15,281 ms | 22,35 ms | 10 / 7 831 |
| Iéna et tour Eiffel | 104,47 | 67,19 | 12,030 ms | 14,289 ms | 20,03 ms | 6 / 9 400 |

Sur l’ensemble du vol, les FPS moyens médians reculent de 2,3 % à Rivoli et de 1,5 % sur la Seine par rapport à la série précédente. Le 1 % bas recule aussi sur les deux trajets. Sur 17 231 images, 16 dépassent 16,67 ms, dont 12 parmi les trois premières images des essais. Aucune ne dépasse 33,33 ms. Ces six mesures ne suffisent pas à garantir 60 FPS partout.

En qualité Élevé à Paris, le moteur prépare les textures voisines à raison d’une dalle par image. Au changement de plan, il copie les 22 dalles directement sur le GPU et réutilise 256 ou 257 blocs sans transférer de nouvelle géométrie. Il prépare les grands groupes d’arbres plus tôt et répartit la libération des anciens blocs sur plusieurs images. À la coupure, la durée médiane du chargement et de la soumission des ombres côté processeur passe de 12,63 à 1,25 ms.

La réserve de textures représente environ 24 Mio de données brutes hors surcoût du pilote. Sans OpenGL 4.3 ni `GL_ARB_copy_image`, le moteur conserve la préparation en mémoire centrale. En contrôle fonctionnel sur CPU, les deux chemins donnent des textures identiques à tous les niveaux de détail. Les vues d’Iéna et de la tour Eiffel sont identiques au pixel près avant et après cette modification.

### Refaire les mesures matérielles

Pour transmettre une demande à la session Codex du ThinkPad et récupérer le bilan validé, voir le [relais 780M](relais-780m.md).

Dans une session graphique utilisant la 780M, garde la fenêtre au premier plan et lance depuis la racine du projet l’une des commandes suivantes.

```bash
python3 tools/mesurer_780m.py --passes 1  # 2 × 30 s de mesure
python3 tools/mesurer_780m.py             # 3 passages par trajet et médianes
```

Le script compile le jeu et vérifie le moteur OpenGL. Il refuse le rendu logiciel. Le test utilise une échelle fixe pour comparer le coût du rendu à réglages identiques. Il ne valide pas à lui seul la régulation en vol ni la latence de la manette. Les résultats se trouvent dans `runs/bilan-780m-*.txt` avec les couples TXT et CSV propres à chaque essai. Pour les relire sans lancer le jeu, utilise `python3 tools/mesurer_780m.py --analyse` suivi des chemins des CSV.

Dans les CSV, `stream_wall_ms` mesure le temps côté processeur consacré au chargement et à la soumission des ombres. Il peut recouvrir une partie de `gl_ms`. Additionner les deux fausserait le résultat. Les colonnes `blocks_uploaded`, `tiles_prefetched` et `tiles_synchronous` comptent respectivement les blocs transférés, les dalles déjà préparées et les dalles décodées immédiatement.

Les nouveaux CSV précisent le nombre de blocs préparés en avance (`blocks_warmed`, inclus dans `blocks_uploaded`), le nombre réutilisé sans transfert (`blocks_reused`) et les images où l’éclairage a été recalculé (`lamp_refresh`). Cette dernière opération se déroule en dehors du chronométrage `stream_wall_ms`.

La colonne `tiles_gpu` compte les dalles prêtes copiées directement entre textures. Les colonnes `geometry_wall_ms`, `tiles_wall_ms` et `shadows_wall_ms` décomposent `stream_wall_ms` en trois intervalles mesurés côté processeur, soumission des commandes OpenGL comprise.

### Stabilité des détails en mouvement

Pour chaque vue, la caméra se déplace latéralement de 2 cm entre cinq prises, puis répète la dernière position. Le temps simulé reste fixe. Le tableau donne la proportion de pixels dont au moins une composante RVB change de plus de 16 niveaux sur 255 entre deux images consécutives, à 800 × 450 en Élevé sous llvmpipe.

| Vue | 0.13.0-rc.1 | 0.14.0-dev |
|---|---:|---:|
| Rivoli | 2,358 % | 2,070 % |
| Châtelet | 5,347 % | 5,175 % |
| Louvre | 0,152 % | 0,128 % |
| Seine | 0,092 % | 0,082 % |
| Toits | 0,139 % | 0,122 % |

À position identique, aucun pixel ne change dans les deux versions sur ces cinq vues. En mouvement, la mesure inclut la parallaxe et le filtrage des détails. Elle ne permet pas d’isoler tout le scintillement. Un essai en vol rapide sur écran reste utile.

### Bordures, marquages et reflets à Paris et Perth

[Comparer six vues en mouvement et les captures de Rivoli sur la 780M](voirie.html)

Le moteur interpole la distance au trottoir en précision flottante à Paris. Entre deux chaussées, il reconstruit les deux bordures séparément. La peinture au sol tient compte de l’orientation du trait par rapport au pixel. Sur les deux villes, les ombres suivent une grille stable, et le filtrage cible les reflets brillants et les détails de façade trop fins pour l’écran. Sur les petites chaussées de moins de 4,8 m, le moteur évite de générer une ligne axiale fictive.

Les deux séries de la 0.14.0-dev encadrent ce correctif. Sur cinq prises espacées de 2 cm, on mesure la part des pixels qui présentent un pic ou un creux sur les trois images intermédiaires. Le même canal RVB doit dépasser ses deux voisins temporels de plus de 10 niveaux sur 255, dans le même sens. Ce critère écarte les changements progressifs. Il inclut encore des contours mobiles. Les mesures portent sur les images complètes de 960 × 540 en Élevé, hors écran sur CPU.

| Vue | Avant | Après | Baisse relative |
|---|---:|---:|---:|
| Iéna | 0,354 % | 0,220 % | 37,6 % |
| Châtelet | 0,218 % | 0,161 % | 26,1 % |
| Louvre | 0,076 % | 0,046 % | 39,0 % |
| Rivoli à l’heure bleue | 0,061 % | 0,041 % | 33,1 % |
| Perth au soleil | 0,423 % | 0,223 % | 47,4 % |
| Perth à l’heure bleue | 0,289 % | 0,072 % | 75,2 % |
| **Moyenne des six vues** | **0,237 %** | **0,127 %** | **46,3 %** |

La répétition de la dernière pose donne zéro pixel modifié dans les douze séries. Le test `roadmask` vérifie le shader à 256 positions sur un raccord de texture, avec une bordure droite puis un terre-plein de 1 m.

### Contrôle de la voirie sur Radeon 780M

Le 20 décembre, le relais a vérifié les [six rapports](mesures-780m-voirie.csv) sur la Radeon 780M sous Wayland et radeonsi. Les trois vols de 30 secondes par trajet reprennent les réglages de la [série précédente](mesures-780m-dalles.csv) en 1 920 × 1 200, Élevé, Soleil, MSAA 4×, échelle fixe à 100 % et VSync désactivée.

| Trajet | FPS médians avant | FPS médians après | 1 % bas médian après | P99 médian après | Images au-delà de 16,67 ms |
|---|---:|---:|---:|---:|---:|
| Rivoli | 86,18 | 80,40 | 57,11 | 16,31 ms | 51 / 7 235 |
| Seine | 104,47 | 97,22 | 62,45 | 14,90 ms | 10 / 8 750 |

Sur ces 15 985 images, la plus longue prend 28,92 ms. La coupure vers la tour Eiffel prend 13,87 ms en médiane. Les deux trajets perdent respectivement 6,7 % et 6,9 % en FPS moyens médians. La médiane des durées OpenGL moyennes varie peu, de 10,29 à 10,25 ms à Rivoli et de 8,22 à 8,25 ms sur la Seine. Sur les 61 images hors budget, le chronomètre OpenGL ne dépasse 16,67 ms que trois fois. Le temps total comprend aussi la présentation et la synchronisation. Les données ne permettent pas d’attribuer l’écart à une cause précise. Perth ne fait pas partie des deux trajets chronométrés.

### Reproduire les contrôles

Une fois le projet configuré, exécute les commandes depuis sa racine. Les captures des outils de contrôle reprennent des noms fixes dans `captures/`. Conserve les images d’une version dans un dossier séparé avant de lancer l’autre.

```bash
cmake --build build --parallel 4 --target all paris_visual
ctest --test-dir build --output-on-failure
./jouer.sh --smoke
./jouer.sh --check-maps
export EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=true
./build/paris_visual rush 1200 2
./build/paris_visual acro 1280 1
./build/paris_visual tiles 640 2
./build/paris_visual lamps 960 2
./build/paris_visual reserve 960 2
cp captures/eiffel-cut.png captures/eiffel-reserve.png
./build/paris_visual transition 960 2
cmp captures/eiffel-reserve.png captures/eiffel-cut.png
./build/paris_visual stability 800 2
./build/paris_visual roadmask 640 2
./build/paris_visual roads 960 2
./build/ikaros --facades-gallery 1024
./build/ikaros --light-gallery 960
unset EGL_PLATFORM LIBGL_ALWAYS_SOFTWARE
```

Le script `python3 tools/paris_stability.py dossier-avant dossier-apres` utilise NumPy et Pillow pour comparer les deux séries de PNG. Pour les six séquences de voirie, utilise `python3 tools/paris_stability.py --roads dossier-avant dossier-apres`. La suite de 18 tests couvre notamment les profils Acro, la reprise après une porte ratée, les chocs, le temps des secteurs, la relecture, une manette Xbox virtuelle et la régulation sur des durées simulées.

[Crédits complets](../../CREDITS.md) · [Notice Paris](../../assets/paris/NOTICE.txt) · [Notice Perth](../../assets/perth/NOTICE.txt)
