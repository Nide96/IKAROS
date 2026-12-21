# IKAROS 0.20 · Phase 5 du vol libre Acro

[Retour au jeu](../../README.md) · [Phase 4](../v42/README.md) · [Mesures TII et commandes isolées](resultats.json) · [Trajectoires au lac](figures.csv) · [Rendu sur la 780M](vols.csv)

**Le pic médian de lacet baisse de 26,1 % sur 96 tonneaux simulés.** Le drone conserve le même temps médian de réponse au manche. Sur les passages rapides en roulis des pilotes TII, l’écart de lacet au gyroscope diminue de 6,03 %.

**En descente rapide, le drone traverse progressivement son propre sillage.** Sur 8 830 échantillons TII, le modèle réduit l’erreur d’accélération de 2,36 % face à l’accéléromètre et de 0,44 % face au suivi optique. Les deux références divergent en présence d’un sillage marqué.

## Essayer les deux réglages

Dans l’onglet **Vol**, appuyer sur **3**. Choisir le Val d’Or, le châssis École et une météo sans vent. Dans le simulateur, prendre de l’altitude puis descendre presque à la verticale. À la reprise des gaz, le sillage se dissipe sur plusieurs pas de simulation. Refaire la descente avec de la vitesse vers l’avant pour sentir la différence. Pour observer le lacet, exécuter un tonneau devant un repère en gardant le manche de lacet centré.

Les deux options de [flight.cfg](../../flight.cfg) sont actives par défaut sur les moteurs graphiques Vulkan et OpenGL. Quitter et relancer le jeu après une modification. Conserver `acro_aero`, `acro_pid`, `acro_drive` et `acro_lift` à 1. La phase 5 concerne l’Acro libre en batterie illimitée, hors défi Rivoli.

| Comportement | `acro_wash` | `acro_roll` |
|---|---:|---:|
| Phase 5 | 1 | 1 |
| Sillage seul | 1 | 0 |
| Correction du tonneau seule | 0 | 1 |
| Retour à la phase 4 | 0 | 0 |

## Descentes et reprises de gaz

En phase 4, la perte de poussée suivait instantanément le flux d’air. Le [modèle de phase 5](../../src/acro_drive.hpp) conserve une mémoire du sillage. La vitesse relative au vent est projetée sur l’axe des rotors et dans leur plan. Un drone incliné peut perdre de l’altitude tout en sortant de son propre sillage.

- La cible monte progressivement entre 1,25 et 4,70 m/s de descente axiale. La translation la réduit entre 1,20 et 6 m/s dans le plan des rotors.
- À chaque pas de durée `dt` en secondes, le niveau se rapproche de la cible d’une fraction `1 − exp(−dt / 0,040)`. Il couvre environ 63 % d’un écart constant en 40 ms. Il est réinitialisé à l’atterrissage et au changement de mode.
- La composante moyenne de perte de poussée atteint 15 % à sillage maximal contre 10,5 % avant. Les oscillations propres aux quatre hélices sont conservées. Elles ne sont pas identifiées par les enregistrements.

### Ce que montrent les enregistrements

Le [banc de phase 5](../../tools/flight20/wake.py) relit les 18 vols pilotés à 500 Hz de [TII Racing, Race Against the Machine v3](https://github.com/tii-racing/drone-racing-dataset/releases/tag/v3.0.0), sous [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Les CSV sont vérifiés par rapport au [manifeste](../../tools/flight20/tii.json). Les tableaux et les graphiques sont des transformations et des simulations IKAROS.

Le découpage des 637 179 échantillons valides suit celui de la [phase 3](../v40/README.md). Les vols 01, 02, 07, 08, 13 et 14 servent à l’ajustement, les vols 03, 09 et 15 à la sélection. Les neuf autres servent au contrôle. Ils ont déjà servi aux études des phases précédentes. Les échantillons successifs d’un même vol sont corrélés.

Une descente rapide correspond ici à une vitesse verticale dans le monde inférieure à −3 m/s. Seuls les vols 13 et 14 en fournissent à l’ajustement et seul le 15 à la sélection. Pour chaque constante de temps de 20, 40, 60, 80 et 120 ms, on minimise l’erreur quadratique cumulée de l’accélération axiale par rapport à l’accéléromètre et à la trajectoire optique. La perte est bornée entre 0 et 15 %. Le premier délai qui réduit les deux erreurs sur le vol de sélection est 40 ms. Sans borne, le calcul donnerait une perte de 34,28 % pour ce délai. La limite de 15 % est un choix de modélisation pour contenir l’effet en dehors des conditions observées.

Les vitesses de rotation des hélices sont estimées à partir des commandes et de la tension. Le calcul indépendant en Python et le [banc C++](../../tools/flight20/drive.cpp) vérifient la force moyenne à 10⁻¹⁰ m/s² près. Les comparaisons excluent les fluctuations de chaque hélice, les dégâts et l’effet de sol. Les deux références gardent les filtres de la phase 3. Les nombres ci-dessous sont les racines des erreurs quadratiques moyennes, en m/s², calculées sur les échantillons regroupés des neuf vols de contrôle.

| Situation | Échantillons | Vols | Accéléromètre, 4 → 5 | Trajectoire optique, 4 → 5 |
|---|---:|---:|---:|---:|
| Tous | 318 617 | 9 | 1,539 → 1,531 | 2,187 → 2,186 |
| Descentes rapides | 8 830 | 3 | 5,356 → 5,230 | 5,579 → 5,554 |
| 48 reprises de gaz en descente | 9 580 | 4 | 3,611 → 3,592 | 6,585 → 6,577 |
| Descentes rapides avec une perte estimée supérieure à 1 % en phase 4 | 1 220 | 3 | 9,022 → 8,747 | 3,752 → 3,856 |
| Descente axiale supérieure à 3 m/s et translation inférieure à 6 m/s | 4 068 | 7 | 7,275 → 7,248 | 3,976 → 4,051 |

**L’amélioration dépend de la référence.** Sur les descentes rapides, le gain atteint 2,36 % pour l’accéléromètre et 0,44 % pour le suivi optique. Dans le sous-ensemble à sillage marqué, l’erreur optique augmente de 2,76 %. En pondérant les neuf vols à égalité, l’erreur optique globale passe de 2,06663 à 2,06746 m/s². Seuls 59 échantillons d’un seul vol combinent une descente rapide et une inclinaison maximale de 15°. La chute verticale du simulateur reste une extrapolation.

## Tonneaux et lacet

Le [contrôleur](../../src/sim.hpp) compare la rotation demandée et la rotation mesurée. Il agit sur le couple transmis au mélangeur et conserve les limites de chaque moteur. Il ne remet ni le cap ni la vitesse de lacet à zéro.

En phase 4, l’anticipation du couple de traînée reposait sur le régime demandé. Pendant un tonneau, le régime réel met du temps à le rejoindre. En freinage, l’écart entre les deux peut même changer de signe. La phase 5 utilise le régime simulé de chaque moteur pour corriger cette anticipation.

- La correction entre progressivement en jeu entre 2 et 5 rad/s de roulis, selon la plus grande vitesse entre la consigne et le gyroscope. Elle s’efface si la consigne de lacet s’écarte du centre, entre 0,10 et 0,60 rad/s.
- À pleine correction, la compensation vaut la moitié du couple calculé sur les régimes demandés, diminuée du quart du couple calculé sur les régimes actuels. La réserve de couple et les limites du mélangeur restent identiques. La composante proportionnelle du lacet est doublée et l’amortissement sur le gyroscope augmente de 50 %. L’intégrale reste inchangée.
- À manche de tangage centré, le contrôleur renforce de 75 % les composantes proportionnelle et dérivée du tangage. Après le freinage du roulis, ce renfort décroît avec une constante de 30 ms. Il cède la main en cas de consigne volontaire de tangage ou de lacet.

Le réglage a été exploré sur les vols de circuit 13 et 14 puis vérifié sur le 15, ainsi que sur les commandes isolées. Les comparaisons ont porté sur la traînée des rotors, les gains de lacet et l’amortissement du tangage. Après une première mesure sur la 780M, le freinage a été affiné sur les tonneaux simulés. Le premier réglage donnait un pic de tangage de 14,25°/s sur les tonneaux complets, contre 11,42°/s en phase 4. Le maintien de 30 ms est le plus court délai testé qui réduit le pic de tangage dans les 96 cas avec le renfort de 75 %. La relecture des neuf vols de contrôle a ensuite été répétée. Ce sont donc des contrôles de régression sur des données connues.

### Comparaison au gyroscope TII

Le [banc de rotation](../../tools/flight20/rates.cpp) rejoue les manches dans le simulateur pendant une seconde à partir de la vitesse, de l’attitude et du gyroscope mesurés. Les commandes à 500 Hz sont maintenues jusqu’au prochain échantillon et le gyroscope de référence est interpolé à 480 Hz. Les 125 premières millisecondes de chaque fenêtre sont exclues du score, comme en [phase 2](../v39/README.md).

Sur les neuf vols de contrôle, on dispose de 508 fenêtres. Le critère de roulis rapide utilise le gyroscope réel, au moins 300°/s en valeur absolue, et un manche de lacet à moins de 5 % du centre, bornes incluses. Il reste 560 instants sur trois vols de circuit, sans garantie de tonneaux complets.

| Erreur de suivi du gyroscope | Phase 4 | Phase 5 |
|---|---:|---:|
| Lacet pendant ces roulis rapides | 11,185°/s | 10,511°/s |
| Lacet sur les 213 360 instants évalués | 3,637°/s | 3,614°/s |
| Lacet avec une commande volontaire supérieure à 25 % | 4,965°/s | 4,965°/s |
| Trois axes, moyenne des neuf vols à poids égal | 9,478°/s | 9,487°/s |

L’écart de lacet au gyroscope baisse de 6,03 % dans les passages sélectionnés. La moyenne sur les trois axes augmente de 0,009°/s. Pour mesurer le lacet involontaire lui-même, le test suivant impose des manches de lacet et de tangage exactement au neutre.

### Détail des trois vols de contrôle concernés

Chaque colonne donne la variation de l’erreur entre les phases 4 et 5. Une valeur négative indique une amélioration. L’erreur de lacet et celle de l’accéléromètre diminuent sur les trois vols. Le suivi optique donne un résultat pratiquement inchangé sur le vol 16. Les instants de descente et ceux de roulis sont sélectionnés indépendamment.

| Vol TII | Échantillons en descente rapide | Accéléromètre | Suivi optique | Instants de roulis rapide à lacet centré | Gyroscope en lacet |
|---|---:|---:|---:|---:|---:|
| 16 | 2 962 | −2,62 % | +0,007 % | 157 | −3,90 % |
| 17 | 2 517 | −2,80 % | −1,15 % | 178 | −9,03 % |
| 18 | 3 351 | −2,11 % | −0,66 % | 225 | −5,35 % |

### Tonneaux simulés à commandes identiques

Le banc balaie quatre châssis, deux sens, quatre vitesses initiales, trois commandes de gaz et trois vitesses de rotation. Sur les 288 commandes de roulis, 96 visent un tour entier à 720°/s pendant une demi-seconde. Les autres demandent 180° ou 475°. Le pic de lacet est mesuré pendant le roulis et pendant la demi-seconde suivant le relâchement. La dérive du cap mesure l’écart maximal de la direction horizontale du nez.

| Sur les 96 tonneaux complets | Phase 4 | Phase 5 |
|---|---:|---:|
| Pic médian de lacet | 4,09°/s | 3,02°/s |
| Pire pic de lacet | 8,48°/s | 6,19°/s |
| Pire pic de tangage | 11,42°/s | 10,45°/s |
| Pire dérive du cap | 0,211° | 0,165° |
| Temps médian pour atteindre 90 % de la consigne | 43,75 ms | 43,75 ms |
| Temps médian de stabilisation | 47,92 ms | 47,92 ms |

Les pics de lacet et de tangage diminuent sur **96 tonneaux sur 96**. L’angle parcouru en phase 5 se situe entre 355,70° et 360,64°. Le cap s’améliore dans 94 cas et se dégrade de 0,0035° au plus dans les deux autres. Il faut un pas supplémentaire, soit 2,08 ms, pour atteindre 90 % de la consigne dans 12 cas. Sur les 288 commandes de roulis, le pire pic de lacet passe de 11,62 à 8,28°/s. On compte 264 améliorations et 24 égalités à 10⁻⁹ près. Les 864 commandes isolées des trois axes atteignent 90 % de leur consigne et se stabilisent dans le temps imparti.

## Du banc d’essai au vol au-dessus du lac

Les [sept figures](../../src/acro_course.hpp) sont pilotées par des commandes de manches à 480 Hz. Deux nouvelles figures isolent les effets recherchés. Les [traces du Val d’Or](figures.csv) retiennent une position et une vitesse signée tous les huit pas, soit 60 valeurs par seconde simulée. Les pics cumulés de vitesse sont calculés sur les huit pas. Le niveau du sillage est normalisé entre 0 et 100 %. À 100 %, la composante moyenne de perte en phase 5 vaut 15 %.

![Dissipation du sillage à la reprise des gaz et vitesse de lacet pendant le tonneau gauche](acro.png)

Pour la descente verticale, le drone part à 31 m avec une vitesse de 4 m/s vers le bas. La commande de gaz passe de −0,90 à +0,62 après 0,90 s, puis revient au centre à 1,50 s. À 1,25 s, il reste 35,1 % du sillage en phase 5. Il avait déjà disparu en phase 4.

| Mesure au lac | Phase 4 | Phase 5 |
|---|---:|---:|
| Altitude minimale relevée en descente verticale | 22,16 m | 21,99 m |
| Vitesse maximale de remontée | 8,50 m/s | 7,81 m/s |
| Pic de lacet pendant cette descente et sa reprise | 4,58°/s | 4,69°/s |
| Pic de lacet en tonneau droit, départ à 13 m/s vers l’avant | 4,22°/s | 3,09°/s |
| Pic de lacet en tonneau gauche à gaz réduits, départ à 25 m/s vers l’avant | 8,21°/s | 5,81°/s |

À commandes égales, il faut compter 16,5 cm de chute supplémentaire lors de la reprise verticale. Le pic de lacet augmente légèrement sur cette figure. Une vitesse initiale de 12 m/s vers l’avant suffit à éviter le sillage sur la descente témoin. Le point bas reste à 22,43 m. Le slalom à 18 m/s se termine toujours à 9,83 m. Pour les deux tonneaux, la vitesse initiale latérale vaut 4 m/s et le manche de lacet reste centré.

## Mesure sur Radeon 780M

Le [relais du ThinkPad](../v16/relais-780m.md) contrôle le périphérique choisi par le jeu au démarrage puis dans chaque rapport. La cible Vulkan hors écran mesure 1 920 × 1 200, avec MSAA 4× et anticrénelage temporel. Chaque image attend la fin du travail GPU. Le profil Moyen limite le débit à 60 images/s et adapte brièvement la définition interne à Paris pendant le flip. Le profil Standard fonctionne sans limite de débit. Le test ne mesure ni la présentation à l’écran ni la latence de la manette.

Sur chaque carte, le jeu exécute les sept figures dans l’ordre des phases **4, 5, 5, 4**, soit 2 160 images par phase. Les cinq figures précédentes représentent 780 images par passage. La descente verticale en ajoute 180 et le tonneau gauche 120. Le témoin parisien en Moyen ajoute quatre flips de 120 images, tous en phase 4, avec l’adaptation graphique successivement désactivée, activée, activée et désactivée.

### Résultats sur les trois cartes

Le GPU sélectionné au démarrage et confirmé par les six rapports est `AMD Radeon 780M Graphics (RADV PHOENIX)`, pilote RADV sous Wayland. Les deux demandes du relais portent les identifiants `d0a8f754ec79ddea1e4d094d` en Moyen et `8242ab574199f126b03ca0c5` en Standard. Leurs empreintes de sources concordent. Les mesures du premier réglage de tangage sont exclues.

Le [bilan par figure](vols.csv) inclut la synchronisation finale de chaque figure. Le P99 est le 99ᵉ centile des intervalles. Le « 1 % bas » est le débit calculé sur les 1 % d’images les plus lentes, arrondies à l’entier inférieur. La dernière colonne indique la durée médiane des huit pas de physique sur processeur par image. Les flèches comparent la phase 4 à la phase 5. Les valeurs seules concernent la phase 5.

| Profil | Carte | FPS moyens, 4 → 5 | 1 % bas, FPS | P99, ms | Max, ms | Images > 20,83 ms | Physique, µs, 4 → 5 |
|---|---|---:|---:|---:|---:|---:|---:|
| Moyen | Val d’Or | 59,98 → 59,98 | 58,32 | 16,69 | 19,57 | 0 | 15,7 → 15,8 |
| Moyen | Perth | 59,98 → 59,98 | 58,96 | 16,68 | 18,96 | 0 | 23,6 → 23,0 |
| Moyen | Paris | 59,99 → 59,99 | 59,62 | 16,69 | 17,56 | 0 | 27,3 → 28,2 |
| Standard | Val d’Or | 105,42 → 105,85 | 88,34 | 10,65 | 12,87 | 0 | 27,4 → 26,7 |
| Standard | Perth | 98,50 → 97,16 | 79,71 | 12,31 | 13,02 | 0 | 47,9 → 50,5 |
| Standard | Paris | 91,68 → 91,96 | 71,31 | 13,72 | 14,64 | 0 | 59,2 → 60,1 |

Les **26 400 images mesurées** comprennent 12 960 images de chaque phase et 480 images témoins. Chacune concorde avec la simulation sur processeur sur les 15 grandeurs contrôlées, à 10⁻⁵ près en valeur absolue. Aucune des 25 920 images des parcours principaux ne dépasse 20,83 ms. En Standard, la moyenne baisse de 1,34 FPS à Perth et progresse légèrement ailleurs. Deux répétitions par phase ne permettent pas d’attribuer ces petits écarts à une modification de la physique.

### Profil Moyen à 60 images par seconde

Les 6 480 images de phase 5 restent sous 20,83 ms sur les trois cartes. À Paris, les intervalles maximaux des deux répétitions atteignent 16,68 ms pour la descente verticale, 16,72 ms pour le tonneau gauche et 17,56 ms pour le flip.

Les [quatre flips témoins](flips.csv) isolent l’effet de l’adaptation graphique introduite en phase 4. La physique et la direction de la caméra sont identiques à chaque instant des quatre passages. Sans adaptation, 8 images sur 240 dépassent 20,83 ms, avec un maximum de 27,81 ms. Avec adaptation, aucune sur 240 ne dépasse le seuil, avec un maximum de 17,62 ms. La courbe retient le pire intervalle des deux répétitions à chaque instant.

![Intervalles mesurés pendant les flips témoins de phase 4 à Paris](flips.png)

## Vérifier et reproduire

Les 49 tests fonctionnels sur processeur, les 43 contrôles du protocole de mesure et les 18 séquences de la visite guidée passent. Le [test de rotation](../../tests/acro_rates.cpp) vérifie les deux sens de tonneau à 25 m/s sur les quatre châssis, y compris le freinage après relâchement. Il vérifie également que la correction s’efface en virage volontaire.

Le [test de compatibilité](../../tools/flight20/compatibility.cpp) compare les états sur les trois cartes, quatre châssis, cinq modes et deux conditions de vol. Désactiver les deux options reproduit à l’identique les 115 200 états de phase 4. Avec la phase 5 activée, 8 631 états changent, tous en Acro libre. Le relevé de phase 4 des cinq anciennes figures reproduit également les 2 340 lignes de référence sur tous les champs d’origine.

La relecture du [banc de portance](../../tools/flight20/lift.py) restitue à l’identique le [bilan TII de phase 4](../v42/resultats.json). La nouvelle version du [générateur de rapports](../../tools/rapport_acro.py) restitue aussi les CSV des [premiers essais](../v41/vols.csv) et des [essais de phase 4](../v42/vols.csv) à partir des mesures archivées.

Le [comparateur de moteurs](../../tools/flight20/check_drive.py) vérifie encore 128 réponses collectives et 512 forces axiales brutes avec RotorPy, puis 2 048 pertes par avancement avec libfpv. Ces contrôles concernent les termes communs aux modèles. L’évaluation du sillage et de la correction en tonneau repose sur TII et les commandes isolées.

Voir les [dépendances et la récupération des 18 CSV TII](../v40/README.md#reproduire-sur-processeur). Lancer les contrôles fonctionnels sur processeur depuis la racine du jeu.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4 --target all ikaros_gpu ikaros_drive_lab ikaros_rates_lab ikaros_fpv_lab ikaros_tour
SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy SDL_RENDER_DRIVER=software ctest --test-dir build --output-on-failure --parallel 4
python3 -B -m unittest discover -s tests -p 'test*780m.py'
SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy build/ikaros_tour --verifier
essai=$(mktemp -d .work/phase5-XXXXXX)
build/acro_course_test --trace "$essai/vols-cpu.csv"
OPENBLAS_NUM_THREADS=1 python3 -B tools/flight20/wake.py build/ikaros_drive_lab build/ikaros_rates_lab .work/tii-v3 > "$essai/resultats.json"
build/ikaros_rates_lab --pulses-phase5 > "$essai/manoeuvres.csv"
build/ikaros_fpv_lab --trace-phase4 > "$essai/phase4.csv"
build/ikaros_fpv_lab --trace > "$essai/phase5.csv"
```

Pour les mesures sur le ThinkPad, vérifier le [relais](../v16/relais-780m.md) et attendre la fin de chaque demande avant la suivante. Remplacer les deux identifiants dans la dernière commande par ceux des mesures terminées. Le rapport est reconstruit localement à partir des traces vérifiées. Les graphiques nécessitent Matplotlib.

```sh
python3 tools/codex_780m.py etat
python3 tools/codex_780m.py demander --sdl-gpu --acro --hors-ecran --medium --passes 1 --attendre
python3 tools/codex_780m.py demander --sdl-gpu --acro --hors-ecran --passes 1 --attendre
python3 tools/rapport_acro.py ID_MOYEN ID_STANDARD --sortie "$essai" --graphique
```
