# Le Marais à hauteur de rue

Depuis la rue Vieille-du-Temple, le caniveau central des Rosiers conduit à la façade jaune de Sacha Finkelsztajn puis au store sombre de l’As du Fallafel. Après le coude, la rue s’élargit vers la rue Pavée. Au nord de celle-ci, la chaussée laisse place à des dalles de plain-pied entre les bancs et les arceaux. À l’angle de la rue Malher, un banc circulaire entoure l’arbre existant.

La rue des Francs-Bourgeois garde ses trottoirs étroits, ses potelets et une circulation à l’est. Rue de Bretagne, les terrasses accompagnent le marché. Les étals devant le 39 et les grilles appartiennent au calque nord. Le double marquage de Saint-Paul suit sur 247,51 m les deux sens de circulation des [cyclistes](marais-vie.md).

Le calque `maraisrues.ikh` porte **28 vitrines, 21 stores, 12 terrasses, 40 tables, 80 chaises, 60 arceaux, quatre bancs et 192 potelets**. Vingt paires de potelets sont reliées par une barrière en croix. Les noms sont tracés sur les enseignes. Les intérieurs réutilisent les matériaux du simulateur. Les largeurs des commerces, les teintes et la disposition des tables sont des interprétations. Les photos et les points d’intérêt correspondent à plusieurs dates et ne constituent pas un inventaire commercial actuel.

## Mesures et sources

Les axes et les emplacements commerciaux viennent des données © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Les identifiants des voies figurent dans le [relevé](../../tools/paris_maraisrues.json). Un identifiant négatif indique que le générateur lit les points en sens inverse pour assembler une ligne continue. Le sens de circulation est contrôlé à part. L’extrait utilisé a pour SHA-256 `aaae1985604d779a10a1df4229d91ee39643dfaaad2c6b8750d950abbb9af920`.

Le [relevé LiDAR](../../tools/paris_maraisrues_survey.py) vérifie les empreintes des dalles 0652_6862, 0652_6863, 0653_6862 et 0653_6863 du [LiDAR HD de l’IGN](https://geoservices.ign.fr/lidarhd), [Licence Ouverte 2.0](https://www.etalab.gouv.fr/licence-ouverte-open-licence/). En Lambert-93 et IGN69, le jeu emploie X = Est − 647 900, Z = 6 862 100 − Nord et Y = altitude − 26,9 m.

Tous les 12 m à partir de la station 6 m, `sections` donne l’abscisse, la hauteur médiane des retours de sol dans un rayon de 85 cm, leur nombre et les deux distances au bâti. Chaque distance au bâti utilise le premier centile des retours de classe 6 du côté considéré dans une section longue de 2 m, à 16 m maximum du centre. Il faut au moins huit retours de ce côté. La médiane de ces distances par tronçon détermine les limites du dallage, avec 58 cm de marge vers les bâtiments et des bornes par rue. Les surplombs de toiture et les interruptions du bâti limitent la précision de cette estimation. Les vitrines prennent appui directement sur les murs du jeu.

| Rue | Stations utilisées / relevées | Retours sol, classe 2 | Traitement |
| --- | ---: | ---: | --- |
| Rosiers | 26 / 26 | 554 | Pavés décalés, caniveau, desserte pavée à l’est |
| Francs-Bourgeois | 61 / 61 | 1 625 | Bordures, trottoirs, traversées |
| Vieille-du-Temple | 73 / 73 | 1 976 | Chaussée, débouchés et terrasses |
| Pavée | 19 / 20 | 420 | Partie piétonne et placette Malher |
| Bretagne | 40 / 40 | 1 246 | Bande cyclable, livraisons, marché |
| Debelleyme | 3 / 3 | 68 | Liaison piétonne avec la rue de Poitou |

Sur 5 889 retours de sol, 5 882 participent aux 222 contrôles. La station 198 m de la rue Pavée n’en compte que sept. Le maillage conserve les pentes qui portent déjà les piétons et les véhicules. Après chargement des trois calques du Marais, l’écart absolu entre la surface du jeu et ces médianes atteint **3,2 cm en médiane et 13,7 cm au maximum**. Ces valeurs concernent les stations contrôlées sur les axes.

## Photographies et aménagements

Les clichés servent au repérage des matériaux, des couleurs et du mobilier. Le jeu ne contient aucune de ces images.

| Vues Panoramax | Auteur et date | Détails retenus |
| --- | --- | --- |
| [Pavés des Rosiers](https://panoramax.openstreetmap.fr/api/pictures/50a5c4a0-d32e-43d7-9fe2-1f2cddc36148/sd.jpg), [Sacha et Ernest](https://panoramax.openstreetmap.fr/api/pictures/8dae7017-3efc-4b63-9912-06960e15096b/sd.jpg), [l’As](https://panoramax.openstreetmap.fr/api/pictures/94b4b6ca-7193-4938-abe3-8ac3dfa34906/sd.jpg), [section est](https://panoramax.openstreetmap.fr/api/pictures/b8050ae4-9640-4b6f-80de-3b7061d45e46/sd.jpg) | jerome92370, 8 décembre 2025 | Caniveau, enduits jaune et rouge sombre, boiseries vertes, bande de desserte |
| [Francs-Bourgeois](https://panoramax.openstreetmap.fr/api/pictures/2be556ce-415c-4bc1-82f1-3c7ebd9f30e8/sd.jpg), [boulangerie](https://panoramax.openstreetmap.fr/api/pictures/ea921553-447f-434b-b680-889f90b270d2/sd.jpg), [Vieille-du-Temple](https://panoramax.openstreetmap.fr/api/pictures/64fbeb04-8063-4e65-9d51-951f97e9a0c7/sd.jpg) | benoitdd, 9 juin 2025 | Potelets, passages, façade sombre et store de café |
| [Rue Pavée](https://panoramax.openstreetmap.fr/api/pictures/df3613cc-d3e0-424e-9b55-a26464be442b/sd.jpg) et [angle des Rosiers](https://panoramax.openstreetmap.fr/api/pictures/c565e70f-2405-4733-9e21-6790961e4b09/sd.jpg) | pyrog, 23 août 2025 et jerome92370, 8 décembre 2025 | Dallage et raccord pavé |
| [Bretagne côté marché](https://panoramax.ign.fr/api/pictures/9888b61e-d396-4f8d-80dc-12acbdf7a91d/sd.jpg), [est](https://panoramax.ign.fr/api/pictures/3bfb6e1c-1dd3-4ed3-b724-833cf3415593/sd.jpg) et [terrasse de Charlot](https://panoramax.ign.fr/api/pictures/785158b6-9dae-4da8-861e-3ea1fcaa6ede/sd.jpg) | leo_mdp, 29 juillet 2025 et Immergis, 11 juillet 2024 | Espace entre chaussée et commerces, tables et chaises |
| [Rivoli à Saint-Paul](https://panoramax.ign.fr/api/pictures/16949097-0908-4ba3-9d25-e1ba654ae540/sd.jpg) | nassigny, 29 octobre 2026 | Double ligne claire et interruptions aux carrefours |

Les trois premières lignes proviennent de Panoramax OpenStreetMap France sous [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/). Les deux dernières proviennent de Panoramax IGN sous Licence Ouverte 2.0. Les vues de la rue de Bretagne précèdent la [fermeture de la halle et l’installation provisoire des commerçants](https://www.paris.fr/lieux/marche-couvert-des-enfants-rouges-5461).

La [fiche de travaux de la rue Pavée](https://cdn.paris.fr/paris/2025/01/20/lar-rues-pavee-et-malher-stvc-v2-1ys8.pdf) décrit la mise à niveau et le banc circulaire. Le modèle garde une sélection des assises annoncées et reprend les [deux](https://www.openstreetmap.org/node/12895288219) [bancs](https://www.openstreetmap.org/node/12895288220) et les [deux groupes](https://www.openstreetmap.org/node/12895288213) [d’arceaux](https://www.openstreetmap.org/node/12895288215) relevés le 7 juin 2025. Rue de Bretagne, le tracé suit la [voie cyclable](https://www.openstreetmap.org/way/1223408708) et tient compte du [projet municipal](https://mairiepariscentre.paris.fr/pages/la-rue-de-bretagne-bientot-cyclable-21263). Les bordures, le caniveau, la peinture et les 40 traversées intégrées au calque sont des changements de matériau sur le relief continu. Leurs couleurs et largeurs sont estimées.

## Trafic et contacts

L’[arrêté 2006-020 du 24 mars 2006, page 882](https://cdn.paris.fr/paris/2020/02/26/20c94d66a27160f4580e49208fed34c1.pdf#page=10) et la [voie OSM 28681324](https://www.openstreetmap.org/way/28681324) identifient le tronçon piéton de la rue Debelleyme entre Poitou et Vieille-du-Temple. Le circuit 765 faisait passer sept véhicules en boucle sur cette liaison. En refermant sa polyligne IKT, 33,68 m du trajet se trouvent à moins de 1,60 m de l’axe piéton de 32,77 m. Le [registre de circulation](../../src/paris_traffic.hpp) retire la boucle entière du dessin et des contacts, y compris ses portions voisines. Le passage 354 conserve son piéton, les identifiants des carrefours et les 413 profils SUMO restent valides.

Rue de Bretagne, le [tronçon à double sens](https://www.openstreetmap.org/way/389273446) porte `parking:left=no`. Cinq voitures disparaissent de ce côté, une sixième libère l’aire de livraison du marché. Les véhicules opposés et leurs couleurs restent en place. Les circuits 308 et 644 desservent l’est des Francs-Bourgeois, le 325 croise Vieille-du-Temple et le 348 rejoint la rue de Bretagne depuis Charlot. Aucun nouveau trajet automobile ou profil SUMO n’est créé. Les horaires du simulateur ne représentent pas des comptages locaux.

Le [test CPU](../../tests/maraisrues.cpp) contrôle 15 sols, les vitrines, les bancs, une table, le store et le dégagement de la file de l’As. Il sonde les deux sens de la piste de Saint-Paul en 246 points. Sur 180 secondes simulées à 16 Hz, les 52 conducteurs des quatre circuits actifs donnent 149 760 positions vérifiées avec leurs contacts et le piéton de Vieille-du-Temple fournit 918 échantillons en mouvement. Les essais local, calme et pointe donnent les mêmes effectifs. Les tests de files et de carrefours vérifient séparément les profils SUMO. Ces contrôles fonctionnels ne mesurent pas les performances graphiques.

## Reconstruction et audit

Le relevé livré suffit au [générateur](../../tools/paris_maraisrues.py) avec NumPy et Shapely à triangulation contrainte. Son renouvellement demande les données d’origine, SciPy, laspy avec lazrs, pyproj et osmium. Exécuter depuis la racine du dépôt. Le calque sud doit précéder les rues et le calque nord être disponible pour l’audit d’ensemble.

```sh
python3 tools/paris_maraisrues_survey.py paris.osm.pbf /chemin/vers/les/dalles-ign
python3 tools/paris_maraisrues.py
python3 tools/paris_maraisrues_audit.py
ctest --test-dir build -R '^(maraisrues|traffic_rules|sumo_queue|corridors|corridors_calm)$' --output-on-failure
```

Le générateur compare les périmètres et les aires avant l’écriture. Il remplace 1 810 triangles de voirie par 17 052 sur 24 dalles. Les 18 blocs de [mobilier](../../tools/paris_maraisrues_mobilier.py) contiennent 39 872 triangles répartis à 58 et 132 m. Deux réutilisent les anciens blocs du store de Glou et 16 sont ajoutés. Le calque écarte 44 triangles provenant de onze stores génériques superposés aux nouvelles façades et conserve les 115 autres triangles des blocs d’origine. L’archive seule pèse 919 330 octets. Sa reconstruction locale et celle du relevé ont donné des fichiers identiques à l’octet.

L’[audit de la carte assemblée](../../tools/paris_maraisrues_audit.py) vérifie les 252 appuis des vitrines sur les murs et leur orientation vers la rue. Il recherche aussi les anciens stores qui traverseraient une nouvelle devanture. Il compare le mobilier aux lampadaires, arbres, 821 circuits et 4 565 places de l’archive source, en tenant compte des retraits locaux. Les marges planimétriques de 1,56 m autour des polylignes des circuits et de 1,12 m autour du segment longitudinal de 4,48 m des voitures garées servent à détecter les conflits. Le raccord de Carnavalet reprend 8,79 m² du bord intérieur du trottoir. Les 736 triangles spécifiques à la chaussée, aux bordures ou aux traversées sur les trois dalles communes au nord et les 39 triangles de parvis de la dalle 2168 au sud restent identiques à l’octet.
