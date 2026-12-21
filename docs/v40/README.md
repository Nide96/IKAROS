# IKAROS 0.20 · Phase 3 du vol libre Acro

[Retour au jeu](../../README.md) · [Traînée et effet de sol](../v38/README.md) · [Manches et PID](../v39/README.md) · [Résultats détaillés](resultats.json) · [Code de la propulsion](../../src/acro_drive.hpp) · 21 décembre 2026

**À régime égal, le drone produit plus de poussée quand il se déplace parallèlement au plan des hélices et en perd quand il avance dans l’axe des rotors.** Les quatre moteurs prennent aussi un peu plus de temps pour monter ensemble en régime. Les corrections de roulis, de tangage et de lacet gardent la réponse différentielle de la phase 2.

Sur les neuf vols de contrôle, l’erreur moyenne d’accélération axiale baisse de **51,1 %** face à l’accéléromètre et de **35,8 %** face au suivi optique. Le gain se concentre sur le circuit rapide. Les passages lents et la précision des rotations appellent encore des vérifications.

![Reprise du vol 17p comparée aux deux modèles, montée en régime simulée et poussée selon l’inclinaison à 12 m/s.](poussee.png)

Le graphique du haut reprend la première remise des gaz du vol 17p qui satisfait les critères ci-dessous. Le blanc correspond à l’accéléromètre filtré. Les deux courbes calculées reçoivent les mêmes commandes moteur, la même tension et la même vitesse mesurée. La partie ombrée couvre les 400 premières millisecondes de l’événement. Les deux graphiques du bas sont des expériences indépendantes dans IKAROS.

## Essayer au lac

Dans le lanceur, ouvrir **Vol**, choisir le Val d’Or et appuyer sur **3** pour préparer le vol libre Acro en FPV. Couper le vent pour le premier essai. Prendre de la hauteur au-dessus de l’eau, accélérer nez baissé puis redresser à gaz constants. Observer la prise de hauteur au redressement. Refaire le passage avec une brève coupure des gaz suivie d’une reprise. Garder le même châssis, le même profil et la même inclinaison de caméra.

La [phase 4](../v42/README.md) est désormais active par défaut. Pour reproduire la phase 3, désactiver son réglage de portance. Quitter le jeu avant de modifier [flight.cfg](../../flight.cfg), puis le relancer.

| Physique recherchée | Réglages |
|---|---|
| Phase 3 | `acro_aero = 1`, `acro_pid = 1`, `acro_drive = 1`, `acro_lift = 0` |
| Phase 2 | Changer seulement `acro_drive = 0` |
| Phase 1 | `acro_aero = 1`, `acro_pid = 0` et `acro_tii = 0` |
| 0.19 | `acro_aero = 0` |

Conserver `acro_tii` à l’identique entre les phases 2 et 3. La valeur 0 garde les manches habituels. Le nouveau modèle intervient en Acro libre à batterie illimitée au Val d’Or, à Perth et à Paris, hors défi Rivoli. Les modes assistés, Sport, l’école, les réglages PID, la caméra, le rendu OpenGL et le rendu Vulkan restent inchangés.

## Ce que le simulateur calcule

### 1. Réponse moteur

La [boucle de vol](../../src/sim.hpp) calcule quatre consignes bornées après le mélange des gaz et des corrections d’attitude. À chaque pas de 1/480 s, elle sépare la variation que les quatre moteurs peuvent réaliser dans le même sens. Si deux moteurs accélèrent et deux ralentissent, cette part commune est nulle. Si les quatre accélèrent, elle vaut le plus petit écart à leur consigne. Le raisonnement est symétrique à la baisse.

La part commune suit une réponse du premier ordre avec une constante de **40 ms** sur le châssis École. Cela représente environ 63 % d’un échelon de régime après 40 ms. Le reste de chaque consigne garde les constantes précédentes de 31 ms à la hausse et 39,06 ms à la baisse. Le réglage `motor_tau` continue de multiplier les deux réponses proportionnellement.

| Châssis par défaut | École | Freestyle | Racing | Cinéma |
|---|---:|---:|---:|---:|
| Constante commune | 40 ms | 36 ms | 31,6 ms | 44 ms |

Dans le test de 10 000 à 20 000 tr/min, le régime atteint **17 135 tr/min à 50 ms** contre **18 007** auparavant. Ces valeurs sont simulées. Les fichiers TII fournissent quatre sorties normalisées et la tension de batterie. Ils ne mesurent pas directement le régime moteur. La constante ajustée inclut donc les effets de la chaîne de commande, du filtrage et de la synchronisation.

### 2. Poussée, vitesse et inclinaison

La vitesse du drone par rapport à l’air est égale à sa vitesse sol moins le vent. Elle est exprimée dans le repère du châssis. Chaque rotor reçoit aussi la contribution de rotation `ω × r`. L’axe vertical local pointe vers le haut du drone. Le calcul utilise la composante axiale signée `z` et la vitesse `h` dans le plan des hélices.

À vitesse sol horizontale de 12 m/s, sans vent et au régime de stationnaire, le test donne les forces suivantes. Chaque essai repart du même régime. La poussée totale est mesurée dans l’axe des hélices avant projection verticale.

| Nez vers le bas | 0° | 30° | 45° | 60° | 90° |
|---|---:|---:|---:|---:|---:|
| Phase 2 | 6,52 N | 6,52 N | 6,52 N | 6,52 N | 6,52 N |
| Phase 3 | 8,28 N | 6,95 N | 5,86 N | 4,81 N | 3,79 N |

Dans l’air immobile, à vitesse nulle et loin du sol, incliner le drone conserve le module de la poussée. La rotation du châssis projette déjà cette force dans le monde. À 90°, la composante verticale de la poussée est nulle. L’angle de la caméra n’intervient jamais.

Pour une poussée statique `S` en newtons par rotor, avec `m = 0,665 kg` et `q = m/4`, la loi utilise les coefficients suivants.

```text
S = maxN × (rpm / maxRPM)²
u = √(S / (q × 75,870806))
base = max(0, S − q × 0,019833 × max(0, z)²)
complément = q × (0,018328 × min(h², 400) − 0,290202 × u × z)
poussée = borne(base + complément, 0, 1,30 × S)
```

Le plafond limite le gain à 30 % avant effet de sol, sillage et dommages. Un moteur arrêté ne fournit aucune poussée. Le freinage axial du châssis conserve son terme linéaire et utilise un coefficient quadratique de `0,665 × 0,023399` au réglage nominal. Au-delà de 15 m/s dans l’axe, le carré de l’excès de vitesse renforce progressivement le freinage. Le terme de translation plafonne à 20 m/s. Ces protections limitent l’extrapolation. Le sillage turbulent en descente, la consommation et le modèle de batterie gardent leurs lois précédentes.

## Contrôle sur les vols TII Racing

Le [jeu de données TII Racing v3.0.0](https://github.com/tii-racing/drone-racing-dataset/releases/tag/v3.0.0) comprend 18 vols pilotés, répartis entre ellipse, huit et circuit TrackRATM. La phase 3 réutilise ces fichiers. Les neuf vols de contrôle ont été réservés pour ce réglage, certains ayant déjà servi aux études précédentes.

| Étape | Ellipse | Huit | Circuit |
|---|---|---|---|
| Ajustement des coefficients | 01p, 02p | 07p, 08p | 13p, 14p |
| Choix de la constante de temps | 03p | 09p | 15p |
| Contrôle après fixation des paramètres | 04p à 06p | 10p à 12p | 16p à 18p |

Le contrôle couvre **637,234 s** sur 1 274,358 s retenues dans les 18 vols. La mesure porte sur l’accélération spécifique dans l’axe des hélices. On calcule une erreur quadratique moyenne sous racine (RMSE) par vol, puis la moyenne des neuf erreurs. Chaque vol a le même poids. Deux variantes intermédiaires isolent les effets de la réponse moteur et des forces aérodynamiques.

| Référence · RMSE en m/s² | Phase 2 | Moteurs seuls | Poussée et traînée seules | Phase 3 |
|---|---:|---:|---:|---:|
| Accéléromètre embarqué | 3,138 | 3,133 | 1,606 | **1,533** |
| Trajectoire optique reconstruite | 3,209 | 3,252 | **2,027** | 2,060 |

**La majeure partie du gain vient des forces aérodynamiques.** Avec ces forces, la réponse moteur affinée améliore l’accord avec l’accéléromètre de 1,606 à 1,533 m/s². Elle dégrade légèrement l’accord avec la trajectoire de 2,027 à 2,060 m/s². À elle seule, elle ne suffit pas à démontrer une amélioration générale. La trajectoire reconstruite progresse sur les neuf vols avec le modèle complet, l’accéléromètre sur sept.

### Par situation de vol

Ici les échantillons de chaque situation sont regroupés avant calcul de la RMSE. Les catégories se recouvrent. Les vitesses correspondent à la norme de la vitesse reconstruite. Les résultats à grande vitesse viennent des trois vols de circuit.

| Situation | Durée | Accéléromètre, phase 2 → 3 | Trajectoire, phase 2 → 3 |
|---|---:|---:|---:|
| Moins de 5 m/s | 284,3 s | 0,761 → 0,770 | 1,003 → 0,959 |
| Au moins 12 m/s | 39,5 s | 11,714 → 2,896 | 10,893 → 5,876 |
| Inclinaison supérieure à 45° | 109,7 s | 7,335 → 3,400 | 6,945 → 4,977 |
| 48 reprises en descente | 19,2 s | 6,562 → 3,399 | 7,492 → 6,446 |

Une reprise correspond à une descente de plus de 1,25 m/s pendant au moins 200 ms, avec une hausse de gaz d’au moins 20 points sur 200 ms commençant pendant la descente. On retient la première hausse par descente et on mesure les 400 ms suivantes sur les échantillons valides. Les 18 vols donnent 96 événements, dont 48 sur quatre vols de contrôle. Les 47 événements de circuit pèsent fortement dans cette mesure. Ces événements ne suffisent pas à caractériser le passage du drone dans son propre sillage.

### Suivi des manches et lacet

Un second essai rejoue les manches dans le simulateur complet à 480 Hz selon le [protocole de phase 2](../v39/README.md#méthode-de-comparaison). Il utilise les courbes TII et 508 fenêtres d’une seconde sur les neuf vols de contrôle. La moyenne par vol de l’erreur de vitesse de rotation passe de **9,49 à 9,59°/s**. La hausse se concentre sur les trois vols de circuit. Elle mérite un essai à la manette avant tout nouvel ajustement des PID.

Sur 864 commandes isolées par version, les trois axes atteignent 90 % de leur consigne. Parmi les 288 essais de roulis, le pic de lacet involontaire diminue dans 215 cas et augmente dans 73, au maximum de 0,153°/s. Son maximum sur la série passe de 13,06 à 10,26°/s. Le plus grand écart de cap de la série augmente de 0,47° à 0,58°.

| Tonneau de référence à droite, commande de 720°/s sur 0,5 s | Phase 2 | Phase 3 |
|---|---:|---:|
| Rotation après relâchement et stabilisation | 358,08° | 357,64° |
| Pic de lacet involontaire | 4,82°/s | 4,48°/s |
| Écart maximal de cap | 0,137° | 0,128° |
| Retour sous 5 % de la consigne | 50 ms | 50 ms |

## Méthode et limites

1. Le [lecteur](../../tools/flight20/rates.py) vérifie les empreintes des CSV, le pas de 2 ms et les rotations. La vitesse provient des positions dérivées et lissées par un noyau gaussien d’écart type 28 ms. Les échantillons retenus sont à plus de 60 cm du sol, avec un résidu de suivi inférieur à 4 mm, une vitesse inférieure à 30 m/s et une accélération spécifique reconstruite inférieure à 65 m/s² en norme.
2. Le [calcul hors ligne](../../tools/flight20/drive.py) transforme chaque commande normalisée en `thrust[i]^0,80 × vbat/22,2`. L’exposant est un choix empirique issu des essais d’ajustement. Cet indicateur commun aux quatre variantes sert uniquement à la comparaison avec les enregistrements. En jeu, le mélangeur et les limites de tension continuent à déterminer les consignes. Les séries TII sont interpolées à 500 Hz. Ce pas ne fixe pas la précision temporelle des commandes d’origine.
3. La première référence est `accel_z` filtré sur 10 ms. La seconde est la dérivée de la vitesse optique, corrigée de la gravité puis projetée selon l’axe haut mesuré. Les prédictions sont filtrées à 10 et 28 ms respectivement. Les horloges restent telles que fournies. Le filtrage centré utilise des échantillons voisins. Les deux références peuvent différer sensiblement pendant les transitoires.
4. Le [banc C++](../../tools/flight20/drive.cpp) traite les quatre commandes séparément et remet les régimes à zéro entre vols. L’ordre physique des moteurs TII n’étant pas établi ici, chaque commande reçoit la vitesse du centre du drone en air calme. Le banc retient l’atténuation moyenne du sillage, sans sa composante oscillante, sans dégâts ni effet de sol. Il estime une force à partir du mouvement enregistré. La trajectoire entière n’est pas prédite en boucle ouverte.
5. Pour chaque constante de 24 à 46 ms par pas de 2 ms, les cinq coefficients sont estimés par moindres carrés non négatifs sur un échantillon valide sur dix. Les résidus de circuit sont divisés par quatre pour équilibrer les échelles. La sélection utilise les forces bornées, les deux références et la moyenne des erreurs au carré des deux groupes, ellipse et huit réunis puis circuit pondéré. Les scores à 38, 40 et 42 ms sont proches. Les 40 ms représentent un compromis effectif. Le programme vérifie les coefficients compilés avant de lire les neuf vols de contrôle.

## Vérifications indépendantes

- [RotorPy, dynamique et forces locales](https://github.com/spencerfolk/rotorpy/blob/40b09697a6a1596d404a67f459941d46a39eedd3/rotorpy/vehicles/multirotor.py#L266-L369). La classe `Multirotor` reçoit la géométrie et les coefficients équivalents. Le [comparateur](../../tools/flight20/check_drive.py) utilise sa dérivée pour contrôler 128 pas collectifs avec intégration exponentielle et sa force axiale pour 512 états. Écarts absolus maximaux de 9,095 × 10⁻¹² tr/min et 2,842 × 10⁻¹⁴ N avant la perte d’avancement et les limites propres au jeu.
- [libfpv, loi d’avancement](https://github.com/hammerill/libfpv/blob/bc376906a0cb136f6ba246015f56c2f83bfaddd2/patches/simitl/0011-rotor-drag-advance-ratio-thrust.patch) et [vent relatif](https://github.com/hammerill/libfpv/blob/bc376906a0cb136f6ba246015f56c2f83bfaddd2/patches/simitl/0017-wind-relative-airspeed.patch). Le test vérifie l’empreinte du correctif 0011 et compile sa fonction de perte de poussée dans un exécutable temporaire séparé. Pour le rotor nominal, l’équivalence mathématique donne un pas de 0,1524 m. Cette valeur ne renseigne pas sur l’hélice réelle de TII. Sur 2 048 cas, l’écart maximal de la poussée restante est de 2,382 × 10⁻⁶ N.
- Le retour à la phase 2 reproduit à l’identique les 115 200 pas du [comparateur](../../tools/flight20/compatibility.cpp) compilé avec la copie des sources antérieure à cette phase. Le modèle actif ne modifie que les 11 520 pas du vol libre Acro. Les résultats JSON des deux premières phases restent identiques. Les 48 tests CTest, 33 tests Python et 18 séquences de visite passent sur processeur. Les [essais Vulkan sur Radeon 780M](../v41/README.md) complètent ces mesures. Le ressenti au manche reste à vérifier.

Ces contrôles numériques portent sur les termes communs aux modèles. Aucun code externe de simulation, fichier de vol ou module Python n’est requis pour jouer.

## Reproduire sur processeur

Depuis la racine du dépôt, avec Python 3.11 ou plus récent, NumPy, SciPy et Matplotlib. Le [manifeste](../../tools/flight20/tii.json) fixe les 18 empreintes SHA-256. Si les fichiers manquent, ajouter `--download` à la commande `drive.py` pour récupérer uniquement les CSV nécessaires par curl, environ 648 Mo de transfert et 2,22 Go décompressés.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4 --target all ikaros_drive_lab ikaros_rates_lab ikaros_fpv_lab ikaros_tour
SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy SDL_RENDER_DRIVER=software ctest --test-dir build --output-on-failure --parallel 4
python3 -B -m unittest discover -s tests -p 'test*780m.py'
build/ikaros_tour --verifier
mkdir -p .work
essai=$(mktemp -d .work/propulsion-XXXXXX)
OPENBLAS_NUM_THREADS=1 python3 -B tools/flight20/drive.py build/ikaros_drive_lab build/ikaros_rates_lab .work/tii-v3 > "$essai/resultats.json"
MPLCONFIGDIR="$essai/mpl" python3 -B tools/flight20/drive_plot.py build/ikaros_drive_lab .work/tii-v3 "$essai/poussee.png"
build/ikaros_rates_lab --pulses-drive > "$essai/manoeuvres.csv"
build/ikaros_fpv_lab --trace-phase2 > "$essai/phase2.csv"
build/ikaros_fpv_lab --trace-phase3 > "$essai/phase3.csv"
```

Pour la comparaison externe, préparer les deux copies aux révisions indiquées dans [les instructions de la phase 1](../v38/README.md#références-externes), dans le même dossier temporaire `essai`. Les dépendances de RotorPy doivent être disponibles.

```sh
PYTHONPATH="$essai/rotorpy" python3 -B tools/flight20/check_drive.py build/ikaros_drive_lab "$essai/libfpv"
```

Pour comparer les anciens états de vol avec la phase 3 désactivée, compiler `tools/flight20/compatibility.cpp` une fois avec les en-têtes de phase 2 et une fois avec ceux de cette version et `-DIKAROS_PHASE_TWO`, sur les mêmes cartes.

## Données et attribution

[TII Racing, Race Against the Machine v3.0.0](https://github.com/tii-racing/drone-racing-dataset/releases/tag/v3.0.0), [format des vols pilotés](https://github.com/tii-racing/drone-racing-dataset/tree/df4a2e11c46980d48afdc9aa76ef4faa673f5928) et [article de Michael Bosello et coll.](https://arxiv.org/abs/2311.02667). Les données sont sous [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). IKAROS a sélectionné, filtré, transformé et agrégé les séries et reproduit 1,4 s d’accéléromètre filtré et recentré dans le temps sur le vol 17p. Les CSV bruts restent hors du dépôt. Voir les [crédits](../../CREDITS.md).
