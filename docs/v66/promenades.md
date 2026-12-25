# IKAROS 0.23 · Promenades de quartier

Au jardin Nelson-Mandela, suivez les coureurs qui se croisent près de la Bourse de Commerce. Une autre allée accueille les chiens en laisse. Sous la Canopée, les visiteurs s’arrêtent pour photographier les lieux. Des livreurs longent les grands magasins du boulevard Haussmann et le secteur de l’Opéra. À Bastille, les groupes passent près de la colonne de Juillet.

À Perth, les coureurs suivent le front de mer et les berges de la Swan. On croise aussi des promeneurs avec leur chien près d’Elizabeth Quay. Les livreurs consultent leurs téléphones devant les façades de Murray Street. Les pauses suggèrent une vérification d’adresse. Le jeu ne simule ni dépôt de colis ni entrée dans les bâtiments.

## Repères en vol

Les temps sont exprimés en secondes depuis le début de la scène en mode Soleil, par temps sec. Le passage du drone à proximité peut interrompre un geste.

| Secteur | Instant | À observer |
| --- | ---: | --- |
| Les Halles | 0,88 | Deux joggeurs se croisent devant le jardin |
| Canopée | 9,80 | Une personne porte son appareil photo aux yeux |
| Boulevard Haussmann | 11,03 | Un livreur s’arrête avec son sac isotherme |
| Rivoli | 36,40 | Un croissant accompagne le café à la table centrale |
| Jardin Nelson-Mandela | 40,95 | Un chien baisse le museau pendant la pause |
| Elizabeth Quay | 1,50 | Une personne se repose sur un banc |
| Centre de Perth | 8,05 | Un groupe fait une pause photo |
| Murray Street | 55,65 | Un livreur consulte son téléphone |

## Fréquentation

Les [18 circuits](../../src/city_walks_paths.hpp) couvrent environ 1,14 km à Paris et 1,83 km à Perth en comptant les deux sens et les demi-tours. Chaque ville possède neuf boucles. Les nombres ci-dessous comptent les personnes de ce lot sur l’ensemble de la carte, bancs compris. Les piétons des autres itinéraires, les clients des terrasses et les voyageurs en gare s’ajoutent à ces effectifs.

| Éclairage | Paris sec | Paris pluie | Paris neige | Perth sec | Perth pluie |
| --- | ---: | ---: | ---: | ---: | ---: |
| Classique | 46 | 30 | 26 | 56 | 30 |
| Soleil | 48 | 33 | 29 | 57 | 28 |
| Heure bleue | 31 | 23 | 20 | 41 | 27 |

Par temps sec en mode Soleil, **trois chiens à Paris et cinq à Perth** accompagnent ces personnes. Quatre bancs parisiens et trois bancs de Perth accueillent un occupant. La [météo variable](../../src/weather.hpp) conserve les mêmes groupes pendant les averses. Les vêtements, les parapluies et les gestes changent. Perth reçoit une seconde averse au moment où il neige à Paris. L’éclairage donne une ambiance horaire. Le jeu ne consulte aucune donnée de fréquentation en temps réel.

## Aux terrasses

Parmi les [469 devantures](../../src/storefront_data.inc), 15 disposent d’une nouvelle table avec deux clients, soit **30 clients supplémentaires**. Avec les terrasses existantes, les deux cartes proposent 50 tables et 100 places occupées lorsque l’animation des rues est active.

| Carte | Devantures | Nouvelles tables | Tables au total | Clients au total |
| --- | ---: | ---: | ---: | ---: |
| Paris | 331 | 7 | 39 | 78 |
| Perth | 138 | 8 | 11 | 22 |

Les [tables de bistrot](../../src/terrace_render.hpp) ont un plateau émaillé cerclé de cuivre. Les parasols, unis ou rayés, changent de couleur selon la terrasse. À faible hauteur, on distingue le cannage des chaises, les serviettes pliées et les menus ouverts. À Rivoli, cherchez les croissants. À Perth, le lamington est un petit gâteau carré au chocolat et à la noix de coco. Les clients lèvent leur tasse, interrompent un geste et suivent du regard le drone. Les pâtisseries et les menus sont décoratifs. Les contacts suivent le corps, les tasses et le mobilier.

## Animation et contacts

Les [déplacements](../../src/city_walks.hpp) suivent l’horloge du vol. Les groupes de trois ou quatre se resserrent dans les virages. Les semelles des coureurs restent en appui le temps de la poussée. La foulée des chiens tient compte du chemin supplémentaire pris à l’extérieur des virages. Le [rendu](../../src/city_walks_render.hpp) et les contacts partagent les mêmes positions articulées. Le drone peut toucher le sac isotherme, l’appareil photo, le chien ou la laisse.

La tâche CPU des promenades ne se déclenche qu’à proximité. Elle utilise des profils de terrain précalculés et trois niveaux de détail. Une personne assise utilise l’emplacement, l’orientation et la hauteur du [banc](mobilier.md), avec une portée visuelle inférieure à celle du mobilier.

Les profils ont été relevés sur les maillages de collision de [Paris](../../assets/paris/NOTICE.txt) et de [Perth](../../assets/perth/NOTICE.txt). Les implantations des bancs proviennent de la [base de mobilier](../../src/furniture_data.inc), © les contributeurs d’OpenStreetMap, ODbL 1.0. Les trajets et les activités sont des choix de mise en scène.

## Contrôles sur CPU

Le [test](../../tests/city_walks.cpp) compare les profils au sol du jeu sur 30 192 points, avec une erreur maximale mesurée de 4,86 mm à Paris et 3,89 mm à Perth. Il vérifie les obstacles, les assises, les appuis, les contacts, les tenues et la reproduction des poses après un retour en arrière. Un échantillonnage de quatre minutes au dixième de seconde vérifie les espacements entre ces nouveaux personnages en mode Soleil sec. Ces contrôles ne mesurent pas la fluidité sur GPU.

Un contrôle complémentaire des 15 nouvelles tables a relevé les passages toutes les 50 ms pendant cinq minutes. Le piéton le plus proche est passé à 12,56 m du centre d’une table et son chien à 11,89 m. La plus petite marge horizontale entre le bord d’un parasol et la carrosserie d’un véhicule était de 1,53 m. Sur 289 points de sol par table, l’écart maximal avec la hauteur de référence de la table était de 19,22 mm. Un second contrôle de 36 000 poses a mesuré moins de 0,36 mm de décalage horizontal entre chaque tasse au repos et sa soucoupe.

Les tests intégrés couvrent les postures, les contacts et les profils de terrain. Les mesures complémentaires ci-dessus concernent cette implantation des terrasses.

~~~sh
ctest --test-dir build --output-on-failure -R '^(city_walks|people|actor_contacts|crowd|phase6|furniture)$'
~~~
