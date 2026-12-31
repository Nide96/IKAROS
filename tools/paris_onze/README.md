# Paris 11ᵉ · Les salles de spectacle et les étages

Le [Cirque d’Hiver](https://parisjetaime.com/article/a-la-decouverte-du-11e-arrondissement-de-paris-a829) occupe le polygone à vingt côtés de la rue Amelot. La couverture se termine par un lanterneau vitré. Deux groupes équestres encadrent l’entrée. La frise, les moulures et le panneau rayonnant sont des interprétations en relief. La partie donnant sur la cour reste plus simple que la façade publique.

Le Bataclan conserve le volume de sa salle côté cour. Le modèle remplace l’avant du toit générique par un pavillon étagé, avec lucarnes, garde-corps et oculus. Sept baies rythment l’étage jaune et rouge. Sous le store, les tables, les sièges et les suspensions sont des objets en trois dimensions. Les deux salles sont vues de l’extérieur.

## Sources

Les modèles sont dessinés pour le jeu. Les références photographiques ne sont ni extraites comme textures, ni livrées avec les fichiers. Les proportions ornementales, les motifs, l’aménagement de la terrasse et l’éclairage sont interprétés.

- Le fond géographique reprend les [sources de Paris Est](../../CREDITS.md). Les mesures du secteur s’appuient sur le LiDAR HD © IGN, Licence Ouverte 2.0, notamment la dalle `LHD_FXX_0653_6863_PTS_LAMB93_IGN69.copc.laz`. Les coordonnées du jeu suivent `x = E − 647900`, `z = 6862100 − N` en Lambert-93. Le centre ajusté du cirque est au point (5697,379 m, −674,797 m). La pente mesurée des pans de zinc est voisine de 0,436.
- `amelot.wkt` est le contour du bâtiment 63647577 extrait d’OpenStreetMap, © [contributeurs d’OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, dans le repère du jeu. L’aile de service suit ce contour.
- Références du Bataclan et des salles parisiennes dans les [archives ECMF](https://www.ecmf.fr/cm/indexc32b.html), le [récit du Parisien](https://www.leparisien.fr/culture-loisirs/musique/le-bataclan-du-cafe-theatre-asiatique-au-temple-du-rock-15-04-2023-2E422YF255GONNSPYCI7A77SEE.php) et le parcours de Paris je t’aime cité plus haut.

## Montage local

Les générateurs utilisent le même état initial, les 56 585 blocs précédant les cinq nouveaux calques. Travailler dans une copie de construction. Après la fabrication des [églises](../paris_onze_eglises/README.md), des [places](../paris_onze_places/README.md) et des [axes](../paris_onze_axes/README.md), installer les trois fichiers bruts `ambroise.ikh`, `blum.ikh` et `oberkampf.ikh` dans `assets/paris`. Le dossier des axes doit contenir les CSV et tableaux du relevé. Dans la copie locale de développement, depuis la racine du jeu, exécuter les commandes suivantes.

```sh
source ../env.sh
"$py" -B tools/paris_onze/venues.py
"$py" -B tools/paris_onze/upper.py ../axes
"$py" -B tools/paris_onze/lamps.py ../axes/items.csv
"$py" -B tools/paris_onze/assemble.py
```

Le calque `spectacles.ikh` retire la composante de 867 triangles du cirque et ajuste au pavillon les deux parties de l’ancien toit du Bataclan. L’index en mémoire ignore les deux pages de modénatures génériques qui masquaient le cirque, sans réécrire l’archive historique. Les contrôles de collision, d’ombres et d’intégrité vérifient les deux états.

Le générateur `upper.py` exclut les tronçons déjà détaillés. Il ajuste la profondeur des balcons à la largeur et au type d’immeuble, puis vérifie la proximité des arbres et garde-corps. La hauteur des cheminées est interpolée sur les triangles de couverture. Les 1 490 façades retenues sur 27 axes comprennent 1 076 balcons et 682 souches de cheminée. Ce sont des ajouts procéduraux, sans relevé individuel des garde-corps ou des cheminées.

Le programme `lamps.py` place les points lumineux des 241 lampadaires et des quatre candélabres de la mairie dans la grille Vulkan. Les six éclairages de façade sont activés à l’heure bleue. Leur intensité est artistique.

Le dernier script corrige les identifiants ajoutés, garde les identifiants remplacés et refuse les conflits. Le résultat doit contenir 100 538 blocs, dont 1 863 ajouts, 13 remplacements et deux anciennes pages retirées de l’index. Reconfigurer CMake, reconstruire `ikaros_local_light`, recalculer les caches Paris et Perth puis reconstruire le jeu. Vérifier les fichiers par `gpu_local_test` et `local_bake_test` avant tout chronométrage.
