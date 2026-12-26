# Des Halles aux passages couverts

[Vol aller-retour](vol.md) · [Vitrines](boutiques.md) · [Turbigo](turbigo.md) · [Rue Montmartre](montmartre.md) · [Porte du Louvre](bourse.md)

## Décoller

Depuis la racine du jeu, choisir un vol. Les quatre raccourcis démarrent au sol en GPS avec la caméra FPV. Les trois cartes et leurs départs numérotés restent disponibles.

| Trajet | Commande |
| --- | --- |
| Les deux passages dans les deux sens, vol Acro automatique | `./jouer.sh --vulkan --visite-passages` |
| Rue Dussoubs vers le Grand-Cerf | `./jouer.sh --vulkan --extreme-110 --grand-cerf` |
| Rue de Palestro vers le Bourg-l’Abbé | `./jouer.sh --vulkan --extreme-110 --bourg-abbe` |
| Escalier de Turbigo et entrée de la rue Montmartre | `./jouer.sh --vulkan --extreme-110 --saint-eustache` |
| Côté Bourse de Commerce, face à la porte du Louvre | `./jouer.sh --vulkan --extreme-110 --porte-louvre` |

Au départ de Saint-Eustache, monter à **11 m sur l’altimètre Seine**. L’escalier est à gauche. Suivre la chaussée à droite entre le Florida et le chevet pour remonter la rue Montmartre. Au départ de la porte du Louvre, monter à **12,4 m** pour regarder au-dessus du garde-corps. La descente débouche sur une cour basse avec des portes fermées. Les escaliers mécaniques sont fixes.

## Quatre seuils, deux verrières

La rue Saint-Denis sépare les deux passages. Le drone doit sortir du premier porche, se décaler dans la rue et s’aligner sur le second. Le [générateur](../../tools/paris_galeries.py) ouvre uniquement les parements vérifiés des blocs 15465, 15503 et 15539. Les deux ouvertures du bloc 15503 sont traitées ensemble. Les façades au-dessus des porches et les toits des immeubles sont conservés. Une ouverture longitudinale dans chaque couverture dégage la verrière. Les nervures, le vitrage, les enseignes en saillie et les vitrines arrêtent le drone. Le [décor](../../tools/paris_galeries_detail.py) se précise à 132 puis 58 mètres de la caméra.

Les sources de plan sont les chemins [23450070](https://www.openstreetmap.org/way/23450070) et [1224620082](https://www.openstreetmap.org/way/1224620082), © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, extrait identique à [Montorgueil](../v84/README.md). Le [relevé](../../tools/paris_galeries_survey.py) extrait quatre seuils, les deux faîtages et les couvertures voisines de la [dalle LiDAR HD IGN 0652_6863](https://data.geopf.fr/telechargement/download/LiDARHD-NUALID/NUALHD_1-0__LAZ_LAMB93_KE_2025-06-06/LHD_FXX_0652_6863_PTS_LAMB93_IGN69.copc.laz), Licence Ouverte 2.0. Les hauteurs sont relatives au zéro du jeu, soit l’altitude IGN69 diminuée de 26,90 m.

| Passage, d’ouest en est | Seuil ouest | Seuil est | Médiane des retours de faîtage | Toits au-dessus des porches |
| --- | ---: | ---: | ---: | ---: |
| Grand-Cerf | 7,68 m | 7,01 m | 19,17 m, 487 points de classe 1 | 24,26 et 27,98 m |
| Bourg-l’Abbé | 7,13 m | 7,80 m | 15,24 m, 244 points de classe 6 | 27,84 et 31,71 m |

Les [effectifs du relevé](../../tools/paris_galeries.json) et les [fenêtres de sélection](../../tools/paris_galeries_survey.py) distinguent les retours du sol, du bâti et les retours non classés. Au Grand-Cerf, les points de classe 1 sont filtrés dans un couloir de 72 cm centré sur l’axe, entre 18 et 20 m de hauteur dans le jeu. La lecture de la verrière reste une interprétation. La pente sous les boutiques est interpolée entre les deux extrémités. Les trois dalles de terrain sont redécoupées pour inscrire les motifs dans le sol et préserver le contact aux seuils.

Les notices du [Grand-Cerf](https://passagesetgaleries.fr/passage-grand-cerf/) et du [Bourg-l’Abbé](https://passagesetgaleries.fr/passage-bourg-labbe/), les [photos de rue de la Ville de Paris](https://www.paris.fr/pages/decouvrez-la-magie-des-galeries-et-des-passages-1888), la [porte de Palestro](https://commons.wikimedia.org/wiki/File:Passage_Bourg_l%27Abb%C3%A9_2.jpg) et la [vue côté Saint-Denis](https://parisadele.com/portfolio/passage-du-grand-cerf/) guident les proportions et l’ornement. Les deux galeries ont une largeur nominale de 3 m dans le jeu. Les quatre passerelles, leurs ferronneries, les cariatides, la nef cintrée, les cadrans fixes et les sols sont des reconstructions. Les références photographiques restent la propriété de leurs auteurs, sans redistribution. Les dates de prise de vue ne sont pas toutes connues.

Les 68 travées comprennent 41 portes fermées et 27 vitrines attenantes. Les deux départs sur rue et les quatre seuils restent dégagés. Une terrasse préexistante rue Dussoubs se décale de 2,34 m le long du mur avec ses deux niveaux de détail. Rue Saint-Denis, deux toiles de store raccourcissent. Le contrôle par empreinte des blocs précédents protège les autres éléments des calques partagés.

## Intégration et reproduction

Le calque 102 [galeries.ikh](../../assets/paris/galeries.ikh) suit [montorgueil.ikh](../../assets/paris/montorgueil.ikh). Il remplace 17 blocs, en ajoute 90 et porte Paris à **53 367 blocs**. La chaussée et les marches de Turbigo sont intégrées sur une seule surface. Le [pavage](../../tools/paris_montmartre_sol.py) suit la courbe des voies 409280801 et 159099439, reprend le bord du parvis 626349264 et conserve les matériaux spécifiques du secteur précédent. Les largeurs des caniveaux et des bordures sont interprétées. La reprise du sol précède l’insertion des hauteurs des marches.

Reproduire directement le calque avec le relevé fourni, Python 3.11 ou plus récent, NumPy et Shapely 2.1, puis comparer les octets. Pour rejouer aussi la mesure, utiliser laspy avec un lecteur LAZ, la dalle IGN ci-dessus et l’empreinte du relevé. Les éditions successives du jeu peuvent changer les indices. Si une empreinte diffère, vérifier le bloc avant de le remplacer.

```sh
out=$(mktemp -d)
python3 tools/paris_galeries_survey.py .work/paris/data/lidar --out "$out/galeries.json"
cmp "$out/galeries.json" tools/paris_galeries.json
python3 tools/paris_galeries.py --out "$out/galeries.ikh"
cmp "$out/galeries.ikh" assets/paris/galeries.ikh
```

Après modification, suivre le [recalcul de la lumière](../v82/controle.md) pour Paris et Perth. Deux nouveaux volumes Embree couvrent les passages et la porte du Louvre. Le contrôle [gpu_local](../../tests/gpu_local.cpp) compare la lumière du ciel sous chaque verrière à celle des deux porches. Les fichiers de lumière de Paris occupent 32 637 024 octets après décompression. Cette taille ne mesure pas la mémoire vidéo totale.

## Contrôles de navigation

- La [sonde initiale](../v82/sonde.cpp) retrouve les six lignes des passages du [relevé des contacts](../v82/contacts.csv), lignes 60 à 64 et 67. Cinq masques de 63 et un de 45 passent à zéro pour les six segments, à 1,80 et 3 m.
- Le [test de gabarit](../../tests/galeries_gabarit.cpp) contrôle les deux sens sur l’axe puis à 70 cm de chaque côté, à 35 cm, 1,80 m, 2,38 m et 3 m du sol. Il effectue 96 balayages, 1 911 sondages au sol et 1 278 contrôles des flancs et porches.
- Le [vol automatique](../../tests/galeries.cpp) franchit les dix repères sur 387,92 m et 46 080 pas de physique. Les tests de toiture comptent 2 566 contacts de sonde. Le drone ne touche aucun obstacle. Les détails et limites figurent dans [le carnet de vol](vol.md).
- Les [marches de Turbigo](../../tests/turbigo.cpp) et la [porte du Louvre](../../tests/bourse_sol.cpp) cumulent 270 contrôles de niveau et 70 balayages directionnels. Les [commerces de la rue Montmartre](../../tests/montmartre_sud.cpp) ajoutent 178 balayages et 120 contrôles de façade.

La comparaison hors ligne permet d’inspecter les maillages avec et sans le dernier calque. Les vues avant et après sur CPU emploient la même caméra et la même lumière de contrôle. Les matériaux de façade, les arbres et les passants du jeu ne figurent pas dans ces vues de géométrie.

Les 19 vues du jeu en Vulkan et le vol chronométré proviennent du même exécutable. Le rapport des aperçus identifie la Radeon 780M pour les trois cartes. Les sources de la radiocommande et des menus ont changé pendant cette série hors écran. Le relais a donc refusé de certifier le lot à sa clôture. Les vues illustrent la révision du vol, antérieure à ces modifications. La mesure en plein écran avait déjà été validée séparément.

Le lecteur de trajectoire placé sous les vignettes reprend un état de référence sur six, soit un point par dixième de seconde. La vue en plan est tournée dans l’axe des passages et la distance est cumulée en trois dimensions sur les 5 760 états. La hauteur « Seine » est celle du centre de l’appareil au-dessus du zéro de la carte. Les séquences d’animation du plan restent indépendantes des captures fixes.

## État de la carte locale

La suite CTest réussit ses 146 contrôles. Les 174 tests Python et les 229 entrées du manifeste Linux sont valides. Le journal des contrôles CPU contient les empreintes des trois nouvelles ressources, les six reprises du relevé initial, les contrôles des escaliers et les passages avec circulation locale, calme et dense. Les 774 piétons du chantier précédent gardent leurs circuits. La boucle « Bourse 3 » a fait l’objet d’un recalage de hauteur. Le parcours des deux galeries ne comporte aucun nouveau piéton au milieu de l’allée.

La génération du relevé et celle du calque ont été répétées dans un second dossier. La comparaison binaire donne des fichiers identiques. Les 90 nouveaux blocs comptent 126 899 triangles sans face dégénérée ni doublon géométrique exact. Les détails de proximité s’affichent par distance. Il n’y a aucun ajout à la boucle physique à 480 Hz pour reconstruire les boutiques, projeter les sols ou recalculer la lumière.
