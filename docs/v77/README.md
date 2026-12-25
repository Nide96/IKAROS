# IKAROS · Des Champs-Élysées au passage de l’Étoile

Pour voir le changement en vol libre, pars de la **Concorde** et vise l’Arc de triomphe. Les allées du jardin laissent place aux six bassins du rond-point, puis aux terrasses et aux sorties du métro. Près de l’Étoile, descends le long de la rampe côté nord pour passer sous la place et ressortir avenue de la Grande-Armée.

## Reconstruire l’avenue

L’axe du [plan local](../../tools/paris_champs_plan.py) relie le centre de l’Arc à l’obélisque sur 2 125 m. La reprise de la chaussée va de la station 94 à la station 2 017 m. Les 75 passages piétons du plan incluent les rues latérales. Les lignes de trottoir, les refuges, les marqueurs de pistes cyclables, les pelouses et les escaliers remplacent les triangles du sol sur 36 dalles, y compris les raccords aux rues transversales. Le relief et les collisions utilisent les mêmes faces. [Plan de voirie, trottoirs](https://opendata.paris.fr/explore/dataset/plan-de-voirie-trottoirs/) et [passages piétons](https://opendata.paris.fr/explore/dataset/plan-de-voirie-passages-pietons/) de la Ville de Paris, [itinéraires cyclables](https://www.paris.fr/pages/comment-les-champs-elysees-s-ouvrent-aux-velos-7524).

Les extrémités du [tunnel](../../tools/paris_champs_tunnel.py) sont ajustées aux hauteurs du [LiDAR HD de l’IGN](https://www.ign.fr/institut/programme-lidar-hd-vers-une-nouvelle-cartographie-3d-du-territoire). La section intérieure suit le tracé [OpenStreetMap 14163844](https://www.openstreetmap.org/way/14163844). Le profil entre les deux bouches est interpolé. Les éclairages et les parois sont interprétés. Le [dossier de la Ville de Paris, page 14](https://cdn.paris.fr/presse/2020/03/23/08221e99ccc6bfcbb7e350cbfc735467.pdf#page=14) décrit un passage d’environ 380 m et 2,40 m de hauteur libre.

## Voir la ville de près

- **Rond-point**. Les six bassins sont ancrés sur leurs propres pelouses. Les mâts de 13 m portent trois bras. Les filets d’eau et les rides sont animés. Les bras restent fixes dans cette version. Références de [la Ville de Paris](https://www.paris.fr/pages/les-nouvelles-fontaines-des-champs-elysees-6563) et du [studio Bouroullec](https://www.bouroullec.com/index.php?p=350).
- **Terrasses**. Vingt autorisations proches ont été regroupées en quinze abris. Au total, 72 tables et 144 places animées s’alignent sur la pente. La silhouette, les stores verts et les petits brise-vent reprennent les [photos des contre-terrasses](https://rfstudio.fr/contre-terrasses-des-champs-elysees/). Les places représentent une scène de jeu. Elles ne décrivent ni les enseignes ni la fréquentation réelle.
- **Métro et promenades**. Huit escaliers ouverts descendent sous le trottoir. Les mains courantes, les mâts et les marches sont visibles à courte portée. Les piétons suivent 48 parcours. Les 258 personnages associés sont répartis le long de l’avenue.

## Circulation et contrôles du 25 décembre 2026

Le [recalage des voies](../../src/champs_lanes.hpp) intervient après vérification des itinéraires d’origine. Il conserve les horaires, y compris pour la 2 CV. Sur huit minutes simulées, avec un relevé toutes les 0,24 s, 3 259 centres de véhicules sur 376 586 se trouvaient hors du polygone de chaussée retenu avant correction, dont 19 de la 2 CV. Après correction, aucun des 376 566 centres de l’échantillon ne sort du polygone ou ne touche un séparateur. Cette mesure porte sur les centres, pas sur les quatre roues.

Le [test CPU](../../tests/champs.cpp) balaie le tunnel sur trois lignes, vérifie le plafond, les parois, les bassins, les escaliers et les refuges. Il est lancé par `ctest --test-dir build -R '^champs$'`. Les 56 paires de vues fixes en Extrême 110 % ont été réalisées hors écran sur la Radeon 780M sous Vulkan. La galerie locale en retient 27 dans `captures/champs-023/index.html`. Ce contrôle visuel ne mesure pas la cadence en vol.

## Reproduction et crédits

Le [générateur](../../tools/paris_champs.py) lit le [plan réduit](../../tools/paris_champs.json) et les calques qui précèdent `champs.ikh`. Dans l’environnement de préparation de Paris, exécuter `python3 tools/paris_champs.py` puis reconstruire [les guichets du Louvre](../v78/README.md) et les caches de lumière concernés. Le jeu utilise les données préparées hors ligne.

© Ville de Paris, plan de voirie et [autorisations de terrasses](https://opendata.paris.fr/explore/dataset/terrasses-autorisations/), et [contributeurs d’OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. © IGN, LiDAR HD, Licence Ouverte 2.0. Les photos ont servi de références visuelles. Voir les [attributions de la carte](../../assets/paris/NOTICE.txt).
