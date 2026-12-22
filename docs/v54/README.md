# IKAROS 0.21 · Phase 10 · Arc de triomphe

## Ce que voit le pilote

Dans le lanceur 0.21, choisir **Paris → Vol libre → 20 · Arc de triomphe**. Le nouveau départ sur le parvis est à 34 m du centre, côté Champs-Élysées. Le drone fait face à la voûte. Les numéros 1 à 19 restent inchangés.

```bash
./jouer.sh --vulkan --medium --paris 20
```

Sur les deux grandes façades, le drone peut longer les quatre groupes des piliers, monter aux reliefs des batailles et aux Renommées, puis rejoindre la frise. La forme des groupes, les ombres et les contacts suivent le nouveau maillage. Le passage sous la grande voûte reste libre.

Il s’agit de **reliefs de façade**. À chaque position du mur correspond une profondeur. Les doigts, les ailes et les plis en surplomb n’ont donc pas de face cachée reconstruite. Les deux petites façades conservent le modèle précédent. Les frises suivent deux bandes de profondeur continues, avec des détails de surface photographiques. La pierre des murs réutilise un échantillon du pilier nord. Les joints ne sont pas un relevé individuel de chaque bloc.

## Relevé et recalage

Les [deux dalles LiDAR HD de l’IGN](https://www.data.gouv.fr/datasets/nuages-de-points-lidar-hd) 0648_6864 et 0648_6865 sont en Lambert-93 et IGN69. Le découpage utilise le même repère que [le relevé des toits](../../tools/paris_architecture_survey.py). Les corniches et les retours des socles fixent la position et l’échelle. Quatre fenêtres sur les piliers contiennent respectivement **448, 263, 331 et 345 retours**. La densité est insuffisante pour lire les visages.

Les [onze photographies](../../tools/paris_arc_sources.json) de Wikimedia Commons ont été vérifiées par empreinte. Les [crédits, liens et licences](../../assets/paris/NOTICE.txt) accompagnent les cartes. Trois prises de vue de Gary Todd et trois de Cactus0625 alimentent la stéréoscopie. Les photographies de Pinacotecus, de Vassil, de John Martinez Pavliga et de Julian Lupyan fournissent les gros plans et la texture du calcaire.

Le [calcul hors ligne](../../tools/paris_arc_survey.py) recherche des points caractéristiques SIFT dans les masques du monument, apparie les vues dans les deux sens et ajuste les poses, la focale et deux coefficients de distorsion. Les repères de corniches sont pointés manuellement. Une correspondance sur cinq reste hors de l’ajustement final. Les erreurs ci-dessous mesurent l’écart à la ligne épipolaire sur ces points de contrôle. Elles ne donnent pas la précision métrique du modèle.

| Façade | Paires utilisées pour la profondeur | Angle médian par paire | Erreur médiane par paire | Positions valides du balayage |
|---|---:|---|---|---:|
| Champs-Élysées | 3 | 16,11° à 52,20° | 0,24 à 0,41 px | 676 262 sur 1 540 640 |
| Grande-Armée | 2 | 5,17° et 5,56° | 0,38 et 0,49 px | 819 904 sur 1 540 640 |

La paire à **0,49°** contribue au recalage uniquement. Sur le pilier droit des Champs-Élysées, un arbre masque une partie de la troisième prise de vue. Le calcul local n’utilise que les deux autres. Le [rapport de recalage](registration.json) fournit les six poses, les correspondances par paire et les huit fenêtres de recherche des piliers et des panneaux.

Le balayage compare des plans espacés de 35 mm côté Champs et de 60 mm côté Grande-Armée. Ces pas de recherche ne correspondent pas à une résolution mesurée. La corrélation normalisée sur des voisinages de 7 et 13 pixels écarte les maxima faibles, ambigus ou en bord de plage. Les 1 496 166 positions retenues sur 3 081 280 incluent de la maçonnerie et des zones ensuite rognées. Les régions masquées, brillantes ou peu texturées sont interpolées. Côté Grande-Armée, la faible séparation des appareils limite à 30 % la contribution stéréo au volume principal des groupes, contre 53 % au maximum côté Champs.

Les deux balayages complémentaires des frises retiennent 145 001 positions côté Champs et 156 891 côté Grande-Armée, sur 223 872 par façade. Les 14 champs de profondeur couvrent donc 1 798 058 positions retenues sur 3 529 024 sondées. Les corniches supérieures utilisent 682 et 711 retours LiDAR. Au 95ᵉ centile, leur bord supérieur se trouve à 70,46 m dans le repère du jeu. Les saillies par rapport au plan de maçonnerie à 11,10 m valent 2,29 et 2,55 m. Les 78 modillons sont interprétés d’après les photographies.

Les [groupes sculptés décrits par le Centre des monuments nationaux](https://www.paris-arc-de-triomphe.fr/decouvrir/les-groupes-sculptes) permettent de repérer le Triomphe et le Départ des volontaires côté Champs, la Paix et la Résistance côté Grande-Armée. Les contours sont tracés à la main. Le relief mêle profondeur, lissage et une part de modelé estimée à partir des tons locaux. Les formes sont ajustées à l’ouverture du modèle existant, plus large que celle lue sur les photos. Le rapprochement des teintes élimine une partie de la lumière d’origine. Des ombres photographiées peuvent subsister dans les creux.

### Comparer la profondeur aux mesures de terrain

Une erreur épipolaire inférieure au pixel ne garantit pas la bonne profondeur. Dans les fenêtres des quatre groupes sculptés, 678 des 1 387 points LiDAR correspondent directement à un pixel stéréo accepté avant interpolation. Pour chaque façade, le plan de référence utilise uniquement la pierre au-delà de 21 m de l’axe, en dehors des fenêtres de contrôle. Le calcul du décalage entre stéréo et LiDAR est fait séparément pour chaque pilier.

Pour vérifier cette correction, chaque pilier est partagé en cinq bandes de hauteur. Le décalage médian appris sur quatre bandes est appliqué à la cinquième. Chaque point sert une fois au contrôle. La version livrée estime ensuite les quatre décalages sur tous les points disponibles.

| Pilier vu de l’avenue | Points appariés | Décalage soustrait | Écart absolu moyen brut | Écart moyen en validation | 90ᵉ centile en validation |
|---|---:|---:|---:|---:|---:|
| Champs, gauche | 219 | 42,7 cm | 47,5 cm | 18,9 cm | 42,0 cm |
| Champs, droite | 154 | 35,6 cm | 54,1 cm | 42,4 cm | 104,0 cm |
| Grande-Armée, gauche | 153 | 45,4 cm | 49,8 cm | 32,7 cm | 68,9 cm |
| Grande-Armée, droite | 152 | 32,1 cm | 58,8 cm | 52,1 cm | 118,9 cm |

La moyenne pondérée des écarts absolus passe de **52,0 à 34,8 cm** avant la fusion avec les hauteurs LiDAR. Les plus grands écarts restent visibles sur le pilier droit de chaque façade. Côté Grande-Armée à droite, le 90ᵉ centile reste voisin de 1,19 m. Cette vérification porte sur la profondeur photographique aux points communs, avec des poses déjà calées sur le monument. Elle ne mesure pas l’erreur absolue du maillage final.

## Intégration dans le moteur

Le [générateur de maillage](../../tools/paris_arc.py) lit quatorze champs de hauteur quantifiés au millimètre dans [paris_arc.npz](../../tools/paris_arc.npz). Les groupes et panneaux rejoignent la pierre sur leurs bords. Les anciens volumes sont retirés des dessins et des collisions uniquement après vérification de leur empreinte dans le fichier IKP2. Au-delà de 232 m, la projection des motifs sur les murs maintient la silhouette des ornements. Le modèle lointain du monument est conservé. La Madeleine et les autres secteurs gardent leurs propres matériaux.

Le fichier [relief.ikd](../../assets/paris/relief.ikd) contient 553 blocs et 643 266 triangles pour l’ensemble des détails parisiens. Le chargement du monument désactive 18 328 anciens triangles sur les 28 096 du niveau proche. La voûte, les murs, les autres monuments et les adresses des secteurs suivants restent en place.

Les treize couches de [arc.ikf](../../assets/paris/arc.ikf) sont ajoutées après les façades de Rivoli. Chaque couche de 768 × 768 stocke le ton local et deux composantes du relief fin. OpenGL et Vulkan lisent le même matériau, avec mipmaps et atténuation selon la distance. Aucune photo d’origine et aucun traitement de photogrammétrie ne sont nécessaires au lancement.

En Vulkan, le filtre temporel détecte les détails minces sur les deux axes de l’image. Leur contribution varie progressivement au croisement des barreaux. Le traitement conserve le rejet des points masqués, des changements de caméra et des déplacements trop grands. Les véhicules et l’eau gardent leurs traitements dédiés.

## Contrôles sur la Radeon 780M

**Les mesures de Paris et de l’Arc portent sur le dernier recalage des quatre groupes sculptés.** Les mesures de Perth et du Val d’Or proviennent de la [série de contrôle](controle/vols.csv) du même jour, avec les mêmes exécutables avant cette correction propre à Paris. Les deux séries ont la même empreinte du code Vulkan. Les empreintes de l’ensemble des fichiers du jeu diffèrent. Par rapport au [relevé de contrôle](controle/registration.json), la correction change quatre des quatorze champs de profondeur. Le changement maximal sur la grille des sculptures est de 21,7 cm. La texture `arc.ikf`, les dix autres champs, les corniches et le filtre temporel sont identiques.

Deux essais intermédiaires sont exclus. Le premier (`5409acd6985f316fa532891b`) s’est arrêté sur la Seine après un changement de résolution à 1 908 × 1 157. Le second (`a42238020b304b88aa2435f3`) a été annulé à Rivoli. Aucune image de ces deux essais n’entre dans les chiffres ou dans la galerie.

La session Codex du ThinkPad a vérifié le périphérique actif au démarrage puis à la clôture de chaque mesure. Les quatre rapports identifient **AMD Radeon 780M Graphics (RADV PHOENIX)**, sous Wayland et Vulkan. Le profil Moyen dynamique utilise MSAA 4× et TAA, avec une limite de 60 i/s. La scène et les reflets sont restés à 1 920 × 1 200 pendant les trajets principaux. En vue cinéma au lac, la scène reste à 100 % et les reflets descendent à 90 % sur 191 des 300 images, contre 190 dans la [série antérieure](../v52/cameras.csv). Cette vue atteint 59,56 i/s avec un maximum de 18,33 ms. Les quinze autres séries de caméra gardent les deux résolutions à 100 %. Un passage par trajet sur cette version. Les intervalles incluent le limiteur. Ils décrivent les images du jeu, sans isoler le temps du GPU.

| Trajet | Images | Moyenne (i/s) | P99 (ms) | Maximum (ms) | Images > 20,83 ms |
|---|---:|---:|---:|---:|---:|
| Rivoli | 1 800 | 59,99 | 16,67 | 16,75 | 0 |
| Seine | 1 800 | 59,99 | 16,69 | 16,75 | 0 |
| Perth | 1 800 | 59,99 | 16,68 | 16,76 | 0 |
| Val d’Or | 1 800 | 59,99 | 16,68 | 16,79 | 0 |
| Arc · Champs-Élysées | 240 | 59,99 | 16,69 | 16,91 | 0 |
| Arc · Grande-Armée | 240 | 59,99 | 16,69 | 16,75 | 0 |

Les [vols de 30 secondes à Paris](vols.csv), les [deux passages de quatre secondes devant l’Arc](arc.csv) et les séries de quatre caméras [à Paris](cameras.csv) et [sur les deux autres cartes](controle/cameras.csv) sont chronométrés séparément. À Perth à 26,003 s, le jeu réutilise les huit dalles et livre l’image en 16,67 ms. Les captures et les comparaisons image par image sont hors chronométrage. Sur les 1 800 images de la Seine, aucune ne dépasse 17 ms. Le maximum de 16,75 ms correspond à l’image 1412 de la trace, à 23,54 s.

Le [test des reflets](miroir.csv) garde séparées les deux séries de référence qui dessinent les reflets hors champ. Les deux séries utilisant la zone visible sont à 59,99 i/s. Les deux captures de contrôle ont les mêmes pixels RVB.

### Scintillement en vol

Pour chaque version du filtre, les 42 images à 60 Hz donnent 40 comparaisons de trois images. Le [calcul](../../src/gpu/flight_stability.hpp) suit les points par reprojection à partir de la profondeur. Il rejette le ciel, l’eau, les sujets suivis, les ruptures de profondeur et les déplacements hors plage. L’indicateur est la proportion d’échantillons dont la valeur absolue de la différence seconde de luminance dépasse 16 sur une échelle de 255. Un seuil plus rarement dépassé peut aussi refléter une perte de finesse. Les colonnes de contraste donnent donc le gradient local moyen.

| Zone | Ancien taux | Nouveau taux | Contraste avant | Contraste après |
|---|---:|---:|---:|---:|
| Rivoli · vue complète | 1,12 % | 0,84 % | 4,739 | 4,524 |
| Rivoli · arcades | 1,56 % | 1,11 % | 5,891 | 5,582 |
| Seine · vue complète | 1,11 % | 0,81 % | 6,350 | 5,893 |
| Perth · vue complète | 0,69 % | 0,55 % | 3,119 | 2,937 |
| Val d’Or · vue complète | 0,41 % | 0,30 % | 5,403 | 5,017 |

Les résultats en mouvement [à Paris](stabilite.csv) et [sur les deux autres cartes](controle/stabilite.csv) sont comparés aux [mesures de Paris avant cette phase](../v53/stabilite.csv) et aux [passages documentés à Perth et au lac](../v52/stabilite.csv). Sur les arcades, le taux diminue de 28,6 % avec une perte de 5,2 % de gradient. Le [premier essai](essai/stabilite.csv) à 1,06 % et 5,538 de gradient lissait davantage. Le filtre retenu rend un peu de contraste aux barreaux. À l’arrêt, les [28 comparaisons de huit images](angles.csv) à Rivoli donnent un écart maximal nul dans les quatre zones contrôlées.

Devant le Départ des volontaires, le [passage latéral](arc-stabilite.csv) utilise la même scène et 4 593 468 échantillons comparables. L’indicateur passe de 0,091 % avec le filtre de référence à 0,037 % avec le filtre adaptatif. Le gradient passe de 3,888 à 3,682. Ce test compare les deux filtres de la version mesurée. La phase précédente ne comprenait pas ce trajet. Les mesures portent sur de courtes séquences et ne garantissent pas la disparition de tout scintillement.

### Traçabilité

Les empreintes des traces [de Paris](traces.csv) et [des vols de contrôle](controle/traces.csv) et celles des [captures locales](captures.sha256) permettent de retrouver les passages. La galerie locale se trouve dans `captures/arc-021-phase10.html` avec ses PNG. Les captures ne sont pas incluses dans le paquet du jeu. La galerie du passage précédent reste dans `captures/arc-021-phase10-controle.html` avec ses [empreintes](controle/captures.sha256). Le [premier essai de réglage](essai/vols.csv) et les mesures parisiennes de contrôle sont conservés à part.

Pour recalculer les tableaux avec les journaux du relais, sans nouveau vol, traiter séparément les deux révisions terminées.

```bash
python3 -B tools/analyse_phase9.py 2f2195c0836984aef5ea13fe --out runs/controle-phase10
python3 -B tools/analyse_phase9.py 46a12ed7785cc0aa734e60ae 1a6a9aeff56bf88ede7e7bc3 --out runs/controle-phase10-mondes
sha256sum --quiet --check docs/v54/captures.sha256
```

## Reproduire les fichiers

Pour rejouer la génération courante du maillage, Python et NumPy suffisent. Le fichier des champs de profondeur est déjà fourni. Les photos et les nuages de points ne sont nécessaires que pour refaire la reconstruction.

```bash
controle=$(mktemp -d)
python3 -B tools/paris_architecture.py --output "$controle/relief.ikd"
cmp "$controle/relief.ikd" assets/paris/relief.ikd
```

Pour repartir des acquisitions, placer dans `PHOTOS` les onze fichiers originaux de Wikimedia Commons, avec les noms exacts du manifeste, et dans `LIDAR` les deux fichiers COPC. Le script contrôle leurs empreintes SHA-256 avant calcul. Environnement de validation utilisé le 22 décembre 2026 avec Python 3.14.10, NumPy 2.5.5, OpenCV 5.1.0, SciPy 1.18.1, Pillow 13.0.0, laspy 2.7.0 et lazrs 0.9.0. La recherche d’appariements et le codage JPEG peuvent varier sur d’autres versions. Deux exécutions locales ont donné les mêmes fichiers à l’octet près.

```bash
OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=4 python3 -B tools/paris_arc_survey.py \
    --photos "$PHOTOS" --lidar "$LIDAR" --out "$controle/releve"
cmp "$controle/releve/paris_arc.npz" tools/paris_arc.npz
cmp "$controle/releve/arc.ikf" assets/paris/arc.ikf
cmp "$controle/releve/registration.json" docs/v54/registration.json
```

Les 55 contrôles CTest et 49 tests Python fonctionnent sur CPU. Les 34 modules SPIR-V et sept paires de shaders OpenGL ont aussi été contrôlés hors ligne. Les tests de contacts couvrent notamment les quatre piliers, les deux frises, les deux débords des corniches, le décollage et le passage au centre de la voûte. Les mesures matérielles portent uniquement sur Vulkan.

```bash
cmake --build build --parallel 6 --target all ikaros_gpu
ctest --test-dir build --output-on-failure --parallel 4
python3 -B -m unittest discover -s tests -p 'test_*.py'
for shader in build/gpu/*.spv; do spirv-val --target-env vulkan1.1 "$shader" || exit 1; done
sha256sum --quiet --check packaging/linux/SHA256SUMS
```
