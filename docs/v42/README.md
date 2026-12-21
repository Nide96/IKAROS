# IKAROS 0.20 · Phase 4 du vol libre Acro

[Retour au jeu](../../README.md) · [Phase 3](../v40/README.md) · [Premiers vols sur la 780M](../v41/README.md) · [Données de contrôle](resultats.json)

**À 18 m/s, le slalom du lac se termine à 9,83 m au lieu de 13,32 m.** Depuis un départ à 4,50 m, le gain de hauteur passe de 8,82 à 5,33 m en trois secondes, soit 39,5 % de moins. À 7,5 m/s, l’écart d’altitude finale reste inférieur à dix centimètres. Ces chiffres décrivent le simulateur à commandes identiques.

**À Paris, le profil Moyen passe de 11 intervalles de plus de 20,83 ms à zéro sur 480 images de flip.** Les [deux séries témoins](#seconde-série-en-moyen) ont été rendues hors écran sur la Radeon 780M. Pendant la rotation, la résolution interne descend brièvement à 70 % par dimension.

Ce rapport décrit les sources de phase 4. Dans la [phase 5](../v43/README.md), régler aussi `acro_wash = 0` et `acro_roll = 0` pour retrouver ce modèle. Le parcours de mesure actuel comporte deux figures supplémentaires. Les identifiants historiques restent lisibles avec `attendre`.

## Essayer la mise à jour

Dans **Vol**, choisir le Val d’Or et appuyer sur **3**. Utiliser le châssis École, sans vent. Prendre de la hauteur, accélérer puis redresser le drone à gaz constants. En Acro, le centre des gaz correspond au stationnaire en air calme. Le drone peut toujours monter quand il prend de la vitesse.

Le réglage est actif par défaut en Acro libre avec batterie illimitée, hors défi Rivoli. Pour comparer, quitter le jeu, modifier [flight.cfg](../../flight.cfg) et relancer. Conserver les mêmes réglages de manches, de caméra et de châssis.

| Modèle | Réglage |
|---|---|
| Phase 4 | `acro_aero = 1`, `acro_pid = 1`, `acro_drive = 1`, `acro_lift = 1` |
| Phase 3 | Changer seulement `acro_lift = 0` |
| Phase 2 | Choisir `acro_drive = 0` |

Le retour à la phase 3 restaure la physique antérieure. Le réglage graphique de Paris est indépendant. OpenGL et Vulkan utilisent le même modèle de vol. Les PID, le mélangeur, les constantes moteur et le sillage de descente gardent leurs réglages.

## Portance en translation

En phase 3, chaque hélice recevait le même coefficient quadratique, quel que soit son régime. Le supplément pouvait suffire à atteindre le plafond de poussée de 130 % et y rester pendant une partie du passage. En phase 4, le supplément dépend de la charge du rotor et tend progressivement vers 20 % de sa poussée statique. La composante axiale continue d’agir séparément.

Pour la [loi de poussée](../../src/acro_drive.hpp), on note `S` la poussée statique en newtons d’un rotor, `q = 0,665/4` kg, `g = 9,80665` m/s² et `h` la vitesse de l’air dans le plan des hélices en m/s. Le calcul du [simulateur](../../src/sim.hpp) inclut le vent et la rotation autour du centre du drone.

```text
r = min(2, √(S / (q × g)))
X = q × 0,018902 × r × min(h², 400)
L = 0,20 × S
supplément = X × L / √(X² + L²)
```

Le supplément est nul si `S` ou `h` vaut zéro. On garde le plafond global de phase 3 après ajout des autres termes. L’angle de la caméra et l’altitude cible n’interviennent pas. La dépendance quadratique au voisinage du stationnaire est cohérente avec le développement de [Gill et D’Andrea, section 5](https://www.mdpi.com/2504-446X/3/4/77#sec5-drones-03-00077). La saturation et ses coefficients sont propres à IKAROS.

| Vitesse dans le plan, sans flux axial | Stationnaire | 5 m/s | 12 m/s | 18 m/s | 20 m/s |
|---|---:|---:|---:|---:|---:|
| Poussée totale de phase 3 au régime de stationnaire | 6,52 N | 6,83 N | 8,28 N | 8,48 N | 8,48 N |
| Poussée totale de phase 4 au même régime | 6,52 N | 6,83 N | 7,58 N | 7,76 N | 7,78 N |

### Ce que montrent les vols réels

Le [calibrage](../../tools/flight20/lift.py) réutilise les 18 vols pilotés de [TII Racing v3](https://github.com/tii-racing/drone-racing-dataset/releases/tag/v3.0.0), sous [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Les mesures sont filtrées, transformées et agrégées selon le [protocole de phase 3](../v40/README.md). Les six vols d’ajustement, trois de sélection et neuf de contrôle sont les mêmes. Ils ont déjà servi aux études précédentes.

Pour chaque limite de 10 à 30 % par pas de cinq points, on estime un seul coefficient sur les six vols. Les deux références sont filtrées séparément. Comme en phase 3, les résidus du circuit sont divisés par quatre avant élévation au carré. On retient la plus petite limite dont le score équilibré et les deux erreurs au-dessus de 12 m/s dans le plan des hélices restent inférieurs ou égaux aux valeurs de phase 3 sur les trois vols de sélection. Les limites de 20, 25 et 30 % satisfont ces critères. Le choix de 20 % limite l’extrapolation. La hauteur finale du slalom n’entre pas dans l’ajustement.

Le banc vérifie les paramètres compilés avant de lire les neuf vols de contrôle. Les colonnes indiquent l’erreur quadratique moyenne sous racine de l’accélération axiale, en m/s². Plus elle est basse, meilleur est l’accord. La première ligne pondère les vols à égalité. Les suivantes regroupent les échantillons valides de chaque situation.

| Situation | Accéléromètre phase 3 → 4 | Trajectoire optique phase 3 → 4 |
|---|---:|---:|
| Moyenne des neuf vols | 1,533 → 1,536 | 2,060 → 2,067 |
| Vitesse totale inférieure à 5 m/s | 0,770 → 0,770 | 0,959 → 0,958 |
| Vitesse totale d’au moins 12 m/s | 2,896 → 2,912 | 5,876 → 5,851 |
| Au moins 12 m/s dans le plan des hélices | 2,620 → 2,558 | 6,976 → 6,815 |
| Entre 16 et 20 m/s dans ce plan | 2,935 → 2,489 | 5,522 → 5,260 |
| Reprises en descente | 3,399 → 3,611 | 6,446 → 6,585 |

Les 1 451 échantillons de contrôle entre 16 et 20 m/s proviennent de trois vols. Sur les 637 179 échantillons retenus dans les 18 vols, aucun ne combine cette plage de vitesse dans le plan des hélices et une inclinaison de 15° ou moins. **Le départ à plat à 18 m/s reste une extrapolation.** Les commandes TII et la tension donnent une estimation du régime. La hauteur réelle à gaz centrés reste inconnue.

La moyenne par vol de l’erreur de suivi des rotations passe de 9,59 à 9,48°/s sur 508 fenêtres d’une seconde. Sur les 288 commandes isolées de roulis, le pic de lacet involontaire diminue dans 217 cas et augmente dans 71. La médiane passe de 4,09 à 3,72°/s, le maximum de 10,26 à 11,62°/s. Les 864 commandes isolées atteignent 90 % de leur consigne. Les reprises en descente et les pires cas de lacet restent à travailler.


![Trajectoires au lac en phases 3 et 4 pendant le passage rapide et la reprise](altitude.png)

## Flips à Paris

Les [premières mesures en plein écran](../v41/README.md) montraient les mêmes trois à-coups pendant le flip avec les deux modèles de vol. Pour séparer la physique du rendu, le [nouvel essai](../../src/gpu/acro_benchmark.hpp) ajoute quatre flips à Paris en Moyen. La physique reste en phase 3. Les commandes et la caméra sont identiques. L’adaptation est désactivée, activée deux fois puis désactivée. Chaque passage compte 120 images. Aucune de ces 480 images ne contribue aux moyennes des parcours.

L’attente de la fin des commandes Vulkan domine quand l’horizon réapparaît, au passage sur le dos et au redressement. Les premiers contrôles sur texture (`2020a39b5a145b10cddefb0e`) ont testé la seule simplification du terrain lointain et de la végétation. L’intervalle maximal a diminué de 28,31 à 25,27 ms. Les six dépassements de 20,83 ms sur 240 images persistaient.

### Ce qui change dans le jeu

En vue FPV Acro à Paris avec Vulkan en **Moyen**, le [moteur graphique](../../src/gpu/renderer.hpp) anticipe le retour du décor à partir de la vitesse de tangage du drone, dans les deux sens. Aucun repère du parcours de test n’intervient. Le profil Standard, les deux autres cartes, les autres vues et les démos conservent leur rendu.

- Entre 240 et 540°/s, le [réglage](../../src/gpu/budget.hpp) réduit progressivement la distance de dessin des arbres, de 55 % au maximum. Il simplifie le maillage des tuiles sèches et peu pentues à partir de 900 m au plus près. Les bords, les berges et les collisions gardent leur géométrie.
- À partir de 390°/s, la scène et son reflet passent à 70 % par dimension, soit 1 344 × 840 pour une sortie de 1 920 × 1 200. Le MSAA 4× et le filtre temporel restent actifs pendant l’essai. Seule la couleur résolue est agrandie. Les instruments restent à la résolution de sortie. L’image peut être moins nette pendant la rotation.
- Le retour à la qualité normale est amorti sur quelques images. Le moteur garde ses différentes cibles en mémoire et invalide l’historique temporel à chaque changement de taille. Le réglage `acro_lift` ne commande jamais ce traitement.

### Même flip, même trajectoire

Sur le [détail des quatre flips](flips.csv), l’adaptation abaisse le pire intervalle de 28,54 à 20,61 ms, soit 27,8 % de moins. À l’instant du pic initial, le traitement des huit pas de physique prend moins de 0,03 ms. Aucun nouveau bloc urbain ni aucune texture géographique ne sont transférés sur cette image.

| Contrôle en phase 3 | Sans adaptation | Avec adaptation |
|---|---:|---:|
| Passage sur le dos, à 0,733 s | 23,76 ms | 16,67 ms |
| Retour de la ville, à 0,967 s | 28,54 ms | 16,72 ms |
| Retour à la pleine définition, à 1,100 s | 16,67 ms | 20,61 ms |
| Images au-dessus de 20,83 ms | 5 / 240 | 0 / 240 |

Chaque point montre le plus long des deux intervalles enregistrés à cet instant. La scène et le reflet passent 34 images sur 120 à 70 %, environ 0,57 s de vol. **La marge au retour à 100 % reste faible.** Un intervalle à 20,61 ms dépasse encore le budget d’une image à 60 FPS, qui est de 16,67 ms. Sur les deux flips du parcours principal en phase 4, le maximum est de 19,06 ms.

![Le flip passe sous le seuil de 20,83 ms. Le retour à pleine résolution reste la transition la plus coûteuse.](flips.png)

## Mesure sur Radeon 780M

Essais du 21 décembre 2026 sur le ThinkPad. Le relais contrôle le périphérique choisi par le jeu au démarrage et le vérifie à nouveau dans chaque rapport. Les neuf mesures utilisent **AMD Radeon 780M Graphics (RADV PHOENIX)**, SDL GPU, Vulkan RADV sous Wayland, TAA, MSAA 4× et une cible de 1 920 × 1 200. Une capture hors chronométrage accompagne chaque carte.

**Tous les résultats de cette phase sont hors écran.** La première fenêtre a obtenu 1 920 × 1 080. Sur l’écran à 1 920 × 1 200, le jeu n’a pas reçu le focus. Les essais plein écran interrompus sont exclus. L’option explicite `--hors-ecran` utilise le rendu du jeu dans une texture et attend la fin de chaque image sur la Radeon, même en Standard. Ce protocole mesure la préparation et le rendu. Il exclut l’acquisition et la présentation à l’écran, la composition du bureau et la latence des commandes. Il ne faut pas comparer directement les FPS avec ceux de la phase 3 en plein écran.

Le [script de vol](../../src/acro_course.hpp) rejoue un tonneau, un flip arrière, une reprise en descente, puis deux slaloms. Les commandes sont fixes. Chaque image avance de huit pas à 480 Hz, quelle que soit sa durée réelle. L’essai alterne les phases 3, 4, 4 et 3 sur chaque carte. La même adaptation graphique reste disponible pour les deux physiques. Le [contrôle](../../tools/mesurer_acro.py) compare les douze valeurs physiques de chaque image à un parcours calculé séparément sur processeur, avec une tolérance absolue de 10⁻⁵.

Les intervalles incluent la physique, la préparation des commandes, l’attente de leur exécution, la synchronisation finale de chaque figure et, en Moyen, le limiteur à 60 FPS. Le P99 indique le 99ᵉ centile de ces intervalles. La colonne `wait_ms` mesure l’attente côté processeur après envoi. Elle ne donne pas une durée interne du GPU. Les deux répétitions par phase, pour chaque série, permettent de repérer des à-coups reproductibles, sans garantir un minimum de FPS pour toute la ville.

### Parcours principaux

Les deux séries initiales totalisent 18 720 images chronométrées hors contrôles supplémentaires, dont 9 360 en phase 4. Aucune reprise de mesure. Chaque ligne représente 1 560 images par phase. Les quatre flips témoins analysés plus haut sont comptés séparément. Le [tableau complet](vols.csv) donne aussi le 1 % le plus lent, les valeurs par figure, la résolution minimale et le coût médian de la physique.

| Profil hors écran | Carte | FPS phase 3 | FPS phase 4 | P99 phase 4 | Maximum phase 4 | Images > 20,83 ms en phase 4 |
|---|---|---:|---:|---:|---:|---:|
| Moyen | Val d’Or | 59,97 | 59,97 | 16,74 ms | 19,10 ms | 0 / 1 560 |
| Moyen | Perth | 59,98 | 59,98 | 16,69 ms | 18,73 ms | 0 / 1 560 |
| Moyen | Paris | 59,99 | 59,98 | 16,69 ms | 19,06 ms | 0 / 1 560 |
| Standard | Val d’Or | 109,09 | 109,53 | 10,61 ms | 11,62 ms | 0 / 1 560 |
| Standard | Perth | 103,80 | 100,49 | 12,17 ms | 13,40 ms | 0 / 1 560 |
| Standard | Paris | 95,05 | 95,76 | 13,69 ms | 14,91 ms | 0 / 1 560 |

En Standard, la scène et le reflet sont restés à 100 % pendant toutes les mesures. Le flip parisien de phase 4 a atteint 97,62 FPS en moyenne, avec un maximum de 14,04 ms par image. Les deux profils n’ont ni le même limiteur ni les mêmes réglages graphiques. Pour estimer le gain de l’adaptation, utiliser exclusivement les flips témoins du profil Moyen.

Les identifiants locaux sont `29a7899d264131ae53b6c645` pour Moyen et `d744633da8958418e06f2ddc` pour Standard. Leurs empreintes de sources concordent. Les 2 340 états de référence de phase 3 sont identiques à ceux des anciens essais. Toutes les valeurs physiques enregistrées sur la Radeon concordent avec la simulation de référence dans la tolérance annoncée.

### Seconde série en Moyen

Comme le retour à pleine résolution restait proche du seuil, le relais a refait l’essai sur les trois cartes après le passage en Standard, avec les mêmes sources. La [seconde série](controle/vols.csv), identifiant `f4be8a65570ed6c8566fbf6e`, donne 59,96 à 59,98 FPS en moyenne en phase 4. Le pire intervalle des deux flips parisiens de phase 4 vaut 18,41 ms. Les [quatre nouveaux flips témoins](controle/flips.csv) confirment l’effet à commandes et caméra identiques.

| Témoins de phase 3 en Moyen | Sans adaptation | Avec adaptation |
|---|---:|---:|
| Première série, pire intervalle | 28,54 ms | 20,61 ms |
| Seconde série, pire intervalle | 29,32 ms | 18,47 ms |
| Deux séries, images > 20,83 ms | 11 / 480 | 0 / 480 |

Au total, le relais a contrôlé 29 040 images sur cette version, dont 28 080 images de parcours et 960 images de comparaison du flip. Les 11 dépassements du seuil se produisent tous sur les flips témoins sans adaptation. Les images de préparation et de capture restent en dehors des mesures.

## Vérifier et reproduire

Les 49 tests fonctionnels sur processeur, les 43 contrôles du protocole et les 18 séquences de la visite guidée passent. Le test du terrain parcourt les 4 095 tuiles de sol de Paris. Il contrôle la surface, le sens des triangles et les raccords des 2 350 tuiles simplifiables. Les 231 tuiles qui touchent le niveau d’eau conservent leur maillage.

Le banc C++ utilise la même loi que le simulateur. Une implémentation NumPy indépendante vérifie la poussée et la traînée dans les deux phases à 10⁻¹⁰ m/s² près. La comparaison avec les sources précédentes couvre 115 200 pas sur les trois cartes, quatre châssis, cinq modes et deux conditions de vol. Avec `acro_lift = 0`, les états sont identiques. Une fois la phase 4 activée, seuls les 11 520 pas d’Acro libre changent.

Le [comparateur de phase 3](../../tools/flight20/check_drive.py) contrôle toujours les termes communs à RotorPy et à libfpv. Il vérifie 128 pas collectifs, 512 forces axiales avant saturation et 2 048 pertes par avancement. La validation de la nouvelle saturation repose sur les vols TII et les contrôles du simulateur. Voir les [dépendances, versions et commandes de récupération des données](../v40/README.md#reproduire-sur-processeur).

Depuis la racine du jeu, avec les CSV vérifiés dans `.work/tii-v3`, réaliser d’abord les contrôles fonctionnels sur processeur.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4 --target all ikaros_gpu ikaros_drive_lab ikaros_rates_lab ikaros_fpv_lab ikaros_tour
SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy SDL_RENDER_DRIVER=software ctest --test-dir build --output-on-failure --parallel 4
python3 -B -m unittest discover -s tests -p 'test*780m.py'
build/ikaros_tour --verifier
essai=$(mktemp -d .work/portance-v4-XXXXXX)
build/acro_course_test --trace "$essai/vols-cpu.csv"
OPENBLAS_NUM_THREADS=1 python3 -B tools/flight20/lift.py build/ikaros_drive_lab build/ikaros_rates_lab .work/tii-v3 > "$essai/resultats.json"
build/ikaros_rates_lab --pulses-lift > "$essai/manoeuvres.csv"
build/ikaros_fpv_lab --trace-phase3 > "$essai/phase3.csv"
build/ikaros_fpv_lab --trace > "$essai/phase4.csv"
```

Pour la mesure matérielle, utiliser le [relais du ThinkPad](../v16/relais-780m.md). Attendre la validation de chaque demande avant la suivante et conserver les trois identifiants. Le rapport se régénère hors GPU à partir des traces contrôlées.

```sh
python3 tools/codex_780m.py etat
python3 tools/codex_780m.py demander --sdl-gpu --acro --hors-ecran --medium --passes 1 --attendre
python3 tools/codex_780m.py demander --sdl-gpu --acro --hors-ecran --passes 1 --attendre
python3 tools/rapport_acro.py ID_MOYEN ID_STANDARD --sortie "$essai" --graphique
python3 tools/codex_780m.py demander --sdl-gpu --acro --hors-ecran --medium --passes 1 --attendre
python3 tools/rapport_acro.py ID_CONFIRMATION --sortie "$essai/controle"
```

Pour tester la présentation plein écran, retirer `--hors-ecran` des deux demandes et garder le jeu au premier plan sur un écran de 1 920 × 1 200. Conserver ces résultats dans un dossier distinct.
