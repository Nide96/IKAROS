# Contrôles du Forum et du centre nord

[Plan du chantier](README.md) · [Carte](Paris-Centre-Nord.html) · [Table des axes](axes.csv) · [Contacts](contacts.csv)

## Lire le relevé CPU

Le relevé découpe les 56 axes de [paris_nord.py](../../tools/paris_nord.py) en 5 533 segments de 5 m au maximum. Le linéaire de 24 653,70 m additionne des portions de rues. La carte ne propose pas de les parcourir d'une seule traite.

La [sonde](sonde.cpp) prend la cote médiane sur le terrain de couche 0, pour éviter de prendre le toit d'un passage pour le sol. Elle balaie le gabarit du drone dans les deux sens à deux hauteurs et trois déports. Dans [contacts.csv](contacts.csv), le masque est la somme des bits touchés dans au moins un sens.

| Hauteur au-dessus du sol | Axe | Déport de −70 cm | Déport de +70 cm |
| --- | ---: | ---: | ---: |
| 1,80 m | 1 | 2 | 4 |
| 3,00 m | 8 | 16 | 32 |

Un masque de 63 signifie que les six essais rencontrent la géométrie statique. **41 segments** ont ce masque et **62** présentent un contact partiel. Les autres sont omis du fichier des contacts. Les masques sont identiques avant et après la pose des boutiques. La sonde exclut les acteurs et les équipements gérés séparément, dont les devantures. L'absence de contact ne garantit pas la traversée. Un axe OSM peut aussi longer un mur, décrire des marches ou aboutir à une vraie fermeture.

Les coordonnées horizontales sont en mètres dans le repère du jeu. Pour Lambert-93, prendre X = Est − 647 900, Z = 6 862 100 − Nord et Y = altitude IGN69 − 26,9. Dans [axes.csv](axes.csv), `n` compte les segments, `forts` les masques de 63 et `ways_osm` les identifiants des voies. Les trois colonnes commerciales et de mobilier comptent les points dans un rayon de 20 m de l'axe.

## Volumes à mesurer avant toute découpe

| Passages | Masques de 63 | Repères de la carte locale |
| --- | ---: | --- |
| Grand-Cerf et Bourg-l'Abbé | 2 + 3 | Blocs 15465, 15503 et 15539. Traiter le bloc partagé 15503 en une seule opération. |
| Galerie Montmartre, Panoramas, Jouffroy, Verdeau | 2 + 11 + 7 + 5 | Les blocs 14038 et 14068 recouvrent chacun deux passages. Relever les sols de la galerie et les marches de Jouffroy, voie 655016265. |
| Brady | 11 | Blocs 14233, 14255, 14278. Séparer la voie couverte 111652425, la traversée 111652428 et le porche 111652423. |

Les numéros valent pour le relevé initial à 52 883 blocs. Depuis le canal et la [reprise du Forum](../v83/README.md), la carte compte 52 922 blocs. Recalculer les indices si les calques amont changent. Réutiliser le [relevé du Marais](../../tools/paris_maraisrues_survey.py) et vérifier chaque seuil aux deux extrémités. Conserver les protections des monuments et les points d'appui des verrières.

## Géométrie et animation du Forum au 25 décembre

Les chiffres de cette section et le chronométrage du 25 décembre concernent la première implantation. Voir [la galerie en retrait et les ailes de la Canopée](../v83/README.md) pour les cotes, tests et indices actuels.

Le calque [forum.ikh](../../assets/paris/forum.ikh) ajoute huit blocs au patio existant. Les boutiques occupent 37,4 m de rive est, de u = 55 à 58,55 m, sur le sol à Y = 1,12 m. Le centre de chaque entrée laisse un couloir de 2,10 m jusqu'à u = 57,60 m avant le comptoir. La géométrie compte 3 122 triangles permanents, 8 964 à moins de 132 m et 6 136 à moins de 58 m. La lumière indirecte locale de Vulkan utilise 41 × 17 × 109 sondes. Le jeu charge le résultat préparé hors ligne.

Le [test du Forum](../../tests/forum.cpp) balaie les accès 784 fois. Sur 120 s simulées, il vérifie 7 200 positions de corps et de sol et 4 320 positions de sacs. La distance minimale mesurée entre les centres des nouveaux personnages du rez-de-patio vaut 0,95 m. Le [test des coursives](../../tests/halles_social.cpp) vérifie séparément 135 profils de déplacement, dont 28 nouveaux. Les contrôles de collision utilisent le même temps que l'animation.

## Reproduire les fichiers hors ligne

Depuis la racine d'une copie de développement déjà compilée, utiliser Python 3.11 ou plus récent avec osmium, pyproj, Shapely 2 et NumPy. Le relevé s'appuie sur le même extrait que les [vitrines de la 0.23](../v66/vitrines.md). Le SHA-256 de `paris.osm.pbf` est `aaae1985604d779a10a1df4229d91ee39643dfaaad2c6b8750d950abbb9af920`. Les extractions et bases adaptées sont sous ODbL 1.0, © [contributeurs d'OpenStreetMap](https://www.openstreetmap.org/copyright).

```sh
out=$(mktemp -d)
source_osm=.work/phase3-023/furniture
export PYTHONPATH="tools${PYTHONPATH:+:$PYTHONPATH}"

cmake --build build --target ikaros_shop_probe
python3 -B tools/paris_forum.py --out "$out/forum.ikh" --doors "$out/forum_doors.inc"
python3 -B tools/storefronts.py --canal --source "$source_osm" \
    --work "$out" --probe "$PWD/build/ikaros_shop_probe"
cmp assets/paris/forum.ikh "$out/forum.ikh"
cmp src/forum_doors.inc "$out/forum_doors.inc"
cmp src/storefront_data.inc "$out/storefront_data.inc"

for nom in sonde clients
do
    c++ -std=c++20 -O2 -Isrc -I/usr/include/freetype2 "docs/v82/$nom.cpp" \
        -lz -pthread -lglm -lSDL3 -lepoxy -lEGL -lfreetype -lpng16 -lturbojpeg -o "$out/$nom"
done
python3 -B docs/v82/releve.py "$source_osm/paris.osm.pbf" "$out/sonde" "$out"
python3 -B docs/v82/patio.py "$out/clients" "$out/Forum-des-Halles.html"
```

Le mode `--canal` reprend d'abord les quartiers historiques. Il réserve les abords des passages couverts, filtre les points privés et retient les axes publics à moins de 17 m. La [sonde commerciale](../../tools/storefront_probe.cpp) projette les points sur le premier mur utilisable et contrôle le dégagement, la pente et les conflits avec les autres objets. Sur 606 candidats supplémentaires, 226 sont placés, puis 135 autres pour la [seconde étape](canal.md). Les 331 identifiants parisiens existants sont conservés. Une enseigne fictive peut changer pour éviter la répétition de son nom à proximité. Le tableau de Perth est recopié à l'identique.

Si la géométrie change, recalculer la lumière dans un dossier de travail avec Embree après avoir intégré les nouveaux fichiers et reconfiguré CMake. Les révisions de Paris et Perth dépendent des mêmes en-têtes. Contrôler les ressources et mettre à jour le manifeste avant livraison.

```sh
cmake --build build --target ikaros_local_light
build/ikaros_local_light paris "$out/light" 7
build/ikaros_local_light perth "$out/light" 7
ctest --test-dir build --output-on-failure -R '^(forum|forum_surface|halles|halles_social|storefront|chatelet|gpu_local|local_bake|gpu_budget)$'
sha256sum --quiet -c packaging/linux/SHA256SUMS
```

## Essai matériel du 25 décembre 2026

Mesure sur **AMD Radeon 780M Graphics (RADV PHOENIX)**. Le pilote radv et Wayland sont identifiés aux trois contrôles Vulkan et dans le rapport. Une passe hors écran en 1 920 × 1 200, profil Moyen dynamique, MSAA 4×, TAA, 60 FPS maximum, circulation active, FPV Acro, temps clair. Les intervalles incluent la simulation et l'attente de fin du travail GPU.

| Zone | Images | Moyenne | P99 | Maximum | Plus de 20 ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Halles et Châtelet | 7 200 | 59,74 FPS | 18,32 ms | 20,78 ms | 2 |
| Dont départ, Canopée et Lescot | 1 920 | 59,98 FPS | 16,73 ms | 17,26 ms | 0 |
| Dont Canopée seule | 1 080 | 59,99 FPS | 16,69 ms | 16,91 ms | 0 |

Les positions correspondent à la référence physique CPU sur 1 193,94 m. La scène est restée à 100 % et les reflets à 90 % minimum. La trame la plus longue est à Rivoli à 82,40 s. Le vol passe au-dessus du patio. Il ne mesure ni les intérieurs en vol libre ni le parcours vers les faubourgs et ne donne pas les performances en plein écran.

Le premier essai est exclu. La réinitialisation du budget après les 72 images de préchauffage perdait le limiteur du profil Moyen. Le [protocole corrigé](../../src/gpu/halles_benchmark.hpp) rétablit ce profil et le vérifie au départ. Le [vérificateur de trajectoire](../../tools/verifier_halles.py) garde ses critères.
