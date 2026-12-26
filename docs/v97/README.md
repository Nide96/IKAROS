# Paris 5ᵉ · Diagnostic du 26 décembre 2026

[Points à vérifier](alertes-5.csv) · [Axes](axes-5.json) · [Générateur de l’atlas](atlas.py) · [Générateur du carnet](carnet.py)

Carte locale après [le 9ᵉ](../v96/README.md), 128 calques et 54 178 blocs. Aucune modification du jeu, de la géométrie ou de la lumière. Toutes les mesures se rapportent à cette révision. Les [34 fiches](reperes.txt) regroupent 12 priorités, 16 autres reprises et 6 vérifications. Le point de la carte désigne le site. Le point blanc situe la caméra et le cercle sur la première image indique le détail à examiner. La carte permet d’afficher les alertes et les caméras séparément.

## Ordre proposé pour les travaux

| Lot | Fiches | Objectif et précautions |
|---|---|---|
| Port-Royal | 01, 02 | Séparer les rues Pascal et Broca du tablier, y compris les raccords du 13ᵉ. Relever les niveaux bas, les deux trottoirs et les marches. La dalle IGN 0652_6860 manque dans le lot local. |
| Escaliers et fortes pentes | 03, 11 à 15 | Commencer rue Rollin. À Malebranche et Montagne-Sainte-Geneviève, distinguer les deux niveaux au lieu de niveler la rue. Vérifier les accès des arènes et du passage Jaillot. |
| Mouffetard et montagne Sainte-Geneviève | 05 à 09, 16 | Relever ensemble Jean-Calvin, Postes et Patriarches. Les blocs 15476 et 15514 sont partagés. Documenter le coude du Clos-Bruneau et le passage de service de l’impasse des Bœufs. |
| Muséum et Seine | 04, 10, 17 à 20, 28 | Entre les serres, contrôler la couture de l’allée Mangin au niveau du parvis. Revoir la cour d’honneur et la perspective du jardin. Sous les ponts, isoler les niveaux avant de toucher aux culées. |
| Monuments | 21 à 27 | Commencer par Cluny, Saint-Séverin et Saint-Médard. Remplacer les motifs de logements par des élévations propres à chaque édifice. Préserver le Panthéon, la Sorbonne, Saint-Étienne-du-Mont, le Val-de-Grâce et la Grande Galerie, visibles en contrechamp. |

Les fiches 29 à 34 demandent une vérification complémentaire. Les dix contacts rue du Chat-qui-Pêche et les six de l’impasse Bouvart laissent respectivement dix et quatre lignes praticables en décalant la trajectoire. En revanche, les profils bas des deux passages sous Port-Royal et des six accès couverts étudiés rencontrent des obstacles sur les 31 lignes de chaque essai. Les voies de service et escaliers couverts peuvent échapper au relevé général.

## Ce que les contrôles établissent

- La [sonde](../v88/releve.py) couvre les axes nommés sélectionnés dans la relation OSM 20873, de 2,539 km². Sur 16 909 stations espacées de trois mètres au plus sur chaque segment retenu, deux profils incomplets sont écartés aux ports de Montebello et de la Tournelle. Les seuils sur sol nu sont de 30 cm entre les deux points à un mètre devant et derrière, ou de 45 cm entre le centre et l’un des côtés à deux mètres. Le gabarit teste deux mètres de parcours à 1,80 m dans les deux sens.
- Les [210 alertes](alertes-5.csv) comptent 176 écarts de niveau sans contact et 34 contacts, dont 25 sur le bâti, 7 sur les arbres et 2 sur le sol. Les trois ports totalisent 119 signaux, dont 4 contacts. Les stations ne sont pas des défauts uniques. Elles ne couvrent pas tous les cheminements, toutes les façades ou tous les escaliers.
- Le [balayage complémentaire](traverse.cpp) utilise les [extrémités XYZ](axes.txt) de 12 segments. Chaque [profil](profils.txt) comporte 31 lignes parallèles espacées de 10 cm de −1,50 à +1,50 m, selon la normale définie dans le code. Le caractère `#` indique un contact dans les deux sens, `.` une ligne libre, `?` une différence entre sens. Une trajectoire rectiligne bloquée ne prouve pas l’impossibilité de contourner un obstacle. Les hauteurs des trajets sont des hypothèses de test. Les collisions des acteurs mobiles ne sont pas évaluées.
- Deux séries hors écran sur AMD Radeon 780M Graphics (RADV PHOENIX), Vulkan sous Wayland en Extrême 110 %, rendu 2112 × 1320, sortie 1920 × 1200, TAA, MSAA 4× et circulation active. Les 152 cadrages sont des vues fixes dont certains axes sont masqués. Il ne s’agit pas d’un vol continu, d’une mesure de fluidité ou d’une validation du scintillement. Les deux rotations standard sous verre hors du 5ᵉ et les clips du relais sont exclus. Les cadrages habituels du jeu ont été rétablis à l’identique.

| Cadrages du 5ᵉ | Dossier de référence pour reproduire les comparaisons |
|---|---|
| [80 vues](vues-5.txt) | quartiers-paris-1798286397426 |
| [72 vues](retour-5.txt) | quartiers-paris-1798286529421 |

## Données et reproduction

Tracés © contributeurs OpenStreetMap, ODbL 1.0, extrait local `.work/phase3-023/furniture/paris.osm.pbf`. [Coupes LiDAR HD IGN](lidar.csv), Licence Ouverte 2.0, points locaux de `.work/paris100/lidar`. [Crédits](../../CREDITS.md). Les cotes Y sont relatives à 26,90 m IGN69. Lambert-93 utilise E = 647900 + X, N = 6862100 − Z. Une visée sur la capture identifie une surface du jeu. Les mesures de terrain, les vues aériennes du jeu et les tags OSM ne suffisent pas à établir les droits d’accès, les décors ou les hauteurs libres. Acquérir des photos réelles datées avant toute reprise du bâti. Aucun nouveau relevé photographique de terrain.

Le [vérificateur](verifier.py) compile les deux sondes historiques dans un dossier temporaire en adaptant la fenêtre de terrain au 5ᵉ, puis compare les résultats aux fichiers conservés. Depuis la racine du dépôt avec les captures et le fond de plan local disponibles, utiliser les commandes suivantes.

```sh
py=python3
export PYTHONPATH="tools${PYTHONPATH:+:$PYTHONPATH}"
osm=.work/phase3-023/furniture/paris.osm.pbf
"$py" docs/v97/verifier.py "$osm"
"$py" docs/v97/atlas.py .work/verre94/base.json
node docs/v97/planche.cjs
rsvg-convert -o captures/paris97/Paris-5-priorites.png .work/audit5/priorites.svg
MAGICK_THREAD_LIMIT=1 "$py" docs/v97/carnet.py
```
