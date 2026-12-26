# Du théâtre du Châtelet à la fontaine des Innocents

## Traversées à hauteur de patins

Le calque `innocentsbis.ikh` reprend les dalles 2032 et 2033 au nord de la fontaine du Palmier. Sur l’avenue Victoria et à l’est de la place, quatre traversées rejoignent les bordures, le caniveau et les trottoirs. Le raccord de la piste cyclable à double sens mesure 3 m de large. Les deux autres traversées s’arrêtent aux bords de la desserte étroite devant le théâtre du Châtelet pour laisser le parvis piéton continu. Les douze bandes d’éveil sont simulées par un changement de matière.

Le générateur découpe 147 triangles de voirie en 1 747 triangles dans le plan des faces d’origine. Les marquages remplacent la matière du sol, sans deuxième peau superposée. Sur la dalle 2032 partagée avec `hallespie.ikh`, il compare à l’octet près les faces humides et celles dont Z dépasse −8 m avant d’accepter la découpe.

## Débouché rue des Innocents

Quinze grilles de pied d’arbre épousent les fosses circulaires existantes. Les quatre arceaux côté ouest laissent libre le chemin au sud des troncs. Les [quatre contacts de la sonde](../v93/bilan.csv) sur l’axe 53684457 correspondent à trois arbres et un détail de mobilier. On conserve les obstacles et on contrôle le passage réel à côté, comme dans la [passe précédente](../v92/halles.md).

Place Joachim-du-Bellay, quatre lignes de bancs en pierre suivent la fontaine. Sept tronçons sont ajoutés en laissant des intervalles pour les deux assises existantes, les candélabres et les clients du café. Les dalles supérieures sont à 45 cm au-dessus du terrain pris au milieu de chaque tronçon. Les jardinières basses sont orientées vers l’extérieur de la place. Le feuillage porte à 132 m et les grilles à 58 m. Les six blocs ajoutés représentent 8 838 triangles dont 5 760 pour les grilles.

## Repères et limites

- [OpenStreetMap](https://www.openstreetmap.org/copyright), © contributeurs OpenStreetMap, ODbL 1.0. Les traversées suivent les voies 1194324105, 1094640013 à 1094640015, 1194324103 et 1192662328. La piste suit une partie de la voie 1188170510. Les bancs reprennent les voies 409280792 à 409280795 et le stationnement vélo reprend le nœud 13672458271, capacité huit.
- [LiDAR HD IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0, dalles 0651_6863 et 0652_6863, [repère local](../v79/hallespie.md). Pour chacune des trois traversées 1094640013 à 1094640015, 29 stations comparent la carte précédente au sol de classe 2 médian à 54 cm de rayon. L’écart absolu médian est respectivement de 5,1, 3,5 et 4,3 cm, avec un maximum de 32 cm. Aux Innocents le relevé et le parvis du jeu diffèrent localement de plusieurs décimètres. Les bancs reposent sur le parvis du jeu pour conserver les cheminements.
- Photographies Panoramax, Immergis, Licence Ouverte 2.0. Le [parvis du Châtelet](https://panoramax.ign.fr/api/pictures/804fb29d-7066-4483-9da6-cbee8922655c/sd.jpg) et la [rue Pierre-Lescot](https://panoramax.ign.fr/api/pictures/6d8bc432-105c-4f85-9fce-f79c68d6eee4/sd.jpg) datent du 8 mai 2025. La [vue de la fontaine](https://panoramax.ign.fr/api/pictures/75cd1c68-8933-4ca4-891d-7145f55c2089/sd.jpg) du 14 août 2025 montre les assises plantées. Les emprises resserrées devant le théâtre, les dimensions du mobilier, les teintes et les motifs des grilles sont des interprétations. Les images restent hors du jeu.

## Reproduction et contrôle CPU

Le générateur lit les calques jusqu’à `vincentbis.ikh` inclus, soit 54 088 blocs. Pour une intégration avec d’autres secteurs, conserver leur ordre dans le chargeur et décaler les six nouveaux indices lors de l’assemblage.

```sh
python3 tools/paris_innocents94.py --out .work/innocents94/innocents94.ikh
ctest --test-dir build -R '^(innocents94|chatelet|hallespie|halles92|coeur|terrace_paths)$' --output-on-failure
```

Le [test dédié](../../tests/innocents94.cpp) contrôle les matières, les six traversées dans les deux sens à 53 et 180 cm, les sept assises, les cheminements autour de la fontaine, les deux arrivées au café, les arceaux et la bande libre au sud. La première série de 200 contrôles visait les axes et laissait passer deux conflits dans les couloirs extérieurs. Les tests de foule sur la carte assemblée les ont détectés. Les boucles nord et ouest ont été décalées de 45 et 30 cm vers la fontaine. Leur écart maximal au sol reste inférieur à 4 mm. Le test vérifie désormais les deux sens et les demi-tours tous les 4 cm avec 60 cm de marge latérale, pour un total de 2 831 contrôles. Le parcours du Châtelet passe 13 portes sur 13 en 7 200 images simulées et le vol Cœur passe ses 13 800 images. Les vues CPU servent à examiner la géométrie. Les neuf vues fixes sous Vulkan montrent les matières et les ombres sur la 780M.
