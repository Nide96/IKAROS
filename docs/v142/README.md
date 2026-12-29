# IKAROS 0.58-dev · Paris

## Trouver une façade

Lance `./jouer.sh --ma-rue`. La carte peut reprendre ton dernier point de départ. Avec **N**, cherche la rue Montorgueil, la rue de Rome ou l’avenue de Suffren. Les [500 pans](facades.csv) sont répartis sur 122 voies dans 12 secteurs. Pour voir les menuiseries et les garde-corps en retrait, monte vers le troisième étage puis approche-toi à quelques mètres de la façade. Les commerces et les entrées sont conservés.

Pour une rue étroite, commence par la rue Montorgueil. Les quatre pans de cette rue se trouvent entre 48,86462° et 48,86561° nord. Le groupe de trois façades tout au nord de cet intervalle permet de comparer la pierre, l’enduit et la brique dans un même passage.

## Génération

Le générateur emploie les neuf familles de matériaux du rendu existant, le nombre de travées et les coordonnées de chaque pan. Les dimensions viennent du maillage du jeu. Le repérage initial a croisé les voies et bâtiments de la BD TOPO IGN avec les métadonnées Panoramax en cache via DuckDB. Les positions des voies et les noms servent de repères approximatifs. La colonne `candidates` compte les points de prise de vue à moins de 35 m du milieu, côté rue, sans garantie de visibilité. Elle ne modifie pas les matériaux. Il n’y a ni nouvelle texture photographique, ni requête de données en vol. Voir les [crédits des sources](../../CREDITS.md).

La liste reproductible [paris_500.csv](../../tools/paris_500.csv) désigne les paires de triangles par bloc et par index. Elle fixe les graines et les altitudes attendues. À chaque génération, les ancrages sont vérifiés sur les blocs d’origine et les secteurs remplacés sont exclus. Les 50 pages historiques restent en tête de l’archive. Chaque nouvelle façade occupe deux pages, celle des silhouettes à 132 m et celle des finitions à 58 m. Les rayons pilotent le chargement à proximité, avec les marges du moteur.

Depuis la racine des sources, avec Python et NumPy, vérifier la reproductibilité sans modifier la carte.

```bash
python3 -B tools/paris_ornements.py
tmp=$(mktemp)
python3 -B tools/paris_modenatures.py "$tmp"
cmp "$tmp" assets/paris/modenatures.ikd
rm -f -- "$tmp"
python3 -B tools/check_paris_modenatures.py
```

Après un changement de géométrie, relancer CMake et recalculer la lumière locale de Paris avec la cible CPU `ikaros_local_light` et Embree 4. La révision dépend du contenu des archives. Mettre à jour le manifeste Linux après le calcul. Les fichiers précalculés sont inclus dans le jeu.

## En anglais

Choose My street and press **N** to search for one of the streets in the CSV. The generator dresses the upper storeys of 500 existing buildings. It does not import photos. All trim and local light volumes are precomputed. The commands above verify the installed meshes using Python and NumPy without a GPU.
