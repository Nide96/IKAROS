# Les Halles et Châtelet à hauteur de rue

Le calque `hallespie.ikh` remplace les triangles de voirie sur huit dalles parisiennes. Les pavés, les dalles, les bandes de pierre et les cheminements utilisent le relief du jeu et ses contacts. La chaussée reste étroite devant le théâtre du Châtelet et à Sainte-Opportune pour respecter les accès visibles sur les photographies. Des bancs de pierre ajourés séparent les espaces au Châtelet. Quatre petites terrasses, des bacs et trois groupes d’arceaux complètent les autres rues. Les seuils des commerces et l’intérieur des cafés restent simplifiés.

## Données de référence

Les axes et le contour de la rue de la Ferronnerie proviennent d’[OpenStreetMap](https://www.openstreetmap.org/copyright), © contributeurs OpenStreetMap, ODbL 1.0. Les identifiants des voies sont dans [le relevé métrique](../../tools/paris_hallespie.json), avec le contour issu de la [voie 1536877401](https://www.openstreetmap.org/way/1536877401). L’extrait utilisé a pour SHA-256 `aaae1985604d779a10a1df4229d91ee39643dfaaad2c6b8750d950abbb9af920`.

Le relevé utilise les dalles **0651_6863 et 0652_6863** du [LiDAR HD de l’IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0. Le repère du jeu est X = E − 647 900, Z = 6 862 100 − N en Lambert-93 et Y = altitude IGN69 − 26,9 m. Chaque ligne de la table `sections` indique l’abscisse curviligne en mètres, la hauteur médiane de sol dans un rayon de 85 cm, l’effectif et les deux distances latérales à l’enveloppe bâtie. Les deux dernières valeurs proviennent du centile 0,7 des points de classe 6 dans une tranche de 2 m. La médiane entre stations guide la largeur disponible pour les traitements de surface de Lescot, Saint-Denis et de la Ferronnerie.

| Secteur | Sections | Retours sol, classe 2 | Traitement |
|---|---:|---:|---|
| Rue Pierre-Lescot | 13 | 327 | Pavés sombres et arceaux |
| Rue Saint-Denis | 14 | 494 | Dallage, bandes étroites et terrasses |
| Rue de la Ferronnerie | 8 | 214 | Pavés chauds et incrustations obliques |
| Parvis ouest du Châtelet | 4 | 88 | Couloir de desserte, bancs et bacs |
| Place Sainte-Opportune | 3 | 88 | Dalles et bornes de pierre |

Les 42 contrôles totalisent 1 211 retours sol. L’écart absolu entre la médiane de chaque station et le maillage final atteint 3,3 cm en médiane et 17,1 cm au maximum. Il mesure la cohérence du sol aux stations contrôlées. La position des objets et les détails de façade ont leur propre incertitude. Les points de toiture peuvent inclure des surplombs. Les entrées de galerie, les pentes et les appuis des passants conservent leurs hauteurs antérieures.

## Photographies utilisées

Les vues **Immergis**, publiées sur Panoramax IGN sous Licence Ouverte 2.0, ont servi à choisir les matériaux et les formes. Le jeu ne contient aucune de ces images.

- Le 8 mai 2025, [parvis du Châtelet](https://panoramax.ign.fr/api/pictures/804fb29d-7066-4483-9da6-cbee8922655c/sd.jpg), [Saint-Denis](https://panoramax.ign.fr/api/pictures/2dcea1d3-dcf7-4006-ae9a-64b3c2e9ae5d/sd.jpg) et [Pierre-Lescot](https://panoramax.ign.fr/api/pictures/6d8bc432-105c-4f85-9fce-f79c68d6eee4/sd.jpg).
- Le 14 août 2025, [Ferronnerie](https://panoramax.ign.fr/api/pictures/709aacd9-36b1-44ab-b9be-49b1762add20/sd.jpg) et [Sainte-Opportune](https://panoramax.ign.fr/api/pictures/3ee70c53-8d72-4af6-8e3a-aa0abeb37dd2/sd.jpg).

Le [plan de la Ville de Paris](https://cdn.paris.fr/paris/2024/10/25/lar-place-du-chatelet-sagp-v3-ASAl.pdf) éclaire le partage de l’espace ouest. La vue de mai 2025 montre encore une bande accessible entre des bancs en pierre claire. La géométrie des bancs suit cette observation. Leur nombre, leurs emplacements, les plantations et les terrasses sont des interprétations pour le simulateur.

## Circulation et essais

La simulation retire toute la boucle 411 qui faisait revenir quatre véhicules autour de la fontaine du Palmier toutes les 32 s. Le passage piéton reste animé. Les dessertes 435, 519 et 814 conservent chacune un fourgon sur un trajet continu. Le filtrage se fait par conducteur sur tout le trajet, y compris dans le calcul des contacts. Les modes SUMO calme et pointe du circuit 435 utilisent respectivement une trajectoire de 64 s et de 96 s. Les données sources de congestion restent disponibles pour contrôler les horaires, le cycliste et les traversées. Le fourgon conserve les attentes enregistrées du trajet SUMO même quand les autres véhicules de la file sont absents. Aucune nouvelle capacité de desserte en bus ou taxi n’a été simulée sur la voie ouest.

Le test CPU `hallespie` vérifie les cinq sols, l’assise d’un banc et la continuité des contacts des trois véhicules pendant 120 s à 16 Hz. Les tests `corridors` et `corridors_calm` suivent les conducteurs actifs, les piétons et le cycliste pendant un tour complet. Ils contrôlent séparément la longueur des files dans l’archive SUMO. Les mesures de temps de rendu nécessitent un vol sur matériel.

## Reconstruction hors ligne

Le relevé déjà fourni suffit pour reconstruire le calque après `navarre.ikh`. NumPy et Shapely avec la triangulation contrainte sont nécessaires. La commande de renouvellement du relevé demande aussi SciPy, laspy avec lazrs, pyproj et osmium.

```sh
python3 tools/paris_hallespie_survey.py paris.osm.pbf /chemin/vers/les/dalles-ign
python3 tools/paris_hallespie.py
ctest --test-dir build -R '^(hallespie|traffic_rules|corridors|corridors_calm)$' --output-on-failure
```

Le générateur compare les arêtes exposées et les aires avant d’écrire le fichier. Les 452 triangles concernés deviennent 3 110 triangles de sol. Dix blocs supplémentaires contiennent le mobilier, avec les détails proches à 58 et 132 m. La tuile 2032 conserve les 165 faces humides et les 417 faces dont Z dépasse −8 m, vérifiées à l’octet près sur cette version.
