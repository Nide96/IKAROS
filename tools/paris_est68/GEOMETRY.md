# Paris Est · fabrication de belleville.ikh

La géométrie complète le fond de la 0.67 par deux bandes de 2 560 m de large. Les 280 cellules natives de 128 m couvrent 4,58752 km², marge de décor comprise. Seuls 1,64484 km² de cette emprise manquaient dans le domaine de vol proposé. Les limites de la simulation restent définies dans le moteur.

| Bande | X en mètres | Z en mètres, positif au sud | Cellules |
| --- | --- | --- | ---: |
| Belleville | 6 144 à 8 704 | −2 304 à −1 024 | 200 |
| Reuilly | 6 144 à 8 704 | 1 792 à 2 304 | 80 |

L’origine du jeu est le point Lambert-93 (647900, 6862100). L’altitude locale vaut l’altitude IGN69 moins 26,9 m. La couche 0 porte le relief, la couche 1 le bâti et la couche 3 les arbres. Le moteur en déduit les contacts avec les mêmes sommets que ceux du rendu. Le nouvel index IKH1 commence au bloc 54 533 après `galeriefpv.ikh`. Les fichiers précédents restent intacts.

## Sources et limites

- Le LiDAR HD de l’IGN fournit les points au sol, les retours du bâti et les cimes. Les huit dalles COPC sont listées dans `extract.py`. Les points disponibles couvrent tout le supplément de vol. La partie éloignée du décor sans relevé prolonge le relief voisin par interpolation et lissage. Les cellules masquées par le bâti sont aussi interpolées.
- Le MNT IGN existant dans la bande sud sert au raccord de la première rangée de textures. Le trait de rive provient des surfaces hydrographiques de la BD TOPO IGN utilisées par la carte principale. Les triangles intégralement sous la Seine sont retirés.
- Les contours OpenStreetMap conservent les cours et les murs mitoyens. Les hauteurs des 6 387 surfaces de bâti découpées proviennent de 4 826 estimations LiDAR, de six hauteurs et de 1 032 nombres d’étages OSM, puis de 523 estimations par surface de parcelle. Les volumes, pentes, couleurs et ouvertures sont des interprétations de ces données.
- Les Arbres de Paris de la Ville de Paris fournissent 2 456 plantations. Les 2 634 autres arbres représentent des maxima du couvert végétal LiDAR. Leur position indique une cime probable. Les racines sont placées à 26 cm sous le triangle réellement empaqueté.
- Les repères et dates de ces sources ne garantissent pas la présence actuelle de chaque arbre ou bâtiment. Les mesures de terrain peuvent inclure des écarts sur les talus, les quais et les ouvrages superposés.

Les données IGN relèvent de la Licence Ouverte 2.0. Les données de la Ville de Paris et des contributeurs d’OpenStreetMap relèvent de l’ODbL 1.0. Les détails de l’attribution sont regroupés dans la notice de la carte.

## Reconstruction hors ligne

> Ces étapes documentent la fabrication des décors. Pour jouer ou compiler la version publique, les ressources sont déjà fournies. Les chemins sous `.work/` correspondent aux données sources et aux environnements de génération conservés séparément. La compilation réassemble les fragments et vérifie leur empreinte avec [CMake](../maps.cmake).

Les commandes ci-dessous partent de la racine du dépôt local. Le dossier `app` contient la copie de travail complète. Le Python de fabrication nécessite NumPy, SciPy, Shapely 2.1 ou plus récent, pyproj, Pillow, rasterio, laspy avec lazrs, osmium et les dépendances des outils de Paris.

```sh
d=.work/phase16
code="$d/app/tools/paris_est68"
export PYTHONPATH="$PWD/.work/rivoli/pkg:$PWD/.work/phase3-023/furniture/deps:$PWD/$d/app/tools"
py=.work/paris/env/bin/python
mkdir -p "$d/terrain" "$d/data"
"$py" -B "$code/extract.py" .work/toits-paris/lidar "$d/terrain"
osm=.work/phase3-023/furniture/paris.osm.pbf
"$py" -B "$code/plots.py" "$osm" "$d/terrain/plots.jsonl"
"$py" -B "$code/intensity.py" .work/toits-paris/lidar "$d/data"
"$py" -B "$code/roads.py" "$osm" "$d/data/roads.jsonl"
"$py" -B "$code/cover.py" "$osm" .work/paris-est/data/les-arbres.csv "$d/terrain/plots.jsonl" "$d/data"
"$py" -B "$code/surfaces.py" "$d/data" "$d/terrain" .work/paris-est/data "$d/app/assets/paris"
```

Les 84 cases externes de 256 m prolongent le cache roulant. Le masque de voirie IKR3 a un pas de 1 m et la texture IKJ3 un pas de 50 cm. Le fichier `faubourg` garde la priorité pour les 96 cases centrales. Les 24 nouvelles cases de la bordure est utilisent les orthophotographies IGN du cache local. Les 60 autres utilisent les classes du LiDAR et les contours OSM pour attribuer les couleurs. L’intensité laser, les masques de végétation et les ombres de proximité modulent ce fond. Il s’agit d’une approximation, notamment aux pieds des bâtiments sans retours au sol.

La fabrication des surfaces doit fournir `data/albedo.png` dans le même dossier de travail que `terrain`. Cette image de 2 560 × 4 608 pixels à 1 m par pixel commence en (6144, −2304), nord en haut. Une fois cette image et le fond de la 0.67 présents, construire puis contrôler le résultat avant intégration.

```sh
"$py" -B "$code/build.py" .work "$d/terrain"
"$py" -B "$code/check.py" "$d/terrain/assembled.ikh" .work
cmp "$d/terrain/assembled.ikh" "$d/app/assets/paris/belleville.ikh"
```

Le contrôle relit l’archive compressée et les index de la carte, compare les raccords du terrain avec les bords existants, vérifie la couverture de chaque cellule à sec, contrôle les racines et mesure les recouvrements des pans de toiture. Le script ne sollicite aucun moteur graphique. Le recalcul d’éclairage et les mesures en vol restent des opérations séparées.

La première rangée des façades en pente suit le niveau du sol de la première baie. Le bit 5 du matériau 15 distingue les murs à soubassement plein. Les autres bâtiments gardent leur matériau. Pour la [marge de décor](horizon/README.md), générer ensuite `lointain.ikh` à partir de cette géométrie.
