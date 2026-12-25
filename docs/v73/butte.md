# Montmartre en vol · du parvis à la rue Cortot

Les deux points de départ les plus proches sont le **parvis du Sacré-Cœur** et la **place du Tertre**. Du parvis, regarde Paris au sud. En descendant vers le square, retourne-toi pour cadrer les trois niches de la fontaine sous les dômes. Les deux cabines du funiculaire passent à l’ouest des grandes marches. Derrière le Tertre, la rue des Saules mène à la Maison Rose.

Les numéros ci-dessous sont les lignes du [catalogue parisien](../../tools/paris-200.csv), de 101 à 110. Les numéros du sélecteur de départ du jeu sont différents.

## Relevés

Les mesures proviennent du [LiDAR HD de l’IGN](https://geoservices.ign.fr/lidarhd), en particulier de la dalle 0651_6866. Les [empreintes des dalles](points-ign.sha256) et la [notice de la carte](../../assets/paris/NOTICE.txt) accompagnent les sources. Les emprises, escaliers, chemins et rails sont issus de l’extrait local © [contributeurs d’OpenStreetMap](https://www.openstreetmap.org/copyright). Les coordonnées du jeu suivent la [convention de l’étude des silhouettes](sommets.md). Les cotes Y ci-dessous ont pour origine 26,90 m NGF.

| Lieu | Ce que le relevé a permis de caler | Détails interprétés |
|---|---|---|
| 101 · Parvis | Le point de contrôle vise le sud depuis le haut des marches. Le terrain et les silhouettes lointaines servent aussi au panorama. | La brume et les couleurs changent selon l’heure. La basilique conserve son modèle existant. |
| 102 · Square Louise-Michel | Le parterre reprend les paliers sous la basilique, le plan du bassin et l’axe des volées centrales. Les 282 marches modélisées se répartissent en 34 en haut et quatre volées de 62 en contrebas. | Les trois niches sont creuses. Des jets tombent dans les vasques, puis dans le bassin. Les deux ailes du jardin et les ornements sculptés sont simplifiés. |
| 103 · Funiculaire | Les voies suivent les tracés 29403578 et 334709716. Les deux gares remplacent des volumes résidentiels. | Les façades vitrées, les portillons et les habillages des cabines sont reconstruits. Les horaires sont propres au jeu. |
| 104 · Saint-Pierre de Montmartre | L’emprise 23884336 place le clocher au nord de la nef. Le nuage situe le haut de sa couverture à Y 130,18 et le faîte de la nef vers Y 120,2. | La croix au-dessus de la couverture, les baies géminées, les contreforts du chevet et les trois portes sont dessinés en volume. |
| 105 · Musée de Montmartre | La maison du Bel Air reprend l’emprise 77725721. Le chemin du jardin nord est à Y 89,89 à dix mètres du centre. Le côté cour atteint Y 94,44 à onze mètres. | Deux façades différentes, cinq travées, volets, lucarnes, allées et arceau végétal. Les autres bâtiments du musée restent simplifiés. |
| 106 et 107 · Maison Rose et Consulat | Les façades suivent les angles de rue, les toits existants et la pente des trottoirs. | Les enseignes, les menuiseries et les jardinières sont modélisées. Six tables à deux places suivent la pente. |
| 108 à 110 · Tertre | Les devantures suivent les façades déjà raccordées au pavage de la place. | La Mère Catherine, le Clairon des Chasseurs et la Crémaillère ont chacun une devanture. Cette dernière reprend la travée disponible, environ neuf mètres au nord du point cartographique. |

### Pente et mouvement des cabines

Le [profil des voies](../../tools/paris_funiculaire.py) part de X 3 895,125 et Z −3 064,81 en direction de X 3 887,99 et Z −3 172,22. On note *s* la distance horizontale sur cet axe. Un ajustement linéaire sur 7 971 retours classés sol, entre 9 et 98 m et à moins de 3,8 m de l’axe, donne **Y = 51,1531 + 0,354778 × s**. L’écart absolu médian est de 5,4 cm. Neuf écarts sur dix sont inférieurs à 10,1 cm sur ce même échantillon.

Les [cabines](../../src/paris_funicular.hpp) se déplacent sur deux voies indépendantes. Le plancher reste horizontal. Une traversée dure 38 secondes dans la simulation et les arrêts durent respectivement 14 et 17 secondes. La vitesse augmente et diminue progressivement. Le contact avec le drone utilise la vitesse de la cabine et son enveloppe visible. La pause du jeu arrête aussi le funiculaire.

Le [square](../../tools/paris_louise.py) sépare les filets d’eau, qui laissent passer le drone, des bassins qui interdisent l’atterrissage. Les empreintes de jets pilotent les rides à la surface. Les [deux bâtiments du haut de la butte](../../tools/paris_belair.py) et les stations remplacent cinq volumes génériques dans le panorama. La génération vérifie que chaque nouveau toit couvre effectivement l’ancienne emprise avant de produire le fichier.

## Références visuelles

Les photos ont servi à lire les volumes, les teintes et les détails que le nuage de points ne tranche pas. Aucune photographie de référence n’est intégrée aux textures.

- Les [jardins vus depuis le bas](https://cdn.paris.fr/eqpts-prod/2024/07/21/large-4f8e6f81dd3c7102a02af8d1b8585016.jpg) et la [fontaine du square](https://www.pariszigzag.fr/insolite/lieux-insolites/square-louise-michel-montmartre/) guident les paliers et la balustrade.
- L’[historique de la RATP](https://www.ratp.fr/decouvrir/patrimoine/histoire-funiculaire-montmartre), les [cabines sur la pente](https://www.bahnbilder.de/1200/die-funiculaire-de-montmartre-paris-1352285.jpg), la [seconde vue des voies](https://www.bahnbilder.de/1200/die-funiculaire-de-montmartre-paris-1352287.jpg) et les [gares](https://www.wisevisitor.com/montmartre-funicular/) servent de repères au funiculaire.
- Pour Saint-Pierre, les vues du [chevet](https://commons.wikimedia.org/wiki/File:StPierreDeMontmartreFromEast.jpg), du [clocher](https://upload.wikimedia.org/wikipedia/commons/c/cc/Eglise_Saint-Pierre_de_Montmartre_%40_Paris_%2834186065716%29.jpg) et du [portail](https://cdn.sortiraparis.com/images/80/62403/371970-l-eglise-saint-pierre-de-montmartre-a-paris.jpg) distinguent les trois façades.
- Pour le musée, la [maison du Bel Air](https://locations.filmfrance.net/sites/default/files/styles/colorbox_location_photo_zoomed/public/photos/musee-de-montmartre-bel-air-garden-216870/20231214104040.jpg?itok=863YW-pg) et les [jardins Renoir](https://upload.wikimedia.org/wikipedia/commons/6/63/Paris_Mus%C3%A9e_Montmartre_Jardins_Renoir_%283%29.JPG) montrent le dénivelé et la disposition des ouvertures.
- Les [deux](https://commons.wikimedia.org/wiki/File%3AMontmartre_Maison_Rose_002.JPG) [angles](https://img.locationscout.net/images/2019-11/la-maison-rose-montmartre-france_l.jpeg) de la Maison Rose et les vues du Consulat [en 2019](https://commons.wikimedia.org/wiki/File%3ARestaurant_Le_Consulat_Montmartre%2C_Paris_6_May_2019.jpg) et [en 2022](https://commons.wikimedia.org/wiki/File%3ALe_Consulat%2C_Montmartre%2C_Paris_2022.jpg) guident les [devantures](../../tools/paris_cafes.py).
- Les photographies du [Clairon des Chasseurs](https://commons.wikimedia.org/wiki/Category%3AAu_Clairon_des_Chasseurs) et de la [Crémaillère](https://www.cometoparis.com/catalog/la-cremaillere-1900-valentines-day-9036) servent de références pour les [stores de la place](../../tools/paris_tertre.py).

## Reproduire les contrôles

Depuis la racine du projet, utiliser l’environnement de construction des [quartiers parisiens](../../tools/paris_reperes.py) avec les archives de la carte présentes. La dernière archive attend les 52 391 blocs précédents. Elle reprend treize secteurs dont cinq au sol, puis en ajoute dix-neuf. Les scripts lisent les cotes déjà ajustées. Ils n’accèdent pas au réseau.

```sh
sortie=$(mktemp -d .work/montmartre-XXXXXX)
python3 tools/paris_sommets.py "$sortie/sommets.ikh"
cmp "$sortie/sommets.ikh" assets/paris/sommets.ikh
python3 tools/paris_montmartre_survey.py "$sortie/montmartre.ikh"
cmp "$sortie/montmartre.ikh" assets/paris/montmartre.ikh
PYTHONPATH=tests python3 -m unittest test_paris_montmartre test_paris_sommets
cmake --build build --target reperes_test funicular_test
ctest --test-dir build -R '^(reperes|funicular)$' --output-on-failure
```

La place du Tertre est produite avec les autres quartiers par `tools/paris_reperes.py --output DOSSIER_NEUF`. Si sa géométrie change, vérifier la correspondance avec les archives suivantes. Après modification des bâtiments, recalculer le [panorama](../../tools/paris_toits/README.md#panorama-parisien-de-la-023) et la lumière précalculée, puis refaire les vues du lanceur.
