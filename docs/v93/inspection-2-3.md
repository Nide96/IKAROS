# Paris 2ᵉ et 3ᵉ · contrôles à hauteur de trottoir

Sur les **13 [positions initiales](bilan.csv)**, deux touchent le même arbre rue Ménars. C’est le seul défaut de hauteur corrigé. Les neuf écarts de sol correspondent aux escaliers et paliers du Maure et de Sainte-Foy. Deux obstacles sont à conserver, un réverbère et le portail des Archives. La carte finale compte **54 088 blocs**, après `vincentbis.ikh`.

## Trajets et seuils

Les écarts sont exprimés en mètres. Les déports sont mesurés depuis l’axe, en suivant le sens indiqué. Les hauteurs de sol utilisent le repère vertical du jeu.

| Site et voies OSM | Signaux | Vérification |
|---|---:|---|
| Rue Ménars · 4251084 | 2 | D’ouest en est, partir près de x 3585,3 et rejoindre l’axe à x 3594,7. Passer 1 m au sud de l’axe ou 3,60 m au nord. Le tronc reste solide. Les deux appuis sur le pavage sont à 7,965 et 7,927. |
| Passage Sainte-Foy · 25765679 | 4 | Depuis Saint-Denis, suivre les 13 marches de 18 cm, puis tourner au niveau du palier haut. Sol de 8,71 à 11,05. Le LiDAR donne 8,73 en amont et des retours non classés comme sol autour de 11,13 après la volée. Sous le bâtiment, les marches sont une restitution. |
| Passage du Maure · 331363057 et 331363058 | 5 | Suivre les 16 marches de 15 cm puis la chicane. Du bas au palier, le jeu passe de 6,79 à 9,19 et le LiDAR de 6,78 à 9,21. Les cinq appuis hauts sont continus. Les ferronneries de la [v92](../v92/sentier.md) restent à confronter à une photo récente, car la volée porte `handrail=no` dans l’extrait OSM. |
| Rue du Grenier Saint-Lazare · 674696303 | 1 | En allant vers le nord-ouest, déporter le drone de 1 m de chaque côté de l’axe pour contourner le réverbère du bloc 48028, puis revenir au centre. Sol à 7,91 sur l’axe, médiane IGN de 7,98 près du fût. L’emplacement précis du réverbère vient de la géométrie du jeu. |
| Ruelle de la Roche · 1231059977 et 530803153 | 1 | Faire demi-tour devant les Archives à x 4966,50 et z −363,09. Sol proche de 9,00 dans le jeu et de 8,99 sur le relevé. La rue de Soubise couverte et le portail 715636659 portent `access=no`. Le jeu ferme dès la façade. Le recul et la couleur de la porte restent à vérifier sur photo. |

La [sonde initiale](../v88/sonde.cpp) compare aussi le terrain à 2 m de part et d’autre de l’axe. Dans un passage étroit, le point décalé peut tomber hors du palier. Le [contrôle complémentaire](../../tests/inspection93.cpp) vérifie les appuis sur les marches, à l’axe et à 26 cm de chaque côté, et les neuf stations des deux passages. Aplanir les paliers pour effacer ces signaux dégraderait les deux escaliers.

## Rejouer le contrôle sur CPU

Depuis la racine, après configuration du projet.

```sh
cmake --build build --target inspection93_test
ctest --test-dir build -R '^inspection93$' --output-on-failure
```

Chaque segment libre est parcouru dans les deux sens avec le volume du drone à quatre hauteurs au-dessus du profil prévu, 0,56, 1,65, 1,80 et 1,94 m. La tolérance verticale est de 2,4 cm sur les marches et les stations, 15 cm sur les détours et l’approche du portail. Ces contrôles portent sur les collisions statiques. Les piétons, les ombres, le scintillement et le débit d’images de la Radeon restent hors mesure.

## Correction rue Ménars

Le modèle 7, instance 2 du bloc 38601, commence son feuillage vers 1,54 m et culmine vers 7,42 m au-dessus du pavage. Au droit du tronc (x 3589,74 et z −1375,94), 52 retours au sol donnent une médiane à 7,99. Sur 104 retours de végétation haute, le 95ᵉ centile atteint 17,42. La différence de **9,43 m** sert d’estimation de hauteur. Le dégagement de 3,40 m sous la couronne est un choix de modélisation. Le LiDAR aérien ne mesure pas directement les branches les plus basses.

La fonction `menars` du [générateur](../../tools/paris_vincent93.py) conserve position au sol, rotation, modèle et teinte. Huit triangles prolongent le tronc avec la même section et le même matériau. La planche locale compare l’original à gauche et la correction à droite dans les deux sens et en survol. Il s’agit de vues géométriques CPU sous Embree. Le correctif est intégré à `vincentbis.ikh`, en fin de calque.

Le test inclut la ligne droite de 9,40 m et les deux segments courts de la sonde. Sur les 24 balayages de ces trois tronçons, 15 rencontraient le feuillage dans la carte de départ. Après correction, **224 balayages, 120 appuis et 3 obstacles** passent sans erreur.

La [sonde générale](../v88/releve.py) a été rejouée aux coordonnées non arrondies sur les 48 826 stations des quatre arrondissements, dont 474 incomplètes exclues. Le [relevé final](alertes.csv) compte **167 signaux contre 169** juste avant la correction de Ménars. Seules les deux lignes de Ménars disparaissent.

## Données

[Crédits et licences](../../CREDITS.md). Tracés et attributs © contributeurs OpenStreetMap, ODbL 1.0, extrait local `paris.osm.pbf`. Nuages LiDAR HD © IGN, Licence Ouverte 2.0, dalles Lambert-93 `0651_6864`, `0652_6864` et `0652_6863`. Conversion en mètres avec x = E − 647 900, z = 6 862 100 − N et y = altitude IGN69 − 26,90. Coupes de 1 m de long sur 1,72 m de large, élargies à 5 m à Ménars. Médianes de la classe 2 pour le sol, classe 5 pour la végétation haute.
