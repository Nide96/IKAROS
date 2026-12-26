# Paris 1ᵉʳ · Feuillants, Saint-Honoré et les Halles

[Calque de correction](../../tools/paris_centre100.py) · [Registre précédent](../v99/registre.csv)

## Changements en vol rasant

- **Terrasse des Feuillants**. Deux couronnes du bloc 43983 interceptaient le drone au-dessus de l’axe piéton 192723044. Les troncs restent en place, prolongés jusqu’aux couronnes remontées. Hauteurs retenues de 6,54 et 6,55 m, d’après les échos IGN.
- **Place du Marché Saint-Honoré**. Sur le trajet 37576873, les deux jeunes arbres des blocs 42982 et 41859 gardent leur implantation et leur teinte. Le jeu remonte les premières branches, prolonge chaque tronc et ajoute deux grilles de protection en fonte sur le dévers du sol. Les arbres et leurs bases restent solides. Le dessin des grilles et les hauteurs de 5,77 et 5,18 m sont interprétés à partir des modèles du jeu.
- **Rue Rambuteau**. Sur le bord nord du Forum, des sommets de mêmes coordonnées horizontales étaient à deux altitudes différentes. Six tronçons entre X 4115 et 4276 retrouvent une limite commune sur les dalles 1776 et 1777, soit environ 171 m. La transition est répartie sur les bandes pavées voisines. Les normales des triangles repris suivent la pente. Au point 1242762597, le dénivelé longitudinal passe de 38,8 à 15,2 cm sur 2 m.
- **Allée Jules-Supervielle**. Sur la dalle 1775, le raccord du jardin au trottoir est repris sur 6 m de rayon, avec un profil progressif et le contour extérieur préservé. Le dénivelé de la station 569285568 passe de 50,4 à 17,1 cm sur 2 m.

## Contrôle local

Rue Rambuteau, le profil des piétons reprend le nouveau sol sur sept lignes de marche. Les hauteurs ont été échantillonnées tous les 25 cm puis réduites à 23 coupes, avec un écart maximal de 1,7 mm aux échantillons. La borne a été abaissée de 3,67 mm. Le nouvel appui stable trouvé pour la corbeille OSM n13062979678 était à 60 cm de sa position, au-delà de la tolérance de 46 cm. La corbeille a donc été retirée de la sélection du jeu. Les tests de provenance et de placement conservent leurs seuils.

Essai sur CPU avec les calques jusqu’à `sept.ikh` puis ces six blocs modifiés et trois blocs ajoutés. La sonde reprend 13 251 stations, dont 44 exclues car incomplètes. **138 signaux avant, 132 après, dont 39 contacts au lieu de 43**. Aucun signal nouveau. Les quatre trajets ci-dessous passent dans les deux sens avec le gabarit du drone. Les deux premiers étaient bloqués sur leur axe. Le test utilise [traverse.cpp](../v97/traverse.cpp), sans piétons mobiles.

| Lieu | Départ X, Y, Z | Arrivée X, Y, Z |
|---|---|---|
| Marché Saint-Honoré | 3114, 9.60, −1154.33 | 3135, 9.60, −1147.85 |
| Terrasse des Feuillants | 3047, 8.60, −752.83 | 3073, 8.60, −740.50 |
| Supervielle | 3997, 8.84, −521 | 4000, 9.68, −528 |
| Rambuteau | 4187, 9.85, −605 | 4191, 9.33, −616 |

## Les 132 stations maintenues

| Secteur | Signaux | Dont contacts | Lecture |
|---|---:|---:|---|
| Port du Louvre, quai Aimé-Césaire et pont Royal | 65 | 2 | 33 au port, 31 sur la trémie, un sur le pont. L'arche et l'arbre du port laissent un [passage décalé côté Seine](../v92/berges.md). Conserver le plan d'eau et les murs. |
| Canopée | 31 | 31 | Les anciens tracés OSM traversent les vitrines. Les [deux cheminements praticables](../v94/forum.md) longent la galerie. |
| Place Marguerite-de-Navarre | 17 | 0 | Les coupes quittent le trottoir supérieur vers la [rampe basse](../v92/halles.md). |
| Rue des Innocents | 4 | 4 | [Trois troncs et un détail](../v94/innocents.md) sur l'axe, passage au sud des grilles. |
| Saint-John Perse et Blaise-Cendrars | 5 | 1 | Les mesures croisent les trémies du jardin. Contrôler à l'étage de circulation. |
| Place Maurice-Quentin | 3 | 0 | Le relief du bord nord est aussi visible au LiDAR. Écarts sur le trajet de 4,8 à 8,3 cm sur 2 m. |
| Potier, Beaujolais et Deux Pavillons | 4 | 0 | Les profils latéraux atteignent les seuils et les bords de porches. Conserver les [volées de Potier](../v93/vero.md). |
| Concorde et Montorgueil | 2 | 0 | Dénivelés latéraux de 47,9 et 45,1 cm. Dans l'axe, 2,6 et 1,8 cm. |
| Allée Elsa-Triolet | 1 | 1 | Arbre du jardin déjà recalé par le calque Halles. À examiner en vol avant de décider de son déplacement. |

## Sources

© contributeurs [OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, axes du [relevé v99](../v99/README.md). Inventaire des arbres repris par le jeu, circonférences de 38 et 20 cm au Marché Saint-Honoré. [IGN LiDAR HD](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0, coordonnées Lambert-93 et IGN69 moins 26,90 m.

Sur la dalle 0650_6863, dans un rayon de 1,80 m autour de (3053.5, −750.5) et (3068.5, −743.5), 184 et 177 retours de classe 2 donnent des médianes de 6,77 et 6,82 m. Le 95ᵉ centile des classes 5 est à 13,31 et 13,37 m. Pas de houppier de classe 5 isolable à Saint-Honoré sur la dalle 0651_6864. Au sol, sur 3,20 m de rayon, médiane de 8,44 m allée Supervielle, 367 points, et 8,85 m rue Rambuteau, 47 points. Place Maurice-Quentin, les 332 points du centre varient entre 8,03 et 9,40 m du 5ᵉ au 95ᵉ centile. Dalles 0651_6863 et 0652_6863. Les profils de raccord sont des interpolations de jeu.
