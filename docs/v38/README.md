# IKAROS 0.20.0-dev · Physique du vol libre Acro

[Retour au jeu](../../README.md) · [Résultats détaillés](resultats.json) · [Code de la physique](../../src/acro_air.hpp) · [Banc de comparaison](../../tools/flight20) · 21 décembre 2026

**Le drone conserve mieux son élan en ligne droite et freine davantage sur le côté dans notre essai au lac.** À quelques centimètres du ponton, une hélice qui passe le bord perd une partie du supplément de poussée avant les autres. Le pilote peut donc sentir une différence de roulis au ras du sol.

Sur trois vols réels réservés au contrôle, **l’erreur d’accélération dans le plan des hélices baisse de 43,1 %** en moyenne par vol. On mesure ici la capacité du modèle à prédire le freinage à vitesse et orientation connues. La fidélité du pilotage complet, des figures et des collisions reste à établir.

![Au lac, après une seconde, la vitesse avant passe de 7,51 à 10,06 m/s et la vitesse latérale de 3,04 à 2,64 m/s. La nouvelle physique réduit aussi l’erreur sur chacun des trois vols TII de contrôle.](validation.svg)

La [phase 2](../v39/README.md) complète ces essais avec les commandes radio et le gyroscope. Pour retrouver les mesures de cette page, conserver `acro_tii = 0` et régler `acro_pid = 0`.

## Essayer au manche

1. Depuis les sources compilées, lancer `./jouer.sh`, ouvrir **Vol**, choisir le Val d’Or et le profil **Acro** avec **3**. Vérifier **Vol libre** et **FPV**. Le ponton du départ donne un bon repère.
2. Sans vent, prendre de l’élan, remettre le drone à plat puis centrer les manches. Observer la distance nécessaire pour ralentir. Refaire le passage en arrivant de côté. En Acro, relâcher les manches conserve l’inclinaison acquise.
3. Revenir lentement au-dessus du ponton. Le franchir à faible hauteur, d’abord à plat, puis légèrement incliné. Refaire le passage plus haut, hélices à plus de 35 cm de toute surface.
4. Pour comparer à réglages identiques, quitter le jeu, passer `acro_aero = 1` à `acro_aero = 0` dans [flight.cfg](../../flight.cfg), puis relancer. Remettre `1` pour retrouver la 0.20. Conserver le même profil, les mêmes gaz, le même vent et la même caméra pour les deux passages.

Le réglage est actif par défaut, y compris si un ancien fichier de configuration omet cette clé. Le [code commun aux deux rendus](../../src/sim.hpp) l’applique en Acro libre avec batterie illimitée, hors défi Rivoli. Le changement de caméra n’influence jamais les forces. Le lac, Perth et Paris utilisent les mêmes équations. GPS, Altitude, Angle, Sport, école et parcours chronométrés gardent la physique antérieure. Le numéro de version des exécutables évolue. Les chemins de rendu OpenGL et Vulkan, les shaders, les cartes et leurs matériaux restent inchangés.

## Audit des trois projets

| Référence auditée | Ce qui sert dans IKAROS | Ce qui a été exécuté séparément |
|---|---|---|
| [libfpv · bc37690](https://github.com/hammerill/libfpv/tree/bc376906a0cb136f6ba246015f56c2f83bfaddd2) | Mesurer la proximité d’une surface pour chaque rotor selon l’orientation du drone | Intersection de 7 168 rayons avec un disque triangulé dans le module de collision de libfpv |
| [RotorPy · 40b0969](https://github.com/spencerfolk/rotorpy/tree/40b09697a6a1596d404a67f459941d46a39eedd3) | Traînée du châssis, vitesse de l’air à chaque moteur, forces et moment de lacet | 512 comparaisons de forces et de moments avec la classe Python `Multirotor` |
| [TII Racing · df4a2e1](https://github.com/tii-racing/drone-racing-dataset/tree/df4a2e11c46980d48afdc9aa76ef4faa673f5928) | Coefficients issus de vols pilotés, comparaison avec une capture de mouvement et les capteurs embarqués | Six enregistrements synchronisés de la [version 3](https://github.com/tii-racing/drone-racing-dataset/releases/tag/v3.0.0), trois pour le réglage et trois pour l’évaluation |

### libfpv · Souffle des hélices près d’une surface

Le [serveur de simulation](https://github.com/hammerill/libfpv/blob/bc376906a0cb136f6ba246015f56c2f83bfaddd2/src/server/sim/flight.cpp#L819-L834) lance un rayon depuis chaque moteur dans le sens opposé à l’axe de poussée. Il transforme la distance atteinte en un facteur de proximité linéaire et borné. Les collisions disposent de sous-pas adaptés au déplacement. Le [planificateur](https://github.com/hammerill/libfpv/blob/bc376906a0cb136f6ba246015f56c2f83bfaddd2/src/server/sim/runner.h) prévoit par défaut une boucle à 1 000 Hz. Les [correctifs SimITL](https://github.com/hammerill/libfpv/tree/bc376906a0cb136f6ba246015f56c2f83bfaddd2/patches/simitl) distinguent notamment l’effet de la vitesse d’avancement sur la poussée (0011), le vent relatif (0017) et la latence du contrôleur moteur (0029).

**Adaptation.** La 0.19 utilisait la même hauteur de référence pour les quatre moteurs. La 0.20 place chaque disque 2 cm au-dessus du plan du châssis, aux quatre positions du mixage en X. Sur les plateformes circulaires et l’eau, elle projette l’axe de souffle pour vérifier où il arrive. Elle conserve le maximum des contributions présentes pour éviter d’additionner les effets du ponton et de l’eau.

La loi de gain appartient à IKAROS. Pour un alignement positif `c` entre la normale de la surface et l’axe de poussée, la distance dans l’axe vaut `d = écart_normal / c`. Le gain vaut `1 + 0,13 × c² × exp(−d / 0,19) × (1 − smoothstep(0,18, 0,35, d))`. Les longueurs sont en mètres. L’effet s’éteint progressivement entre 18 et 35 cm et s’annule en vol inversé. Le gain maximal théorique est de 13 %. Ces grandeurs reprennent en partie la loi historique. Elles restent à étalonner lors d’approches réelles.

**Vérification.** Le [test séparé](../../tools/flight20/check_libfpv.cpp) construit le ponton avec 1 024 triangles. Il balaie quatre positions latérales, six hauteurs et plusieurs angles de roulis et de tangage. Les moyeux déjà dans le ponton sont exclus. Le module [CollisionWorld](https://github.com/hammerill/libfpv/blob/bc376906a0cb136f6ba246015f56c2f83bfaddd2/src/shared/world/collision.cpp) retourne 614 intersections et 6 554 rayons sans intersection. L’écart maximal sur le multiplicateur calculé avec **la même courbe IKAROS** est de 6,49 × 10⁻⁷. Ce test contrôle la géométrie du ponton, sans mesurer la poussée réelle. Pour le relief du lac et les toits urbains, le jeu interroge la surface locale sous chaque moyeu. Cette approximation peut diverger d’un rayon oblique au bord d’une toiture, sous un surplomb ou devant un mur.

**Périmètre.** Le serveur, SimITL et Betaflight sont indiqués sous GPL-3.0-or-later dans les [mentions de libfpv](https://github.com/hammerill/libfpv/tree/bc376906a0cb136f6ba246015f56c2f83bfaddd2#license). Le test externe compile seulement le module de collision partagé dont les fichiers portent aussi la licence MIT. Aucun serveur ni micrologiciel externe n’est embarqué. Aucun essai Betaflight ou SimITL complet n’a été réalisé. Les réglages de délai du contrôleur moteur de libfpv ne se transposent pas directement à un pas de 2,08 ms et au filtre moteur existant d’IKAROS.

### RotorPy · Forces dans le plan du drone

Dans [compute_body_wrench](https://github.com/spencerfolk/rotorpy/blob/40b09697a6a1596d404a67f459941d46a39eedd3/rotorpy/vehicles/multirotor.py#L328-L369), RotorPy calcule la vitesse de l’air localement à chaque rotor. Si le châssis tourne, deux rotors opposés rencontrent des vitesses différentes. Les forces locales modifient aussi la rotation du drone. La traînée à l’échelle du châssis dépend de la norme de la vitesse et de coefficients définis par axe.

**Adaptation.** Le [modèle C++](../../src/acro_air.hpp) conserve les axes IKAROS droite, haut, arrière. Le passage au repère avant, gauche, haut de référence donne `(−z, −x, y)`. Le vent est soustrait à la vitesse dans le monde, puis le vecteur est exprimé dans le repère du drone. Pour chaque rotor `i` placé en `rᵢ`, avec le vecteur de rotation `ω` et la vitesse relative `v`, on utilise les relations suivantes.

- La vitesse locale vaut `vᵢ = v + ω × rᵢ`.
- La traînée du châssis dans le plan vaut `−0,042 v − m₀ A |v| v` au réglage nominal.
- La contribution d’un rotor vaut `−(m₀ / 4) B (RPMᵢ / RPM_stationnaire) vᵢ`. Les quatre régimes viennent du filtre moteur du simulateur, après le mixage.
- Le couple supplémentaire est la somme des `rᵢ × Fᵢ`. Les forces considérées sont dans le plan des hélices. La composante supplémentaire agit donc en lacet.

Ici `m₀ = 0,665 kg`. Les matrices diagonales `A` et `B` sont précisées plus bas. Le réglage `drag` de [flight.cfg](../../flight.cfg) garde son effet en proportion de ses valeurs de référence, 0,040 sur l’axe droit et 0,033 sur l’axe arrière. Le terme vertical reste celui de la 0.19. Au-delà de 20 m/s, un terme de résistance supplémentaire vaut par axe `−dragᵢ × (|v| − 20)² × vᵢ / |v|`. Il raccorde les deux régimes sans saut de force ni de pente. Le comportement en piqué très rapide reste une extrapolation.

**Vérification.** Le [comparateur RotorPy](../../tools/flight20/check_rotorpy.py) génère 512 états reproductibles, avec des vitesses par composante entre −11 et +11 m/s, des vitesses angulaires entre −16 et +16 rad/s et quatre régimes indépendants entre 0 et 2,4 fois le stationnaire. Il impose la même géométrie et distingue les deux coefficients horizontaux dans la matrice de RotorPy. Il désactive la portance de translation, le battement et la traînée axiale, retranche la poussée et le couple statiques par une seconde évaluation, puis ajoute le terme linéaire historique. L’écart absolu maximal atteint **2,31 × 10⁻¹⁴ N** sur les composantes de force et **6,11 × 10⁻¹⁶ N·m** en lacet. Ce résultat valide les équations communes pour les paramètres imposés. Les paramètres par défaut de RotorPy, son contrôleur et son intégrateur restent hors de cette comparaison. [Licence MIT de RotorPy](https://github.com/spencerfolk/rotorpy/blob/40b09697a6a1596d404a67f459941d46a39eedd3/LICENSE.md).

### TII Racing · Réglage sur des vols réels

La [documentation TII](https://github.com/tii-racing/drone-racing-dataset/tree/df4a2e11c46980d48afdc9aa76ef4faa673f5928) décrit des commandes radio, les sorties moteur normalisées, la tension de batterie, des mesures inertielles et la position et l’orientation obtenues par capture de mouvement. Le [script de synchronisation](https://github.com/tii-racing/drone-racing-dataset/blob/df4a2e11c46980d48afdc9aa76ef4faa673f5928/scripts/data_interpolation.py) interpole notamment les rotations par SLERP. Les CSV à 500 Hz sont des séries synchronisées. Deux lignes consécutives ne constituent pas deux vols indépendants.

| Parcours | Vol utilisé pour le réglage | Échantillons | Vol de contrôle | Échantillons |
|---|---|---:|---|---:|
| Ellipse | 01p | 47 143 | 06p | 42 543 |
| Huit | 07p | 45 528 | 10p | 43 095 |
| Circuit TrackRATM | 13p | 20 630 | 16p | 14 720 |
| **Total** | **3 vols** | **113 301** | **3 vols** | **100 358** |

Les numéros désignent des enregistrements entiers. Le circuit TrackRATM fait partie des vols de MCK ajoutés en version 3. La séparation évite de placer des extraits d’un même enregistrement des deux côtés. Elle ne démontre pas la généralisation à un autre châssis, un autre pilote ou une autre famille de trajectoires.

**Traitement des données.** Le [script d’évaluation](../../tools/flight20/validate.py) vérifie les empreintes des fichiers, le pas de 2 ms et les matrices de rotation. Il dérive la position dans le repère du monde, lisse la vitesse par un noyau gaussien d’écart type 28 ms puis la dérive. Il ajoute 9,81 m/s² sur l’axe vertical pour passer à l’accélération spécifique. La rotation inverse exprime la vitesse et l’accélération dans les axes du drone. La sélection conserve les points de hauteur supérieure à 0,60 m, de résidu de capture inférieur à 4 mm, d’accélération spécifique inférieure à 65 m/s² et de vitesse inférieure à 30 m/s. La vitesse maximale conservée atteint 19,23 m/s pour le réglage et 20,82 m/s pour le contrôle.

**Approximation du régime.** Les quatre colonnes `thrust` sont des sorties normalisées. La télémétrie utilisée ici ne donne pas les tours par minute. La moyenne des quatre commandes est multipliée par `vbat / 22,2`. La médiane de cet indicateur en quasi-stationnaire sur les trois vols de réglage vaut 0,269 après arrondi, avec une vitesse inférieure à 3 m/s et une accélération spécifique axiale à moins de 1 m/s² de 9,81. Diviser par 0,269 donne le rapport `u`. Pour la comparaison, les quatre moteurs reçoivent ce même rapport et l’air est supposé calme. En jeu, chaque moteur utilise son propre régime simulé.

**Ajustement.** Sur les vols 01p, 07p et 13p réunis, une régression par moindres carrés à coefficients positifs ou nuls estime, pour chaque axe `j`, les deux termes de `aⱼ = −vⱼ (0,042 / m₀ + Aⱼ |v| + Bⱼ u)`. Chaque échantillon a le même poids pendant l’ajustement. On ramène les accélérations à la masse de référence IKAROS. Les coefficients ainsi obtenus décrivent un comportement effectif du drone de jeu.

| Axe | A (m⁻¹) | B (s⁻¹ au stationnaire) |
|---|---:|---:|
| Avant / arrière | 0,004041 | 0,145104 |
| Gauche / droite | 0,005771 | 0,283906 |

Les deux modèles sont évalués par le **code C++ compilé du jeu**. Le script compare également les résultats en dessous de 20 m/s avec la formule ajustée pour vérifier l’arrondi des constantes. Le calcul historique utilise `Fⱼ = −dragⱼ |vⱼ| vⱼ − 0,042 vⱼ`. Aucune commande radio du pilote TII n’est injectée dans le contrôleur du jeu.

## Résultats sur les vols de contrôle

### Accélération dans le plan des hélices

Pour chaque vol, on prend la racine de la moyenne des erreurs au carré (RMSE) sur les deux composantes et tous les échantillons conservés. Une valeur plus faible correspond à une meilleure prédiction. La dernière ligne est la moyenne des trois RMSE, avec un poids égal pour chaque vol.

| Vol | 0.19 (m/s²) | 0.20 (m/s²) | Axe avant, 0.19 → 0.20 | Axe latéral, 0.19 → 0.20 |
|---|---:|---:|---:|---:|
| 06p · Ellipse | 0,3765 | 0,2788 | 0,4188 → 0,3166 | 0,3288 → 0,2350 |
| 10p · Huit | 0,4014 | 0,2810 | 0,4568 → 0,3399 | 0,3370 → 0,2060 |
| 16p · Circuit | 2,0881 | 1,0712 | 1,5315 → 0,9182 | 2,5248 → 1,2050 |
| **Moyenne des trois vols** | **0,9553** | **0,5437** | | |

Le circuit concentre la plus grande part de la baisse absolue et garde l’erreur la plus élevée. L’amélioration existe aussi sur l’ellipse et le huit, sur les deux axes. Avec seulement trois vols de contrôle corrélés dans le temps, ces résultats ne permettent pas d’établir une précision universelle.

### Deux vérifications complémentaires

- **Capteurs embarqués.** En remplaçant la référence issue des positions par les deux composantes de l’accéléromètre lissées à 28 ms, la RMSE passe de 0,469 à 0,264 m/s² sur 06p, de 0,378 à 0,168 sur 10p et de 2,531 à 1,718 sur 16p. Aucun décalage temporel ni biais de capteur supplémentaire n’a été ajusté. Les mêmes vols et vitesses de référence sont utilisés.
- **Rotations rapides.** Quand la norme du gyroscope lissé à 10 ms atteint au moins 200°/s, l’erreur d’accélération par rapport à la capture de mouvement passe de 0,585 à 0,319 m/s² sur 06p (2 196 points) et de 2,637 à 1,258 sur 16p (5 300 points). Le vol 10p ne comporte aucun point retenu à ce seuil. On évalue encore la force dans le plan, sans noter la précision du taux de rotation.

### Évolution de la vitesse pendant 250 ms

Sur chaque fenêtre valide, on initialise la vitesse une fois, puis on la prédit pendant 125 pas de 2 ms avec la traînée issue du C++. L’orientation, l’accélération spécifique axiale et l’indicateur de commande suivent l’enregistrement. On mesure à la fin de chaque fenêtre la norme de l’erreur de vitesse dans le monde, puis sa moyenne quadratique. Les 767 fenêtres couvrent des intervalles successifs sans recouvrement. Le lissage hors ligne est centré et peut utiliser des points de part et d’autre d’une limite.

| Vol | Fenêtres | 0.19 (m/s) | 0.20 (m/s) |
|---|---:|---:|---:|
| 06p · Ellipse | 332 | 0,1085 | 0,0763 |
| 10p · Huit | 331 | 0,1215 | 0,0801 |
| 16p · Circuit | 104 | 0,5527 | 0,2289 |

Il s’agit d’une prédiction conditionnée par des mesures. Ce protocole isole la traînée. Une trajectoire complète à partir des seuls manches demanderait aussi un modèle validé de radio, de contrôleur, de poussée et de batterie.

## Ce que change la simulation complète

Le [scénario de quatre secondes](../../tools/flight20/bench.cpp) utilise la boucle normale d’IKAROS à 480 Hz. Il part à plat à 80 m au-dessus du niveau du lac, sans vent, à 13 m/s vers l’avant et 4 m/s vers la droite. Les gaz sont compensés au centre. Après une seconde, le script demande un roulis à 720°/s pendant 0,5 s, ajoute 0,45 aux gaz entre 2 et 2,25 s et applique 0,25 en lacet de 2,5 à 3 s. Les CSV contiennent 1 920 états par modèle, dont la pose, les trois vitesses angulaires, les quatre régimes et la tension.

| Au bout de la première seconde, avant le roulis | 0.19 | 0.20 |
|---|---:|---:|
| Vitesse avant | 7,51 m/s | 10,06 m/s |
| Vitesse vers la droite | 3,04 m/s | 2,64 m/s |
| Distance parcourue vers l’avant | 9,78 m | 11,45 m |

Dans cet essai, le drone parcourt 1,67 m de plus vers l’avant en une seconde. Cette valeur illustre une situation précise. L’angle de caméra, le profil Acro, la courbe des gaz, le régulateur PID, la réponse des moteurs et le modèle de turbulences en descente restent ceux du jeu. L’enregistreur Blackbox conserve son fonctionnement habituel.

### Contrôles de compatibilité

- Le [test Acro](../../tests/acro_air.cpp) couvre les changements de mode, la configuration, le vol à plat, la traînée liée au régime, la rotation, l’effet de sol asymétrique et les départs des trois cartes. Il contrôle aussi sur 4 096 états que les forces et les couples de traînée ne fournissent aucune puissance mécanique nette dans le repère de l’air.
- Le [comparateur de versions](../../tools/flight20/compatibility.cpp) a été compilé séparément avec les sources locales sauvegardées de la 0.19.0-rc.1 et celles de la 0.20. Le nouveau modèle a été désactivé pour l’Acro libre uniquement. Trois cartes, quatre configurations de drone, cinq modes et deux réglages de vol pendant 960 pas donnent **115 200 états**. Les sorties hexadécimales des 20 valeurs par état sont identiques, y compris les quatre régimes, la pose, les vitesses, la tension, le courant et la poussée.
- **46 tests CTest et 33 tests Python réussis**. Le vérificateur de visite a contrôlé 18 séquences couvrant 120 s. Ces essais se déroulent sur processeur, avec périphériques SDL factices pour les tests qui les demandent. La compilation des deux moteurs ne mesure ni les images par seconde ni la latence manette-écran sur la Radeon 780M.

## Reproduire les essais

Exécuter les commandes depuis la racine d’IKAROS, avec les [dépendances de compilation](../../README.md#compiler-le-jeu). Le banc hors ligne est une cible explicite. Une installation standard du jeu n’installe ni Python, ni les archives de télémétrie, ni les trois projets de référence.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4 --target all ikaros_fpv_lab ikaros_tour
SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy SDL_RENDER_DRIVER=software ctest --test-dir build --output-on-failure --parallel 4
python3 -B -m unittest discover -s tests -p 'test*780m.py'
build/ikaros_tour --verifier
mkdir -p .work
essai=$(mktemp -d .work/acro020-XXXXXX)
build/ikaros_fpv_lab --trace-019 > "$essai/vol-019.csv"
build/ikaros_fpv_lab --trace-phase1 > "$essai/vol-020.csv"
```

### TII Racing et graphique

Utiliser Python 3.11 ou plus récent, NumPy, SciPy et curl. L’option `--download` demande à GitHub uniquement les plages nécessaires pour extraire les six membres CSV du ZIP découpé, environ 219 Mo de transfert et 744 Mo de données décompressées. Le [manifeste](../../tools/flight20/tii.json) fixe les noms, positions, tailles et empreintes SHA-256. Le programme s’arrête si les données diffèrent. Si les six fichiers sont déjà présents, indiquer leur dossier à la place de `.work/tii-v3` et retirer `--download`. Réutiliser le même terminal pour conserver la variable `essai`.

```sh
OPENBLAS_NUM_THREADS=1 python3 -B tools/flight20/validate.py build/ikaros_fpv_lab .work/tii-v3 --download > "$essai/resultats.json"
python3 -B tools/flight20/report.py build/ikaros_fpv_lab "$essai/resultats.json" > "$essai/validation.svg"
```

Comparer les chiffres aux [résultats de référence](resultats.json). Des différences d’arrondi peuvent apparaître selon le compilateur ou les bibliothèques de calcul. Le graphique utilise les deux traces C++ et les scores des trois vols de contrôle.

### Références externes

Ces commandes utilisent deux copies isolées, sans les sous-modules de libfpv. Le test de géométrie nécessite les en-têtes GLM et zlib.

```sh
git clone --no-checkout https://github.com/spencerfolk/rotorpy.git "$essai/rotorpy"
git -C "$essai/rotorpy" checkout --detach 40b09697a6a1596d404a67f459941d46a39eedd3
PYTHONPATH="$essai/rotorpy" python3 -B tools/flight20/check_rotorpy.py build/ikaros_fpv_lab

git clone --no-checkout https://github.com/hammerill/libfpv.git "$essai/libfpv"
git -C "$essai/libfpv" checkout --detach bc376906a0cb136f6ba246015f56c2f83bfaddd2
ref="$essai/libfpv/src/shared"
c++ -O2 -std=c++20 -Wall -Wextra -Wpedantic -Isrc -I"$ref" tools/flight20/check_libfpv.cpp "$ref/world/collision.cpp" -lz -pthread -o "$essai/check-libfpv"
"$essai/check-libfpv"
```

### Vérifier le retour à la physique 0.19

Faire pointer `SRC019` vers le dossier `src` d’une copie des sources 0.19.0-rc.1. Utiliser le même compilateur et les mêmes cartes lors des deux exécutions. La comparaison porte aussi sur les messages de chargement des cartes.

```sh
c++ -O2 -std=c++20 -I"${SRC019:?Indiquer le répertoire src de la 0.19}" tools/flight20/compatibility.cpp -lz -pthread -o "$essai/ancien"
c++ -O2 -std=c++20 -DIKAROS_020 -Isrc tools/flight20/compatibility.cpp -lz -pthread -o "$essai/nouveau"
"$essai/ancien" > "$essai/ancien.txt"
"$essai/nouveau" > "$essai/nouveau.txt"
cmp "$essai/ancien.txt" "$essai/nouveau.txt"
```

## Prochaines validations prioritaires

1. **Réponse aux manches.** La [phase 2](../v39/README.md) compare les vitesses de rotation sur douze autres vols et mesure les transitoires sur des manœuvres simulées. La latence de la manette jusqu’à l’écran reste à mesurer.
2. **Poussée et descentes.** La [phase 3](../v40/README.md) mesure les reprises et la poussée selon le flux d’air. Le régime réel des moteurs et le sillage turbulent restent à vérifier séparément. Les vols filtrés au-dessus de 60 cm n’étalonnent pas l’effet de sol. Tester séparément le bord d’un toit à Perth et une approche inclinée à Paris.
3. **Essai pilote et affichage.** Comparer à l’aveugle les deux réglages au lac, à Elizabeth Quay et à Paris avec le même profil Acro. Vérifier ensuite la régularité des images sur la Radeon 780M dans le contexte graphique réel du jeu, en conservant séparément les mesures de la 0.19.

## Attribution

Données de **TII Racing**, [Race Against the Machine v3.0.0](https://github.com/tii-racing/drone-racing-dataset/releases/tag/v3.0.0), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Le code du dépôt TII porte une [licence MIT](https://github.com/tii-racing/drone-racing-dataset/blob/df4a2e11c46980d48afdc9aa76ef4faa673f5928/LICENSE). Les données ont été sélectionnées, filtrées, dérivées et transformées par IKAROS pour calculer des coefficients et des statistiques agrégées. Aucun CSV brut ni aucune vidéo TII n’est redistribué dans le jeu. Voir Michael Bosello et coll., [Race Against the Machine](https://doi.org/10.1109/LRA.2024.3371288) et [On Your Own](https://doi.org/10.1109/LRA.2026.3653405), ainsi que les [crédits du projet](../../CREDITS.md).
