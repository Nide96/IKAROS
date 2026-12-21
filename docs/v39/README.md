# IKAROS 0.20 · Phase 2 du vol libre Acro

[Retour au jeu](../../README.md) · [Phase 1 et traînée des rotors](../v38/README.md) · [Résultats chiffrés](resultats.json) · [Contrôleur](../../src/sim.hpp) · 21 décembre 2026

**Le drone suit mieux le mouvement du manche et garde mieux son cap pendant le tonneau de référence.** Une commande de roulis à droite de 720°/s pendant une demi-seconde produit une rotation de 358,1° contre 345,5° en phase 1, mesurée une demi-seconde après le relâchement. Le cap s’écarte au maximum de 0,14° contre 1,67°. Le jeu ne remet pas le drone à l’horizontale en Acro.

![Comparaison au gyroscope du vol 17p et réduction du lacet involontaire au cours du tonneau simulé.](reponse.png)

En haut, la première fenêtre retenue du vol 17p où le gyroscope dépasse 600°/s en roulis pendant la partie évaluée. La seconde simulation se rapproche du signal enregistré. Un retard reste visible au début et à la fin de la rotation. En bas, une commande isolée dans IKAROS, avec le manche de lacet au neutre. Il s’agit de deux expériences différentes.

## Essayer les réglages

Lancer `./jouer.sh`, choisir **Vol**, le **Val d’Or** et **3** pour préparer le profil Acro en FPV. Pour comparer les deux contrôleurs, garder le même châssis, le même vent, la même caméra et la même courbe de manches. Reprendre le même passage au-dessus du lac dans les deux sens. La comparaison chiffrée ci-dessous utilise une commande automatisée.

Après avoir modifié [flight.cfg](../../flight.cfg), relancer le jeu. Pour isoler le PID sur les sources actuelles, régler `acro_drive = 0` afin de retrouver les moteurs de cette phase. La [phase 3](../v40/README.md) modifie leur réponse et la poussée. Le PID de phase 2 reste actif par défaut. Les réglages de manche habituels restent sélectionnés.

| Réglage | Effet en vol libre Acro |
|---|---|
| `acro_pid = 1` | Contrôleur de phase 2 et compensation du lacet par les moteurs |
| `acro_pid = 0` | Contrôleur de phase 1. Garder la même valeur de `acro_tii` pour isoler l’effet du contrôleur |
| `acro_tii = 0` | Profil habituel du périphérique et du châssis |
| `acro_tii = 1` | Courbes issues de l’ellipse et du huit |
| `acro_tii = 2` | Courbes issues du circuit TrackRATM |
| `acro_aero = 0` | Retour à la physique 0.19, désactivation des deux nouveautés de la phase 2 |

Les valeurs individuelles de vitesse maximale et d’expo ont priorité sur les préréglages TII, axe par axe. Dans l’outil de profil Acro, réinitialiser seulement les lignes concernées pour retrouver les valeurs par défaut. Le réglage TII ne réécrit pas le profil enregistré. Les gaz, la caméra, l’inversion des axes et la calibration matérielle restent indépendants. Les moteurs graphiques OpenGL et Vulkan utilisent le même contrôleur. Les autres modes de vol, l’école et le défi Rivoli gardent leur fonctionnement.

| Courbe | Roulis | Tangage | Lacet |
|---|---:|---:|---:|
| TII 1 · vitesse maximale | 379°/s | 358°/s | 376°/s |
| TII 1 · expo | 66 % | 64 % | 67 % |
| TII 2 · vitesse maximale | 708°/s | 487°/s | 434°/s |
| TII 2 · expo | 72 % | 51 % | 51 % |

Ces préréglages reproduisent une relation observée entre la radio et le gyroscope. Les vitesses à pleine course sont extrapolées lorsque le pilote n’a utilisé qu’une partie du manche. La [sauvegarde Betaflight de TII](https://github.com/tii-racing/drone-racing-dataset/blob/df4a2e11c46980d48afdc9aa76ef4faa673f5928/quadrotor/BTFL_cli_backup.txt) contient plusieurs profils. Elle ne permet pas à elle seule d’attribuer un réglage à chacun des douze vols. Les gains sont propres au simulateur IKAROS.

## Mesures sur douze nouveaux vols TII Racing

Le [jeu de données v3.0.0](https://github.com/tii-racing/drone-racing-dataset/releases/tag/v3.0.0) fournit les commandes radio et le gyroscope en séries synchronisées à 500 Hz. Aucun de ces douze vols n’a servi au réglage de la traînée de la phase 1.

| Usage | Ellipse | Huit | Circuit | Fenêtres de 1 s |
|---|---|---|---|---:|
| Ajustement des courbes et premiers réglages | 02p | 08p | 14p | 166 |
| Comparaison des variantes du contrôleur | 03p | 09p | 15p | 174 |
| Contrôle après choix des réglages | 04p, 05p | 11p, 12p | 17p, 18p | 341 |

### Erreur de vitesse de rotation

L’erreur est la racine de la moyenne des écarts au carré (RMSE), en degrés par seconde, par rapport aux trois axes du gyroscope. Les deux contrôleurs reçoivent **les mêmes entrées et les mêmes courbes TII**. La ligne finale donne le même poids à chacun des six vols. La mesure porte sur le contrôleur complet de phase 2, compensation du lacet comprise.

| Vol | Fenêtres | Phase 1 | Phase 2 | Lors des inversions, phase 1 → 2 |
|---|---:|---:|---:|---:|
| 04p · Ellipse | 86 | 6,46 | 2,97 | 13,92 → 7,46 |
| 05p · Ellipse | 62 | 8,37 | 3,51 | 12,89 → 4,97 |
| 11p · Huit | 82 | 4,99 | 1,95 | 10,97 → 3,32 |
| 12p · Huit | 66 | 4,10 | 1,57 | 12,59 → 2,20 |
| 17p · Circuit | 21 | 52,47 | 23,72 | 134,01 → 68,68 |
| 18p · Circuit | 24 | 45,97 | 20,60 | 189,51 → 92,00 |
| **Moyenne des six vols** | **341 au total** | **20,39** | **9,06** | |

La baisse de **55,6 %** concerne cette erreur de vitesse de rotation. Chaque axe progresse sur chacun des six vols. Les passages rapides du circuit restent les plus difficiles. Pour qualifier une inversion, le manche doit avoir changé de signe sur 100 ms avec une différence absolue d’au moins 0,30 sur l’échelle de −1 à +1. Plusieurs échantillons peuvent appartenir à la même inversion.

### Méthode de comparaison

1. Le [script Python](../../tools/flight20/rates.py) contrôle les empreintes des CSV, le pas de temps et les rotations. Les canaux radio sont centrés en 1 500, divisés par 500 puis bornés entre −1 et +1. Les signes positifs correspondent au roulis à droite, au nez vers le bas et au lacet à droite. Les valeurs du gyroscope sont converties de radians en degrés par seconde.
2. Sur les vols d’ajustement, une régression par moindres carrés à coefficients non négatifs estime, par axe, `a × x + b × x³` en fonction du manche `x`. La vitesse limite vaut `a + b` et l’expo vaut `b / (a + b)`. Les résultats sont arrondis au degré par seconde et au point de pourcentage. Le script contrôle leur concordance avec les valeurs du jeu. Aucun décalage temporel n’est optimisé pour le score.
3. Le calcul conserve des secondes entières consécutives sans recouvrement, avec une hauteur supérieure à 60 cm, un résidu de suivi inférieur à 4 mm et une vitesse inférieure à 30 m/s sur toute la fenêtre. La vitesse initiale est dérivée des positions et lissée par un noyau gaussien centré d’écart type 28 ms. Ce traitement hors ligne utilise des positions voisines.
4. Le [programme C++](../../tools/flight20/rates.cpp) initialise l’orientation, la vitesse linéaire et le gyroscope au début de chaque seconde. Le repère avant, gauche, haut devient droite, haut, arrière. Le vol repart à 100 m au-dessus du niveau du lac, sans vent, avec le châssis de référence. Les quatre moteurs sont initialisés au même régime estimé à partir des gaz. Une correspondance linéaire par morceaux associe 25 % des gaz enregistrés au stationnaire du jeu et conserve les deux extrémités. Cette approximation est propre au banc d’essai.
5. Les deux simulations exécutent `Flight::tick` à 480 Hz. Chaque pas reçoit la commande la plus récente déjà disponible dans le CSV. Le gyroscope de référence est interpolé à la fin du pas pour le calcul de l’erreur. Aucune mesure de rotation, de vitesse ou de pose n’est réinjectée après l’initialisation. On retire les 60 premiers pas, soit 125 ms, pour limiter l’effet de l’état initial inconnu des moteurs. Les 420 pas restants sont évalués sur les trois axes.

Ce protocole teste les rotations sur des segments courts. Il ne valide pas la trajectoire intégrale du drone, l’identité du matériel, la latence de la manette jusqu’à l’écran ou le comportement sur un nouveau type de circuit. En particulier, les canaux radio enregistrés ne passent pas par la zone morte et les réglages matériels d’une manette SDL.

## Lacet parasite et réglage du PID

En roulis, les hélices de gauche et de droite tournent à des vitesses différentes. En translation, la force de traînée dépend du régime de chaque moteur. Cette répartition produit un couple de lacet. Sur une copie de contrôle du simulateur de phase 1, supprimer uniquement le couple calculé par [le modèle aérodynamique](../../src/acro_air.hpp), en conservant ses forces, ramène le pic de lacet du tonneau de référence sous 10⁻¹²°/s dans les deux sens. Ce diagnostic isole la cause dans le simulateur. La valeur de ce couple sur un drone réel reste à vérifier.

La version jouable conserve le couple. Le [contrôleur](../../src/sim.hpp) effectue un premier mixage, estime le couple de traînée dû à la translation avec les régimes commandés, puis demande aux moteurs de compenser la moitié de cette estimation. Cette correction est limitée à 20 % du couple de lacet disponible. La vitesse de rotation est exclue de l’estimation pour conserver l’amortissement naturel du lacet. Le second mixage respecte la tension de batterie, les limites des moteurs et leur temps de réponse.

Les essais de réglage ont comparé le suivi du gyroscope, le délai de montée, le dépassement de la consigne et les mouvements sur les axes non commandés. Une correction plus forte réduisait davantage le lacet mais augmentait le tangage. Les paramètres retenus constituent un compromis pour les quatre configurations de drone du jeu.

| Réglage effectif par rapport aux gains de base | Roulis et tangage | Lacet |
|---|---:|---:|
| Proportionnel et intégral | × 10 | × 6 |
| Dérivé sur la vitesse mesurée | × 12,5 | × 12 |
| Constante de temps du filtre dérivé | 2 ms | 2 ms |

Le filtre reprend la vitesse de rotation courante à l’entrée en Acro pour éviter un à-coup. Les demandes de couple en roulis et tangage sont plafonnées à 90 % de leur maximum par axe pour réserver une marge au lacet. Une inertie inférieure à celle du profil Racing ou des moteurs plus rapides réduisent les multiplicateurs. Les réglages de base de l’atelier restent enregistrés sans modification.

### Tonneau de référence au-dessus du lac

Départ à plat, 13 m/s vers l’avant et 4 m/s vers la droite. Une seconde sans commande, puis 500 ms de roulis à 720°/s et 500 ms après relâchement. Aucun vent. Les gaz sont compensés au centre. Les pics sont donnés en valeur absolue. La vitesse de lacet est mesurée dans les axes du drone. L’écart de cap est l’angle de la projection horizontale du nez dans le monde.

| Mesure | Droite, phase 1 → 2 | Gauche, phase 1 → 2 |
|---|---:|---:|
| Pic de lacet involontaire | 20,52 → 4,82°/s | 19,14 → 4,43°/s |
| Écart maximal de cap | 1,67 → 0,14° | 1,55 → 0,10° |
| Pic de tangage involontaire | 10,49 → 7,64°/s | 9,41 → 8,02°/s |
| Temps pour atteindre 90 % de la consigne | 58,3 → 47,9 ms | 58,3 → 47,9 ms |
| Retour durable sous 5 % après relâchement | 118,8 → 50,0 ms | 118,8 → 50,0 ms |
| Rotation totale en roulis | 345,5 → 358,1° | 345,7 → 358,1° |

### Cas moins favorables

Le banc balaie 864 commandes par version. Il combine quatre vitesses initiales, trois positions de gaz, quatre configurations de drone, trois axes, trois vitesses demandées (360, 720 et 950°/s) et deux sens. Les 288 commandes de roulis incluent aussi des rotations partielles ou supérieures à un tour.

- **Lacet**. Le pic baisse dans 265 essais sur 288, dont les 216 essais en translation. Les 23 hausses partent toutes du stationnaire. La plus forte atteint +0,77°/s. Au départ du stationnaire, la médiane des pics baisse de 0,74 à 0,37°/s.
- **Tangage**. Le pic baisse dans 194 cas et augmente dans 94. La hausse maximale atteint +5,36°/s. Le cas le plus défavorable démarre à 25 m/s vers l’avant sur le profil Racing. Cette vitesse dépasse le domaine d’ajustement de la traînée de phase 1.
- **Cap**. L’écart maximal sur les 288 commandes passe de 5,01 à 0,47°. La médiane passe de 1,51 à 0,13°.
- **Commandes volontaires**. Les 864 essais de phase 2 atteignent 90 % de la vitesse demandée et reviennent durablement sous 5 % dans les 500 ms après relâchement. Pour les 288 commandes de lacet, le pic se situe entre 98,4 et 102,6 % de la consigne.

## Reproduire sur processeur

Depuis la racine du projet, avec les [dépendances de compilation](../../README.md#compiler-le-jeu), Python 3.11 ou plus récent, NumPy et SciPy. Matplotlib sert uniquement au graphique. Ces vérifications ne lancent aucun rendu du jeu.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4 --target acro_rates_test acro_air_test ikaros_fpv_lab ikaros_rates_lab
ctest --test-dir build --output-on-failure -R '^acro_(air|rates)$'
mkdir -p .work
essai=$(mktemp -d .work/acro-pid-XXXXXX)
build/ikaros_rates_lab --pulses > "$essai/manoeuvres.csv"
build/ikaros_fpv_lab --trace-phase1 > "$essai/phase1.csv"
build/ikaros_fpv_lab --trace-phase2 > "$essai/phase2.csv"
```

Le dossier `.work/tii-v3` peut contenir les douze fichiers déjà vérifiés. Avec `--download`, le script utilise curl pour obtenir uniquement les CSV manquants de la version 3, soit environ 429 Mo de transfert et 1,48 Go décompressés pour les douze fichiers. Le [manifeste](../../tools/flight20/tii.json) fixe les empreintes des dix-huit fichiers des deux phases. Retirer `--download` pour interdire tout accès au réseau.

```sh
OPENBLAS_NUM_THREADS=1 python3 -B tools/flight20/rates.py build/ikaros_rates_lab .work/tii-v3 --download > "$essai/resultats.json"
MPLCONFIGDIR="$essai/mpl" python3 -B tools/flight20/rate_plot.py build/ikaros_rates_lab build/ikaros_fpv_lab .work/tii-v3 "$essai/resultats.json" "$essai/reponse.png"
```

La colonne `phase` des manœuvres vaut 0 pour la 0.19, 1 pour la 0.20 initiale et 2 pour le contrôleur de phase 2. Pour reproduire le diagnostic du couple sur une copie de test uniquement, les commandes suivantes écrivent dans le répertoire temporaire.

```sh
sed 's/bodyTorque += load.moment;/\/\/ Diagnostic hors ligne/' src/sim.hpp > "$essai/sim.hpp"
c++ -O2 -std=c++20 -I"$essai" -Isrc tools/flight20/rates.cpp -lz -pthread -o "$essai/sans-couple"
"$essai/sans-couple" --pulses > "$essai/diagnostic.csv"
grep -E '^1,0,0,720,(-1|1),13,0,' "$essai/diagnostic.csv"
```

Le [test de non-régression](../../tests/acro_rates.cpp) vérifie notamment les deux sens du tonneau, les inversions sur les trois axes, les limites des moteurs et les préférences du pilote. Le [comparateur de versions](../../tools/flight20/compatibility.cpp) accepte `-DIKAROS_PHASE_ONE` pour neutraliser le nouveau contrôleur et `-DIKAROS_020` pour revenir à la 0.19. Les sorties de 115 200 pas par comparaison sont identiques aux sources locales sauvegardées correspondantes. Les 47 tests CTest et 33 tests Python ont réussi. L’essai réel à la manette et la mesure graphique sur Radeon 780M restent à faire.

## Sources

[TII Racing, Race Against the Machine v3.0.0](https://github.com/tii-racing/drone-racing-dataset/releases/tag/v3.0.0), données sous [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). IKAROS a sélectionné douze vols, transformé leurs repères et cadences, ajusté des courbes et calculé des statistiques. Le graphique inclut 875 ms du signal du gyroscope du vol 17p. Voir [le format des séries synchronisées](https://github.com/tii-racing/drone-racing-dataset/tree/df4a2e11c46980d48afdc9aa76ef4faa673f5928), les articles de Michael Bosello et coll. sur [le jeu de données](https://doi.org/10.1109/LRA.2024.3371288) et [l’extension de course](https://doi.org/10.1109/LRA.2026.3653405), ainsi que les [crédits du projet](../../CREDITS.md).
