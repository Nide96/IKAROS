# Paris Est · fond de ville

`lointain.ikh` complète le paysage derrière les deux bandes de Belleville et de Reuilly. Les limites de vol restent inchangées.

## Chargement

Ajouter `lointain.ikh` immédiatement après `belleville.ikh` dans les archives de `Metro`. Utiliser les bornes X de 6 144 à 10 240 m et Z de −4 096 à 4 096 m, sans préchargement des contacts. Le format IKH1 contient 1 261 blocs ajoutés, numérotés de 55 324 à 56 584. Aucun bloc précédent n’est remplacé. Les 1 064 cellules de relief de 128 m utilisent la couche 0. Les 197 groupes de silhouettes urbaines et de végétation utilisent la couche 1. Toutes les teintes au sol sont intégrées aux sommets et n’appellent aucune tuile d’orthophotographie.

Le fond remplit les 17,432576 km² restants du rectangle oriental après soustraction des bandes déjà présentes, en respectant les rives de la Seine. Comme sur la carte précédente, les faces entièrement immergées sont écartées.

## Sources et limites

- LiDAR HD IGN, Licence Ouverte 2.0. Les dalles 0654_6865 à 0654_6867 et 0654_6858 à 0654_6860 couvrent le premier kilomètre du décor. Plus à l’est, la forme du terrain est estimée depuis les hauteurs aux raccords et des valeurs de contrôle. Les berges suivent les contours hydrographiques de la BD TOPO IGN.
- © contributeurs OpenStreetMap, ODbL 1.0. Les emprises proviennent de l’extrait local de Paris. Les bâtiments au-delà de cet extrait, en particulier dans la marge nord-est, peuvent manquer.
- Le décor conserve 6 620 volumes simplifiés. Le relief des toitures repose sur le LiDAR pour 1 556 volumes, sur des nombres d’étages OSM pour 1 547 et sur une hauteur OSM pour 35. L’extrait attribue un même nom et une hauteur identique aux deux tours Duo. Les deux silhouettes sont ajustées à des hauteurs distinctes de 122 et 180 m. Les 3 480 autres volumes sont estimés.
- Les 2 563 groupes de végétation indiquent des masses de feuillage dans les parcs cartographiés. Ils ne constituent pas un inventaire de plantations.

## Reproduction locale

> Ces étapes documentent la fabrication des décors. Pour jouer ou compiler la version publique, les ressources sont déjà fournies. Les chemins sous `.work/` correspondent aux données sources et aux environnements de génération conservés séparément. La compilation réassemble les fragments et vérifie leur empreinte avec [CMake](../../maps.cmake).

Les scripts réutilisent les bibliothèques de la fabrication de Belleville et ses deux rasters de points classés. Exécuter depuis la racine du dépôt local, après fabrication de `belleville.ikh`.

```sh
d=.work/phase16/app/tools/paris_est68/horizon
mkdir -p .work/phase16/horizon
run=.work/phase16/terrain/run.sh
bash "$run" "$d/prepare.py"
bash "$run" "$d/osm.py" .work/phase3-023/furniture/paris.osm.pbf .work/phase16/horizon/plots.jsonl
bash "$run" "$d/skyline.py"
bash "$run" "$d/verify_overlap.py"
```

La fabrication vérifie le format compressé, les bornes et les 17 315 paires d’arêtes sèches. Le contrôle complémentaire mesure les recouvrements de toiture après quantification des sommets et vérifie l’absence d’intersection avec les structures précédentes. Les 264 179 triangles du décor demandent une mesure matérielle séparée pour connaître leur effet sur les performances.
