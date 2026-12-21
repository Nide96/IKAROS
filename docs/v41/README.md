# IKAROS 0.20 · Essais Acro sur Radeon 780M

[Retour au jeu](../../README.md) · [Physique de phase 3](../v40/README.md) · [Mesures par figure](vols.csv) · [Utiliser le relais](../v16/relais-780m.md) · 21 décembre 2026

Ce rapport historique décrit le protocole v1. La [phase 4](../v42/README.md) reprend les mêmes figures avec une nouvelle portance et un contrôle du rendu à caméra identique.

**En profil Moyen, la phase 3 reste entre 59,86 et 59,98 FPS de moyenne sur les trois cartes.** Le point sensible est le flip arrière à Paris. Pendant le slalom rapide, le comportement à examiner est la prise de hauteur à gaz centrés.

## Mesures avec le rendu actif

ThinkPad équipé de la **Radeon 780M Graphics**, Vulkan RADV sous Wayland, définition 1 920 × 1 200, MSAA 4× et anticrénelage temporel. Le profil Moyen vise 60 FPS. Standard utilise les détails élevés et les animations sans limiteur. Chaque ligne réunit deux répétitions de 780 images par phase. Les deux profils contiennent 18 720 images au total.

| Profil | Carte | FPS phase 2 | FPS phase 3 | P99 phase 3 | Maximum phase 3 | Images > 20,83 ms en phase 3 |
|---|---|---:|---:|---:|---:|---:|
| Moyen | Val d’Or | 59,97 | 59,97 | 16,69 ms | 19,39 ms | 0 / 1 560 |
| Moyen | Perth | 59,98 | 59,98 | 16,69 ms | 19,84 ms | 0 / 1 560 |
| Moyen | Paris | 59,86 | 59,86 | 16,70 ms | 27,70 ms | 6 / 1 560 |
| Standard | Val d’Or | 109,82 | 109,76 | 11,25 ms | 28,78 ms | 10 / 1 560 |
| Standard | Perth | 127,64 | 126,64 | 10,75 ms | 23,68 ms | 9 / 1 560 |
| Standard | Paris | 110,55 | 106,27 | 12,71 ms | 31,45 ms | 10 / 1 560 |

**Moyen.** Les trois cartes conservent 100 % de résolution pour la scène et les reflets. En additionnant les deux phases, 12 intervalles sur 9 360 dépassent 20,83 ms. Ils surviennent tous pendant le flip parisien aux pas 352, 464 et 472 sur chacun des quatre passages. Ces instants correspondent à 0,733, 0,967 et 0,983 s de vol simulé. Le temps de calcul des huit pas de physique concernés reste sous 0,055 ms par image. Le détail du coût de rendu reste à isoler.

**Standard.** Les 52 intervalles de plus de 20,83 ms coïncident tous avec une fin de figure où le programme attend que la file Vulkan se vide. Ils restent comptés dans les moyennes et les maxima. Les colonnes `nonfinal_*` permettent d’examiner les 9 300 autres images. Leur durée maximale en phase 3 atteint 12,07 ms au lac, 11,97 ms à Perth et 15,52 ms à Paris. Ces intervalles de soumission ne donnent pas directement le rythme des images affichées à l’écran.

À Paris, la cadence moyenne du profil Standard baisse de **3,9 %** entre les deux phases. Les deux slaloms représentent 557 ms sur les 568 ms d’écart cumulé sur 1 560 images. Ils conduisent le drone à des hauteurs différentes. Une comparaison à caméra imposée permettrait de distinguer le coût de la scène de celui du modèle physique. Les écarts sous 1 % au lac et à Perth restent insuffisants pour conclure à une différence de vitesse.

Les deux trajets de démonstration parisiens ont aussi été contrôlés séparément avant la série Acro. En Moyen, Rivoli et la Seine atteignent chacun 59,99 FPS de moyenne sur 1 800 images avec une météo variable. Ces trajets imposent directement la position du drone et ne servent pas à évaluer la physique Acro.

## Ce qui change au pilotage

![Au lac, la phase 3 remonte davantage à gaz centrés et descend plus bas avant la reprise.](altitude.png)

Le graphique reprend les hauteurs simulées pendant la mesure Vulkan au lac. Chaque courbe suit le premier passage de sa phase. Les commandes et les vitesses initiales sont identiques dans chaque paire. Les trajectoires peuvent diverger, donc les deux versions ne montrent pas exactement les mêmes pixels.

| Essai | Phase 2 | Phase 3 |
|---|---:|---:|
| Pic de lacet involontaire pendant le tonneau | 4,82°/s | 4,48°/s |
| Pic de lacet involontaire pendant le flip | 0,97°/s | 1,02°/s |
| Altitude à la fin du slalom lent | 3,85 m | 6,23 m |
| Altitude à la fin du slalom rapide | 4,21 m | 13,32 m |
| Point bas avant la remontée | 24,44 m | 22,39 m |
| Vitesse maximale de descente | 7,58 m/s | 10,62 m/s |

**La portance en translation est le prochain point à vérifier.** Dans le slalom rapide, le drone prend 8,82 m en trois secondes à gaz centrés. Une copie isolée du simulateur, avec le seul coefficient `translation` ramené à zéro, termine à 4,2097 m au lieu de 13,3243 m. Ce diagnostic sur processeur identifie l’effet de cette composante sur le vol. En Acro, le centre des gaz correspond à la poussée de stationnaire dans l’air calme. Une altitude constante en déplacement ne constitue donc pas une référence physique à elle seule.

Avec les sources historiques de phase 3, garder les sources du jeu intactes et compiler le même test avec une copie temporaire des trois en-têtes.

```sh
mkdir -p .work
essai=$(mktemp -d .work/portance-XXXXXX)
cp src/acro_course.hpp src/sim.hpp "$essai/"
sed 's/^constexpr double translation = .018328;/constexpr double translation = 0.;/' src/acro_drive.hpp > "$essai/acro_drive.hpp"
c++ -O3 -std=c++20 -I"$essai" -Isrc tests/acro_course.cpp -lz -pthread -o "$essai/vol"
"$essai/vol" --trace "$essai/sans-portance.csv"
```

### Les vols réels couvrent-ils ce départ rapide ?

Dans les 18 vols pilotés de [TII Racing v3](https://github.com/tii-racing/drone-racing-dataset/releases/tag/v3.0.0), 2 674 des 637 179 échantillons retenus se situent entre 16 et 20 m/s dans le plan des hélices. **Aucun de ces 2 674 échantillons ne présente une inclinaison de 15° ou moins.** Ces limites encadrent le départ du slalom rapide à 18 m/s et à plat. Elles ont été choisies pour ce diagnostic après observation de la montée.

Les résultats [de phase 3](../v40/README.md) montrent un gain global sur les passages rapides. La prise de hauteur à faible inclinaison reste une extrapolation. Il faudra la confronter à un passage réel comparable avant de changer le coefficient. La mesure sur Radeon ne tranche pas cette question.

Le calcul reprend les fichiers vérifiés et les conventions de la phase 3. Les données de TII Racing sont sous [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Le comptage ci-dessous est une transformation de ces séries.

```sh
PYTHONPATH=tools/flight20 python3 -B - <<'PY'
from pathlib import Path
from drive import read

valid = fast = level = 0
for n in range(1, 19):
    log = read(Path(".work/tii-v3"), n)
    near = log.valid & (log.planar2 >= 16**2) & (log.planar2 <= 20**2)
    valid += log.valid.sum()
    fast += near.sum()
    level += (near & (log.tilt <= 15)).sum()
print(valid, fast, level)
PY
```

## Comment le vol est mesuré

Le [parcours reproductible](../../src/acro_course.hpp) démarre au-dessus de l’eau au Val d’Or, à Elizabeth Quay et sur la Seine près du pont d’Iéna. Chaque figure part de son propre état initial. Le vent est coupé et la lumière du jour reste fixe. Le châssis École, l’angle FPV de 12°, les courbes de manche et le réglage de gaz centrés sont fixes. Les réglages du joueur restent intacts.

| Figure | Durée simulée | Commande |
|---|---:|---|
| Tonneau | 2 s | Départ à 22 m avec 13 m/s vers l’avant et 4 m/s de côté. Roulis à droite de 720°/s pendant 0,5 s après une seconde de vol. |
| Flip arrière | 2 s | Départ à 22 m et 14 m/s. Tangage de 720°/s pendant 0,5 s après une demi-seconde de vol. |
| Reprise | 3 s | Départ à 31 m, 12 m/s vers l’avant et 4 m/s en descente. Gaz à −0,90 pendant 0,9 s, puis +0,62 pendant 0,6 s et retour au centre. |
| Slalom lent | 3 s | Départ à 4,50 m, vitesse initiale de 7,5 m/s, alternances de roulis et gaz centrés. |
| Slalom rapide | 3 s | Mêmes commandes de roulis et mêmes gaz, vitesse initiale de 18 m/s. |

La [boucle Vulkan](../../src/gpu/acro_benchmark.hpp) transmet les commandes au simulateur à 480 Hz. Chaque image correspond à huit pas, soit 1/60 s de vol simulé. Le profil Standard peut ainsi parcourir les mêmes états plus vite ou plus lentement que le temps réel. Les tests mesurent la cadence du rendu et la reproductibilité du vol. Ils ne mesurent ni la latence de la manette jusqu’à l’écran ni les sensations du pilote.

Une série alterne les phases **2, 3, 3, 2** pour répartir les effets de chauffe. Chaque carte donne 4 × 780 images par profil. Le jeu initialise la vue avant chaque figure, remet à zéro l’historique temporel et laisse finir les commandes Vulkan en attente. Il inclut l’attente finale dans le dernier intervalle de chaque figure. Un changement de fenêtre invalide la figure en cours. Les captures PNG et les écritures des traces ont lieu hors chronométrage.

La moyenne des FPS est le nombre d’images divisé par la durée totale. Le P99 décrit la durée sous laquelle tombent environ 99 % des intervalles. La colonne `low_1pct_fps` du [tableau complet](vols.csv) donne la cadence sur le centième d’images le plus lent, arrondi à l’entier inférieur. Les mesures de temps portent sur les intervalles côté processeur, attente du limiteur comprise en Moyen. Elles ne donnent pas la durée d’exécution isolée du GPU.

Le [contrôle](../../tools/mesurer_acro.py) exige la Radeon 780M sélectionnée par Vulkan au démarrage et en fin d’essai, RADV, Wayland et la concordance du rapport. Il vérifie les empreintes des fichiers, le PNG et l’ordre des images. Pour chaque image, il compare position, vitesse, poussée, régime moyen, pics de rotation et vitesses verticales extrêmes à une [référence compilée sans rendu](../../tests/acro_course.cpp), avec une tolérance absolue de 0,00001. Les deux programmes utilisent le même moteur physique. Cet accord vérifie la reproductibilité et laisse ouverte la question du réalisme.

## Reproduire les essais

Depuis le dossier du jeu, commencer par le contrôle fonctionnel sur processeur.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target acro_course_test
ctest --test-dir build -R '^acro_course$' --output-on-failure
python3 -B -m unittest discover -s tests -p 'test*780m.py'
```

Ces commandes lancent désormais les phases 3 et 4. Pour une nouvelle campagne matérielle, utiliser le [relais du ThinkPad](../v16/relais-780m.md) et lancer les demandes l’une après l’autre depuis la session de développement. Garder la fenêtre du jeu au premier plan. La session GPU reste chargée de l’autorisation matérielle. Chaque demande possède son propre identifiant.

```sh
python3 tools/codex_780m.py etat
python3 tools/codex_780m.py demander --sdl-gpu --acro --medium --passes 1 --attendre
python3 tools/codex_780m.py demander --sdl-gpu --acro --passes 1 --attendre
```

Si la lecture est interrompue, reprendre avec `python3 tools/codex_780m.py attendre IDENTIFIANT`. Pour produire une nouvelle copie du tableau et du graphique à partir des deux demandes terminées, remplacer les deux identifiants dans la commande suivante. L’option `--graphique` nécessite Matplotlib. Cette relecture n’accède pas au GPU.

```sh
python3 tools/rapport_acro.py ID_MOYEN ID_STANDARD --sortie .work/bilan-acro --graphique
```
