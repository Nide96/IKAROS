# De Jules Joffrin à la porte de Clignancourt

La zone jouable de Paris passe de 60,001 km² en 0.68.3 à 61,425 km² en 0.68.4 puis 62,848 km² en 0.68.5. Le supplément cumulé au nord de la Butte double, sans retrait de surface. Le rayon des arrondis est de 180 m. La pointe nord reste à 254 m du bord des relevés. Le plan du lanceur, le freinage et les limites physiques suivent le même contour.

En Vulkan, utiliser `--clignancourt` pour partir en GPS à huit mètres au-dessus du boulevard Ornano ou `--jules-joffrin` pour retrouver la place. La touche R ramène au départ. Le plan inclut 124 nouvelles voies et six repères. Les 5 318 destinations précédentes gardent leurs identifiants. Le fond au nord de la photographie est un plan dessiné à un mètre par pixel.

## Assemblage

Produire les couches de [la mairie et du métro](../paris_joffrin/README.md), de [l’église](../paris_clignancourt/README.md) et des [rues commerçantes](../paris_poteau/README.md). Utiliser l’environnement géographique du projet depuis la racine des sources avec tools dans PYTHONPATH. Les variables de chemin désignent des emplacements locaux.

```sh
python -m paris_nord18.releves "$LIDAR" "$CACHE"
python -m paris_nord18.sources "$OSM" "$SURVEY"
python -m paris_nord18.horizon "$CACHE" "$VOIRIE/roads.json" "$SURVEY" "$ARBRES"
python -m paris_nord18.plan "$OSM" "$SURVEY" "$ARBRES"
python -m paris_ornano.build --base 63027
python -m paris_nord18.assemble
python tools/navigation_index.py "$RUES" --east "$OSM"
```

Reporter les positions de `$SURVEY/cloys_lamps.inc` dans `src/gpu/cloys_lamps.inc` puis recalculer la lumière locale. Le nouvel assemblage vérifie l’absence de conflits entre les remplacements des tuiles d’origine.

Les six dalles IGN LiDAR HD 0649 à 0654 de la rangée 6867 fournissent le relief, les masses des toits et la végétation. L'inventaire des arbres complète les relevés. La bande de 768 m au nord rejoint le terrain précédent au niveau des sommets de la lisière. L’architecture courante, les boutiques et la végétation sont interprétées. Les [sept accès au métro](../paris_ornano/README.md) se terminent en bas des marches. Les quais du T3b sont statiques.

## Brume de bordure

Le mélange atmosphérique utilise la distance au bord du décor en coordonnées du monde, la distance de vue et la météo. Il rejoint la couleur du ciel dans la direction du regard, avec une teinte plus chaude vers le soleil et une variante à l’heure bleue. Les bâtiments proches et le lointain utilisent la même rampe. Le plan d’eau extérieur se fond dans l’atmosphère avant le bord. Le contour du plan de vol reste visible. Aucun calcul de collision ne dépend de la brume.

## Rue du Mont-Cenis et rue Damrémont en 0.69.0

Sur treize façades, les trois premiers étages reçoivent des persiennes, des stores et des jardinières. Huit devantures et le retour vitré du Zinc complètent les commerces existants. Au Zinc, le comptoir occupe la baie centrale. Les vitrages de chaque côté donnent sur la salle de café et cadrent des portions distinctes du mobilier. Les noms et les activités de ces nouvelles boutiques sont des choix de décor. Les murs cadastraux déterminent leur largeur. La première travée reste réservée à l’entrée de l’immeuble et le soubassement suit la pente du trottoir.

Après le réaménagement des carrefours, conserver une copie du fichier `cloys.ikh` de la 0.68.7 dans `$SURVEY`. Le générateur vérifie son empreinte pour éviter de superposer les façades. Depuis la racine du projet, avec `tools` dans `PYTHONPATH`, exécuter la commande suivante avant de recalculer la lumière locale.

```sh
python -m paris_nord18.devantures "$SURVEY/cloys.ikh" assets/paris/cloys.ikh
```

Le traitement ajoute 5 092 triangles à six paquets existants de portée 52, 95 ou 164 m. Les 1 123 identifiants sont conservés. Les autres paquets, dont le sol et les arbres, restent identiques octet par octet. Pour le contrôle visuel, utiliser les deux vues `cenis` et `damremont` de la série Ornano.
