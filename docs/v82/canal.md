# Du 9ᵉ au canal Saint-Martin

[Carte interactive des quais](Canal-Saint-Martin.html) · [Liste des axes](axes-canal.csv) · [Points de contrôle](contacts-canal.csv) · [Première étape aux Halles](README.md)

## Décoller au bord de l'eau

Dans la version de développement, ouvrir **Vol → Paris → Vol libre → 44 · Canal Saint-Martin**. Le nouveau départ se trouve quai de Jemmapes, face à la passerelle Arletty. Les 43 départs parisiens précédents gardent leur numéro.

```sh
./jouer.sh --vulkan --medium --paris 44
```

- **Face à la passerelle**, monter de quelques mètres pour voir l'enseigne et la ferronnerie. Poursuivre au nord en survolant les portes des Récollets.
- **À hauteur de quai**, observer les groupes qui se retournent vers l'eau pour prendre une photo. Près de la rue Louis Blanc, les deux derniers circuits suivent les trottoirs hauts.
- **Vers République**, reprendre le canal vers le sud en direction de la rue du Faubourg du Temple. Les bassins sont à des hauteurs différentes. Reprendre de l'altitude devant les ponts dont le passage inférieur n'a pas été modélisé.
- **Dans le 9ᵉ**, suivre la rue Cadet vers Richer, puis reprendre la montée des Martyrs vers Trudaine. Les acheteurs ralentissent et regardent les vitrines. Sur la carte, le filtre Cadet et Martyrs isole les promenades de ce secteur.

La carte affiche les axes des promenades en pointillés verts et les 135 nouvelles devantures en bleu foncé. Le bouton **Départ 44 · Arletty** cadre la passerelle. **Sous le pont Maria Pacôme** montre en bleu le passage vérifié sur 48 m, à la hauteur de la rue Louis Blanc. Les contours bleus de l'eau reprennent la cartographie de surface d'OpenStreetMap. Les volumes simulés s'arrêtent aux ouvrages et aux zones conservées.

### Vol automatique du canal

```sh
./jouer.sh --vulkan --visite-canal
```

Cette [visite FPV](../../src/canal_course.hpp) utilise le contrôleur Acro à 480 Hz. Le drone quitte le quai de Jemmapes et suit le canal sur 1 191 m. Il passe sous la passerelle Arletty à 8 s, sous la passerelle Michèle Morgan à 20 s et sous le pont Maria Pacôme à 83 s. Demi-tour au-dessus du bassin Louis-Blanc. La visite dure 120 secondes de simulation. Le temps réel dépend du débit du rendu. Échap interrompt la visite.

Pour mesurer exactement ce vol en Vulkan Extrême 110 % sur la 780M, utiliser le [relais du ThinkPad](../v16/relais-780m.md) après avoir vérifié son état. La mesure en plein écran exige une sortie de 1 920 × 1 200, avec scène et reflets à 2 112 × 1 320, ombres de 3 072 pixels, MSAA 4× et TAA. Le moteur ne limite pas le débit. Garder la fenêtre active pendant le vol. La perte du focus interrompt la mesure. Les 72 images de préchauffage précèdent la mesure et le [vérificateur](../../tools/verifier_halles.py) compare chaque image à la référence physique CPU.

```sh
python3 tools/codex_780m.py etat
python3 tools/codex_780m.py demander --sdl-gpu --chrono-canal --passes 1 --attendre
```

## Résultats en plein écran du 25 décembre 2026

Le jeu identifie **AMD Radeon 780M Graphics (RADV PHOENIX)** aux trois contrôles Vulkan et dans le rapport. Wayland, radv, affichage immédiat, ciel dégagé et circulation active. Le vérificateur a confirmé les dimensions de rendu et de réflexion sur chaque image.

| Secteur du vol | Images | FPS moyens | P99 en ms | Maximum en ms |
| --- | ---: | ---: | ---: | ---: |
| Départ et Arletty | 780 | 71,99 | 16,79 | 18,94 |
| Écluses et Récollets | 1 920 | 84,36 | 15,00 | 17,06 |
| Valmy et Combat | 1 860 | 87,25 | 15,21 | 18,90 |
| Maria Pacôme et Louis Blanc | 2 640 | 102,36 | 14,78 | 26,71 |
| **Trajet complet** | **7 200** | **89,21** | **15,67** | **26,71** |

Les 7 200 images correspondent à la trajectoire CPU. La mesure a duré 80,70 s réelles pour 120 s simulées. Sur ce seul passage, 16 images dépassent 16,67 ms. Une seule dépasse 20 ms, à 90,52 s de simulation sur le bassin Louis-Blanc. Aucune ne dépasse 33,33 ms. Le débit mesuré est celui du moteur, indépendamment de la fréquence de rafraîchissement de la dalle. Ce parcours ne traverse ni le Forum ni le 9ᵉ.

### Vérification visuelle

Les 44 séquences de départ parisiennes, les 200 lieux du catalogue et 26 vues supplémentaires proviennent de cette série de contrôle. Les treize vues du secteur comprennent les deux rives, les deux franchissements détaillés et les rues Cadet, des Martyrs et Richer. Le lot précédent s’est interrompu à cause de fichiers d’éclairage incompatibles après la modification de la carte. Pour mettre à jour ces fichiers, reconfigurer CMake et recompiler `ikaros_local_light` après toute modification des calques, puis suivre la [procédure d’éclairage](controle.md).

## Étendue et densité

| Secteur | Axes | Linéaire cumulé | Devantures supplémentaires | Segments sondés |
| --- | ---: | ---: | ---: | ---: |
| Cadet et Martyrs | 11 | 8 169 m | 47 | 1 808 |
| Magenta et gare de l'Est | 9 | 7 826 m | 29 | 1 763 |
| République et faubourg du Temple | 11 | 5 152 m | 34 | 1 160 |
| Canal et passerelles | 11 | 3 774 m | 4 | 838 |
| Louis-Blanc et Stalingrad | 8 | 4 137 m | 21 | 927 |
| **Seconde étape** | **50** | **29 059 m** | **135** | **6 496** |

Les quais de Valmy et de Jemmapes représentent respectivement 1 753 m et 1 690 m. La [liste des voies](../../tools/paris_canal_axes.py) reprend quatre axes à la limite du relevé précédent. Avec les Halles et les Grands Boulevards, les deux relevés couvrent **102 noms de voies** et 53,71 km cumulés. Ils mesurent les axes étudiés, y compris les portions qui restent à détailler.

Sur 520 points commerciaux candidats, le contrôle du sol, de la façade et des dégagements en retient 135, dont 94 restaurants, 24 cafés, 7 boulangeries, 6 librairies et 4 fleuristes. Les passages et les ponts restent dégagés de ces ajouts. Les deux étapes portent le total parisien à 692 devantures et 11 tables. Les enseignes sont fictives.

| Promenades | Parcours | Personnages | Détail |
| --- | ---: | ---: | --- |
| [Quais](../../src/canal_walks.hpp) | 25 | 174 | 82 sur Valmy et 92 sur Jemmapes |
| [9ᵉ](../../src/cadet_walks.hpp) | 18 | 138 | 57 aux Martyrs, 44 à Cadet, 17 à Richer, 11 à Trudaine et 9 à Notre-Dame-de-Lorette |

Les deux ensembles ajoutent 312 marcheurs. Seuls les personnages proches du drone entrent dans le calcul visuel. Les terrasses et les 43 nouveaux personnages du Forum sont comptés à part. Les parcours font des boucles locales et les passants réagissent au drone.

## Limite de vol et relief

Le bord de vol initial traversait les deux quais. Le [calcul de la limite](../../src/paris.hpp) réunit désormais le disque d'origine, le prolongement vers Nation et une bande de 604 m de rayon autour du segment X = 5 500 m, Z de −2 780 à −1 500 m. L'union projetée couvre **53,81 km²**, contre 52,25 km² auparavant. La mesure par union géométrique compte les recouvrements une seule fois. L'essai en mode Sport traverse la jonction à pleine vitesse à 160 m de cote de jeu, atteint le freinage après Stalingrad et vérifie le retour.

Le [calque des bassins](../../tools/paris_bassins.py) conserve le [secteur des Récollets](../v63/reperes.md). Il ajoute **26 762 m² d'eau** en 16 surfaces, à sept cotes estimées entre 1,96 et 20,07 m dans le repère du jeu. Les sas illustrent un état fixe. Le travail corrige 18 dalles de terrain et 19 arbres dont les pieds tombaient dans l'eau. Les zones de ponts sont conservées et le bassin de la Villette reste à traiter.

La [passerelle Arletty](../../tools/paris_canal_detail.py) garde son tablier et son escalier simplifié. Les pièces nouvelles comprennent deux seuils par rive, des ferrures, des rivets, une plaque et des éléments d'arc. Deux lampadaires génériques traversaient le cheminement. Les 96 triangles concernés ont été enlevés et les deux sources de lumière replacées dans les lanternes. Les 14 239 paires de décorations d'hiver gardent les mêmes coordonnées.

Au [pont Maria Pacôme](../../tools/paris_pacome.py), le terrain nu plongeait de 5,67 m sous la route. Le tablier se fonde sur le contour OSM 1016396881 et 5 400 retours de classe 17 de la dalle IGN 0653_6865. Sur 633 points proches de l'axe de la voie principale, l'écart absolu au profil parabolique est de 1,5 cm en médiane et de 4,7 cm au 95ᵉ percentile. Ces points ont servi au réglage. Les trottoirs, les appuis, les poutres et les garde-corps restent une interprétation. L'emprise souterraine OSM 250823005 relie le bassin du Combat au bassin Louis-Blanc sur un même plan d'eau de 11 758 m².

## Contrôles et limites

- La [sonde statique du plan](controle.md) signale huit segments touchés sur les six trajectoires et 45 partiellement touchés. Elle mesure les tabliers d'Arletty et de Maria Pacôme avec le maillage de collision. Ailleurs, elle part du terrain nu et peut donc repérer des ponts depuis le fond du canal. Le [contrôle des deux ouvrages](../../tests/canal_footbridge.cpp) vérifie séparément le passage bas, les surfaces d'eau, les marches, la chaussée et les obstacles. Les essais de traversée sous Maria Pacôme ont également contrôlé 324 passages sur 48 m dans les deux sens.
- Sur la carte de travail avec les bassins, les 45 070 points en eau ont une collision d'immersion à la cote prévue. Le contrôle de 42 331 points de terrain hors découpe donne un écart maximal inférieur à 0,5 mm. Les triangles des plans d'eau représentent une géométrie de jeu, sans modèle hydraulique.
- Sur 120 s de simulation, les [quais](../../tests/canal_walks.cpp) passent 20 880 vérifications de dégagement et 23 755 poses de pied. Les [promenades du 9ᵉ](../../tests/cadet_walks.cpp) passent 41 400 vérifications de corps et 47 074 poses de pied. Les écarts maximaux au pied posé restent inférieurs à 2,6 cm sur ces deux essais.

## Reproduction hors ligne

Reprendre les [prérequis du relevé](controle.md). L'ordre des calques est `forum.ikh`, `bassins.ikh`, puis `canaldetail.ikh`. Depuis la [reprise du Forum](../v83/README.md), le premier ajout au canal part du bloc 52 906 et le second du bloc 52 918. La carte finale compte 52 922 blocs. Refaire le calque des bassins avant le détail de la passerelle lorsque les emprises changent. La commande suivante permet de vérifier une copie déjà intégrée.

```sh
out=$(mktemp -d)
export PYTHONPATH="tools${PYTHONPATH:+:$PYTHONPATH}"
source_osm=.work/phase3-023/furniture
cmake --build build --target ikaros_shop_probe canal_test canal_footbridge_test
python3 -B tools/paris_pacome.py .work/paris100/lidar/LHD_FXX_0653_6865_PTS_LAMB93_IGN69.copc.laz "$source_osm/paris.osm.pbf"
python3 -B tools/paris_bassins.py "$source_osm/paris.osm.pbf" --out "$out/bassins.ikh"
cmp "$out/bassins.ikh" assets/paris/bassins.ikh
python3 -B tools/paris_canal_detail.py --out "$out/canaldetail.ikh"
cmp "$out/canaldetail.ikh" assets/paris/canaldetail.ikh
python3 -B tools/paris_canal_lights.py --out "$out"
python3 -B tools/storefronts.py --canal --source "$source_osm" --work "$out" --probe "$PWD/build/ikaros_shop_probe"
cmp "$out/storefront_data.inc" src/storefront_data.inc
c++ -std=c++20 -O2 -Isrc -I/usr/include/freetype2 docs/v82/sonde.cpp \
    -lz -pthread -lglm -lSDL3 -lepoxy -lEGL -lfreetype -lpng16 -lturbojpeg -o "$out/sonde"
python3 -B docs/v82/releve.py "$source_osm/paris.osm.pbf" "$out/sonde" "$out" --canal
ctest --test-dir build --output-on-failure -R '^(paris|canal|canal_footbridge|canal_walks|cadet_walks|reperes|storefront|preview_path|launch_menu)$'
```

Emprises et axes © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), bases adaptées sous [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). [Sources du relief et de l'ouvrage initial](../../assets/paris/NOTICE.txt).
