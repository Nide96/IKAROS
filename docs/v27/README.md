# Trois cartes et quatre caméras avec Vulkan

**IKAROS 0.17.1-dev · 20 décembre 2026** · [Accueil](../../README.md) · [English](../../README.en.md) · [Crédits](../../CREDITS.md)

| Elizabeth Quay, Perth | Val d’Or, lac alpin |
|---|---|
| ![Ferry devant la passerelle, reflets sur la Swan](perth-ferry.webp) | ![Premier anneau du slalom face aux montagnes](lac-anneaux.webp) |
| ![Les étoiles de Noël sur la passerelle à l’heure bleue](perth-noel.webp) | ![Chalet éclairé et sapins enneigés au bord de l’eau](lac-noel.webp) |

## Décoller

[Voir la même trajectoire en poursuite et en cinéma](../v35/README.md)

Sans argument, `./jouer.sh` ouvre le [lanceur bilingue](../v32/README.md). Pour accéder directement à Vulkan, utilise une des commandes ci-dessous depuis le dossier du jeu. La compilation nécessite SDL 3.4 ou plus récent et `glslc`. Un pilote Vulkan est nécessaire pour jouer.

| Départ | Commande |
|---|---|
| Survol de la Swan, panorama et descente en ville | `./jouer.sh --vulkan --medium --perth --demo` |
| Perth à l’heure bleue, départ 1 sur 6 | `./jouer.sh --vulkan --noel --perth 1` |
| Slalom et tour du lac | `./jouer.sh --vulkan --medium --lac --demo` |
| Neige, ponton sud face au slalom | `./jouer.sh --vulkan --noel --lac 1` |
| Retour aux [arcades de Paris](../v24/README.md) | `./jouer.sh --vulkan --medium --rivoli` |

**Entrée**, **Croix** sur DualSense ou **A** sur Xbox te place au sol au départ sélectionné. Relâche les sticks et les gâchettes, puis pousse le stick gauche vers le haut ou maintiens **Espace** pour décoller. En vol libre, **N** change de ponton avant le décollage. **R** redémarre le vol. **F** change de mode de pilotage et **B** bascule en Sport.

Dans le lanceur, choisis **Vol → Caméra**. En vol libre ou en démonstration, **C**, **Triangle** ou **Y** fait défiler **Poursuite → FPV → Cinéma**. La poursuite suit le cap du drone, la vue cinéma tourne autour de lui et la FPV suit son inclinaison. Pour regarder sous le drone puis revenir à la vue précédente, utilise **V**, **L1 + Triangle** ou **LB + Y**. Le [survol de l’eau](../v28/README.md) permet de voir le souffle du drone en stationnaire.

Les commandes **F5** pour la météo, **L** pour la lumière, **T** pour le filtre temporel et **F9** pour les performances sont communes aux trois cartes. Sur les profils Moyen et Standard, **F6** bascule les décorations. La météo variable parcourt un cycle en 30 secondes dans la démo et en trois minutes en pilotage manuel. Le préréglage `--noel` démarre à l’heure bleue avec une météo fixe que tu peux ensuite changer.

## Perth

Au-delà du quai, le [réseau de circulation](../../tools/perth_traffic.py) ajoute 2 776 circuits automobiles et 3 200 parcours piétons dérivés de la voirie. Les deux moteurs utilisent les mêmes positions pour le rendu et les collisions. Ces itinéraires simulent la circulation et les demi-tours. Ils ne reproduisent pas tous les sens de circulation réels.

Le parcours dynamique garde le huit au ras de la Swan, passe au-dessus de la baie, puis rejoint deux files de voitures pour les quatre dernières secondes. Cette coupe sert aussi à tester le chargement du centre-ville. Les véhicules suivent les voies de la carte. Leur position est partagée avec les contacts physiques, les ombres et les phares sur le sol mouillé.

| Sur les quais | En ville |
|---|---|
| ![Feuillage ajouré et promeneurs sur le quai](perth-quai.webp) | ![Trafic routier par temps de pluie à Perth](perth-rue.webp) |

Les six promenades accueillent au total 41 marcheurs. Un ferry et trois voiliers laissent des sillages. Les 18 mouettes suivent quatre trajectoires de groupe. Leur visibilité et le niveau de détail varient avec la caméra. Les six modèles de feuillus près du port conservent leurs branches et reçoivent des feuilles ajourées. Les palmiers gardent leur silhouette d’origine.

Pour comparer les silhouettes à caméra identique, ouvre [la vue précédente](perth-feuillage-avant.webp) et [la vue avec les rameaux](perth-quai.webp). La météo alterne entre ciel dégagé et averses. Les étoiles de la passerelle et le toit du ferry s’illuminent pour un Noël austral.

## Lac alpin

Le ponton sud (`--lac 1`) est orienté vers le premier anneau. Franchis les trois anneaux du sud vers le nord. L’affichage donne le compte et la distance au prochain anneau. La validation reprend le calcul de passage du simulateur à 480 Hz. Tu peux te poser et repartir après le slalom. **R** réinitialise le compteur. Le ponton nord (`--lac 2`) donne un point de vue opposé.

| Au ras de l’eau | Sous la neige |
|---|---|
| ![Pagayeur et sillage près du chalet](lac-kayak.webp) | ![Vue de pilotage et progression dans le slalom](lac-neige.webp) |

La forêt utilise les positions des 22 196 sapins du terrain de collision. Quatre formes et trois niveaux de détail permettent de garder des branches près du drone et des silhouettes plus simples à flanc de montagne. Dix arbres autour des chalets portent des décorations. Les trois manches à air et la fumée lisent le même vent que le drone. Deux kayaks avec leurs pagayeurs et trois rapaces animent le plan d’eau et les versants.

La version actuelle détecte les chocs du drone avec les passants, les embarcations, les pagaies et la bouée. Les oiseaux et les décorations restent sans collision. Les trajets sont scénarisés et la météo est simulée. La variante Vulkan reste expérimentale et ne reprend pas tous les menus, les leçons ou la relecture du jeu OpenGL.

## Rendu et contrôles

Un fil CPU prépare les animations proches pendant le chargement du décor. Vulkan sélectionne les arbres visibles et calcule les précipitations, les ombres, les reflets et le filtrage temporel. Le lac charge directement le terrain alpin et les textures de surface communes. Il ne charge aucune des deux villes. Le profil Moyen adapte les effets au temps de calcul disponible sans modifier la physique.

À Perth, le moteur prépare les textures de chaussée sur deux rangées autour de la zone visible et garde une marge de 975 mètres pour les quartiers. Le chargement se répartit sur les images qui précèdent une traversée rapide. La réserve des textures de chaussée occupe au plus 12 Mio. Les tests comparent chaque dalle transférée au contenu de l’archive, y compris après un demi-tour et un déplacement diagonal.

Les modèles, animations et masques de feuillage ajoutés ici sont générés par le code du projet. Les données urbaines et textures déjà intégrées conservent leurs [crédits et licences](../../CREDITS.md). Pour Perth, voir aussi [la notice de la carte](../../assets/perth/NOTICE.txt).

## Mesures sur la Radeon 780M

Une passe de 30 secondes par parcours, sous Wayland et Vulkan RADV, sur AMD Radeon 780M Graphics (RADV PHOENIX). Scène et reflets à 1 920 × 1 200, profil Moyen, météo variable, lumière de jour, MSAA 4×, filtre temporel et limiteur à 60 FPS. Les images de détail et celles de Noël sont prises à part. Les intervalles comprennent le limiteur. Le temps de travail correspond au CPU et à l’attente du rendu, hors limiteur et acquisition de surface.

| Trajet | FPS moyens | 1 % bas | P99 en ms | Maximum en ms | Images au-delà de 20,83 ms |
|---|---:|---:|---:|---:|---:|
| Perth / Elizabeth Quay (IKQ1) | 59,98 | 58,09 | 16,68 | 22,73 | 1 / 1800 |
| Lac alpin (IKL1) | 59,99 | 59,66 | 16,68 | 17,38 | 0 / 1800 |
| Paris / Rivoli (IKF1) | 59,99 | 59,61 | 16,68 | 17,91 | 0 / 1800 |
| Paris / Seine (IKP2) | 59,99 | 59,13 | 16,68 | 19,09 | 0 / 1800 |

À Perth, le trajet passe du panorama à la rue à 26 s. Cette transition mobilise huit dalles. Lors des premiers essais, le préchargement des quartiers a ramené sa durée de 38,75 à 23,07 ms. Le tableau ci-dessus correspond à la version avec le nouveau rendu de l’eau. Les [descentes au ras de la surface](../v28/README.md) sont chronométrées séparément.

Les [données par parcours](mesures-780m.csv) correspondent à un essai par trajet. Elles ne couvrent pas toutes les rues ni chaque combinaison de météo et de lumière. Les compteurs décrivent les éléments sélectionnés pour la scène, y compris ceux qui sont masqués à la caméra.

## Reproduire les essais

Sur le ThinkPad où le [relais de mesure](../v16/relais-780m.md) est actif, chaque demande vérifie le périphérique sélectionné par SDL GPU. Attends que la première soit terminée avant de lancer la suivante. L’option `--mondes` sélectionne Perth puis le lac. La seconde ligne rejoue les parcours de Paris.

```bash
python3 tools/codex_780m.py demander --sdl-gpu --medium --mondes --passes 1 --attendre
python3 tools/codex_780m.py demander --sdl-gpu --medium --passes 1 --attendre
```

Sans relais, depuis la session disposant de l’accès matériel, la commande directe pour les deux nouvelles mesures est `python3 tools/mesurer_780m.py --sdl-gpu --medium --mondes --passes 1`. Les rapports individuels et les intervalles par image restent dans `runs/`. Les captures PNG originales restent dans `captures/`. Ce guide reproduit les vues du jeu en WebP.

Les contrôles CPU se lancent indépendamment de la session graphique.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4 --target all ikaros_gpu
ctest --test-dir build -j4 --output-on-failure
python3 -B -m unittest discover -s tests -p test_codex_780m.py
```
