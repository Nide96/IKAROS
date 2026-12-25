# Reconstruction hors ligne des toitures de Paris

Les cinq archives utilisées par IKAROS sont déjà dans `assets/paris`. Le jeu n’ouvre ni les nuages de points ni les fichiers de travail. Cette procédure sert à contrôler les données, à refaire une livraison ou à étudier les [résultats sur la carte](../../docs/v63/toitures.md).

## Données nécessaires

Les commandes partent de la racine du dépôt. Le dossier de travail d’origine est `.work/toits-paris`. Les données brutes, les modèles intermédiaires et la sauvegarde de la carte antérieure sont locaux. Un dépôt cloné seul ne suffit pas à reproduire cette édition.

| Inventaire | Emplacement et contenu |
|---|---|
| [Carte de départ](original.sha256) | `initial/assets/paris` sous le dossier de travail ou le chemin passé à `--original`. Les 82 fichiers comprennent `metro.iks` et ses deux suites, 78 archives IKH et `roofs.json.gz`. Bastille et Nation doivent être présentes avant le traitement. |
| [Bâtiments et images](aerial.sha256) | Sous `.work/paris/data` et `.work/paris-est/data` à la racine du projet. Les 65 fichiers de bâtiments et 76 orthophotographies viennent des collectes [Paris](../paris_fetch.py) et [Est](../paris_est_survey.py). Une livraison IGN plus récente peut présenter des différences. |
| [Nuages de points](lidar.sha256) | Dans `lidar/` sous le dossier de travail. Les 115 dalles LAZ relèvent de la [campagne IGN LiDAR HD](https://www.data.gouv.fr/datasets/nuages-de-points-lidar-hd) 22LHDKE, édition du 6 juin 2025, en Lambert-93 et IGN69. |
| [Modèles mesurés](city.sha256) | Pour `--models`, fournir le dossier contenant les 39 sous-dossiers de secteurs. Chacun doit conserver son fichier `ok` donnant les noms des dalles et le fichier `city/*.city.jsonl` de la livraison d’origine. |

Les empreintes SHA-256 sont contrôlées avant réutilisation des sources. Le mode normal ne télécharge rien. L’option `--fetch` de `verify` ou `build` permet d’obtenir uniquement les dalles LAZ manquantes auprès de l’IGN. Une dalle existante avec une mauvaise empreinte provoque un arrêt. Les autres inventaires doivent déjà être présents.

## Environnement et contrôles

Le calcul est effectué sur CPU. La préparation utilisée ici repose sur Python 3.14.10 avec NumPy 2.5.5, SciPy 1.18.1, Shapely 2.2.0, pyproj 3.8.0, Rasterio 1.5.2, Pillow 13.0.0, laspy 2.7.0, lazrs 0.9.0, mapbox-earcut 2.1.0 et requests 2.34.2. Ces versions décrivent l’environnement contrôlé. Les tests de la carte livrée dans `tests/test_paris_toits.py` utilisent seulement la bibliothèque standard.

```sh
export PYTHONPATH="$PWD/tools"
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1
python3 -m unittest discover -s tests -p test_paris_toits.py
python3 -m unittest paris_toits.test_geometry
python3 -m paris_toits verify --models .work/toits-paris/work
```

La commande `verify` vérifie les sources et, si demandé, les empreintes des modèles. Lors de la reconstruction, les listes de dalles de chaque fichier `ok` doivent correspondre aux emprises du secteur. Garder les assertions Python actives.

## Contrôler ou regrouper les 39 secteurs déjà reconstruits

Choisir un nom qui n’existe pas pour chaque destination. Les sorties ne remplacent jamais directement les fichiers installés. Les commandes suivantes utilisent les sous-dossiers de travail existants, dont `source`, `proof`, `verified` et `delivery`.

```sh
python3 -m paris_toits audit --output .work/controle-toitures
python3 -m paris_toits pack --jobs 2 --output .work/livraison-toitures
```

L’audit produit `bilan.json`, `secteurs.csv`, `coverage.json` et `preserved-flat.csv`. Ce dernier inventorie les anciens plats conservés avec le motif de la décision. Le regroupement ajoute les quatre parties de `metro.iks` et `toits.ikh` dans le sous-dossier `paris/`. Les rapports sont alors placés sous `audit/`. L’archive complémentaire dépend des identifiants, du nombre de faces et des tailles des blocs antérieurs. Conserver ensemble le lecteur correspondant, les secteurs déjà installés et les cinq fichiers produits.

Pour vérifier une livraison contre la carte locale, comparer les cinq fichiers sans les installer.

```sh
for f in metro.iks metro.iks.1 metro.iks.2 metro.iks.3 toits.ikh
do
    cmp ".work/livraison-toitures/paris/$f" "assets/paris/$f" || exit 1
done
```

## Repartir des relevés

Choisir un dossier de travail neuf et prévoir environ 55 Gio d’espace libre pour un calcul complet. Les seuls LAS intermédiaires de cette édition représentent environ 27 Gio. On peut préparer le sous-dossier `lidar` avec des copies locales ou un lien vers un cache complet. Dans l’exemple, les sources et les modèles sont lus dans le premier dossier. Les résultats vont dans deux emplacements distincts.

```sh
initial="$PWD/.work/toits-paris"
travail="$PWD/.work/nouveaux-toits"
mkdir "$travail" &&
ln -s "$initial/lidar" "$travail/lidar" &&
python3 -m paris_toits build --jobs 2 \
    --work "$travail" \
    --original "$initial/initial/assets/paris" \
    --models "$initial/work" \
    --output "$PWD/.work/nouvelle-livraison"
```

Pour reconstruire aussi les modèles CityJSONSeq, remplacer l’option `--models` et sa valeur par `--roofer /chemin/vers/roofer` dans un autre dossier neuf. La commande appelle [Roofer 1.0.0](https://github.com/3DBAG/roofer/releases/tag/v1.0.0) en LoD 2.2. Un nouveau calcul peut changer la triangulation de certaines surfaces. Comparer les emprises acceptées, les résidus et les géométries avant de conclure à l’identité des fichiers.

## Panorama parisien de la 0.23

Le jeu charge deux couches de fond, `horizon.ikv` pour le sol et `ilots.ikv` pour l’architecture. Le sol suit le relief sous les édifices. Les bâtiments proches, les collisions, les terrasses du Tertre et les modèles résidents de la tour Eiffel, de Montparnasse et du Sacré-Cœur conservent leurs données propres.

Depuis la racine du dépôt, après avoir produit les intermédiaires des toitures et préparé les archives des quartiers, on peut comparer une nouvelle génération dans un dossier séparé.

```sh
cmake --build build --target ikaros_panorama
sortie=$(mktemp -d .work/panorama-XXXXXX)
build/ikaros_panorama tools/paris-200.csv "$sortie/horizon.ikv" "$sortie/controle.csv" "$sortie/sol.dm"
python3 -m tools.paris_toits.panorama "$sortie/sol.dm" "$sortie/ilots.ikv" \
    --root .work/toits-paris --districts assets/paris --audit "$sortie/toitures.csv"
cmp "$sortie/horizon.ikv" assets/paris/horizon.ikv
cmp "$sortie/ilots.ikv" assets/paris/ilots.ikv
```

Le calcul lit les emprises Lambert-93, les tableaux `verified`, `source` et `delivery` de la série IGN, les archives IKH et le [registre des 200 lieux](../paris-200.csv). Les 100 repères complémentaires proviennent d’OpenStreetMap. Les [attributions et les licences](../../assets/paris/NOTICE.txt) accompagnent la carte. Le registre guide la densité géométrique autour des points d’intérêt.

* Les 51 841 bâtiments ordinaires reprennent les couleurs du maillage proche. Pour 50 996 d’entre eux, la série contient aussi un échantillon exploitable sur orthophoto. Les autres gardent la teinte du matériau local. La version IKB2 stocke la luminosité moyenne et l’écart rouge-bleu de la toiture dans deux octets par sommet. Le moteur réutilise les deux canaux UV existants. Il sait aussi ouvrir IKB1 avec sa teinte de zinc par défaut.
* À moins de 95 m du bord des secteurs, les profils peuvent reprendre les points hauts et les égouts de toiture du modèle local. Chaque nouveau sommet doit se trouver dans un triangle du toit, en respectant les cours conservées par la simplification. Si la géométrie ou les contrôles d’altitude échouent, le volume simplifié précédent reste en place.
* Le contrôle compare les deux profils sur la médiane des cellules de 1 m classées « bâtiment », après rejet des cellules à forte dispersion. Les 2 315 toits retenus donnent un écart absolu moyen de 0,904 m contre 2,239 m auparavant sur 328 961 cellules. Ces chiffres mesurent l’ajustement au même relevé utilisé pour la sélection et portent uniquement sur les toits retenus. Le CSV liste les candidats mesurés et le choix final.
* Les silhouettes ajoutées proviennent de 50 archives de quartiers, de six ensembles hauts du [complément des sept sites](../../docs/v73/sommets.md) et de six parties de la [butte Montmartre](../../docs/v73/butte.md). Le constructeur contrôle la hauteur au droit des cinq anciennes emprises du funiculaire, de Saint-Pierre et du musée avant de les remplacer dans le panorama. Les grandes formes sont regroupées par cellules de 1,25 m, puis de 40 cm près des sommets élevés. Ces édifices conservent leurs couleurs propres sur les dômes, vitrages et flèches. Le couple d’octets nul réserve ce traitement aux silhouettes spéciales.

Le test CPU `panorama` écrit `panorama-qa/couverture.csv` dans le dossier de compilation. Les 200 zones ont du relief affiné. Les îlots comprennent au moins un sommet dans 143 périmètres, 176 avec une marge de 45 m et 195 avec une marge de 95 m. En incluant les monuments résidents visibles à grande distance, 156 périmètres ont directement de la géométrie bâtie. Les deux bassins des Tuileries, l’Orangerie, Iéna et la Concorde restent sans sommet d’îlot dans la marge de 95 m. Une présence dans le périmètre mesure la couverture, sans certifier la fidélité de chaque monument.

## Limites de la vérification des toitures proches

Le contrôle a reproduit la géométrie source, les 39 inventaires d’emprises, les correspondances et les accessoires à partir des 82 fichiers de départ. Le décodage de la dalle 650/6864 et le classement de ses points ont été comparés aux intermédiaires. Le reste de ce contrôle utilise les dalles déjà préparées. Pour six secteurs, les tableaux de livraison ont été comparés élément par élément en réutilisant les modèles d’origine. Ce contrôle est distinct du regroupement de la totalité des secteurs.

La vérification du lot complet par `pack` a reproduit à l’octet près les cinq fichiers installés et les quatre rapports d’audit. Un essai séparé avec un nouveau calcul de Roofer sur trois secteurs a retrouvé les mêmes emprises retenues avec quelques différences de triangulation. Les écarts verticaux du [bilan](../../docs/v63/toitures.json) décrivent l’ajustement aux données de reconstruction, qui ont aussi servi à sélectionner les candidats. Une validation indépendante nécessiterait un autre relevé.
