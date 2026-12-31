# Boulevard Ornano et terminus de la ligne 4

Le calque `ornano.ikh` restitue sept bouches de métro, quatre abribus et la station du T3b de la porte de Clignancourt. Les escaliers descendent dans des trémies ouvertes et se terminent par une paroi sombre. Il n'y a pas de réseau de galeries souterraines. Les plans et affiches sont des compositions géométriques décoratives. Les références de lignes indiquent un service par arrêt, sans fournir une liste exhaustive.

## Reproduction hors ligne

Depuis la racine du jeu, avec les dépendances Python de la carte (dont NumPy, Shapely 2.1 et SciPy), lancer la vérification suivante.

```sh
PYTHONPATH=tools python3 -m paris_ornano.build --check
```

Si le dépôt de travail ne contient pas les archives `metro.iks` et `relief.ikd`, utiliser la variable `IKAROS_RESOURCES` pour désigner la racine d'une installation qui contient ces archives dans `assets/paris`. Pour une régénération, lire d'abord la base effective de l'index du calque installé.

```sh
BASE=$(python3 -c 'import struct; print(struct.unpack("<4sII",open("assets/paris/ornano.ikh","rb").read(12))[1])')
PYTHONPATH=tools python3 -m paris_ornano.build --base "$BASE" --output assets/paris/ornano.ikh
```

Pour une nouvelle implantation, utiliser comme base le premier indice disponible après les calques précédents. La vérification accepte le décalage d'indice des nouveaux blocs et contrôle chaque triangle après décompression. Les 58 blocs ajoutés sont séparés selon la portée du moteur et le type de matériau. Les barreaux, cartes et lettres ont une portée de 132 m. Les 514 triangles du bloc 49 remplacent les 478 triangles du sol d'origine à Simplon. Les cinq autres découpes relèvent du générateur `paris_nord18.horizon` et utilisent la même fonction `gates.open_stairs` avant la compression de `cloys.ikh`. Toute modification des points de ces cinq ouvertures impose de régénérer les deux calques ensemble.

## Relevés et interprétation

- Les coordonnées des volées viennent de l'extrait local [OpenStreetMap](https://www.openstreetmap.org/copyright), © les contributeurs d'OpenStreetMap, ODbL. Simplon utilise les chemins 143295525 et 143295524. Les accès 1 à 5 de la porte de Clignancourt utilisent les chemins 292745357, 596197116, 597916566, 49002972 et 626703897. Les largeurs, paliers, hauteurs et ferronneries sont des estimations. Les volées dont le nombre de marches est absent d'OSM ont été harmonisées avec celles du même site.
- Les abris des bus sont calés sur les nœuds 6284311476, 637680774, 2078369979 et 2078369984. Les deux quais reprennent les emprises des chemins 602629150 et 702250467. Le profil de la double voie s'appuie sur le chemin 481351292 et les arrêts 5907092781 et 6069212675. Le tronçon détaillé s'étend sur environ 240 m, avec un raccordement progressif au sol aux deux extrémités. Les lignes aériennes sont fixes.
- Les hauteurs des seuils et du profil de voie sont mesurées sur les triangles de la carte avant la découpe des trémies. Le fond nord provient du [LiDAR HD de l'IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0. Les hauteurs sont locales à la scène. Les cotes de raccordement sont figées dans `metro.py` et `ney.py`.
- Les photos de référence montrent [le panneau côté plan à Simplon](https://commons.wikimedia.org/wiki/File:Simplon1.JPG), [le seuil et les luminaires](https://commons.wikimedia.org/wiki/File:MetroDeParisSimplon_(1).JPG), [les accès de la porte de Clignancourt](https://commons.wikimedia.org/wiki/Category:Porte_de_Clignancourt_(Paris_M%C3%A9tro)) et [le quai du T3b](https://www.facs-patrimoine-ferroviaire.fr/phototheque/albums/marches-blanc-ligne-t3b-paris). Les photographies servent à la construction visuelle et ne sont pas incluses dans le calque.

## Cadrages de contrôle

| Repère | Caméra XYZ | Cible XYZ |
| --- | --- | --- |
| Simplon côté escalier | 4263.6, 29.3, -4098.7 | 4263.5, 26.8, -4088.5 |
| Simplon côté plan | 4267, 27.3, -4081.8 | 4264.36, 27.5, -4086.03 |
| Porte de Clignancourt, accès 5 | 4086.7, 27.7, -4470.8 | 4088.6, 25.3, -4459.1 |
| Double voie du T3b | 4054, 29, -4543 | 4084, 25.9, -4547.49 |
| Abri côté nord | 4074, 26.9, -4546 | 4079, 26, -4553.5 |
