# Paris 12ᵉ · Place d’Aligre et Viaduc des Arts

## Repères en vol

- Depuis la place d’Aligre, viser l’entrée sous l’enseigne de la halle. Les quatre portes restent ouvertes. À l’intérieur, la fontaine marque le croisement des deux allées. Quatre îlots couverts encadrent la fontaine. Deux rangs de fanions courent sous les fermes, quatre autres traversent la première allée. Au retour, le clocher de la Petite Mairie se détache entre les auvents des marchands.
- Le long de l’avenue Daumesnil, les vitrines sont en retrait dans les arcades. Le passage Hennel traverse le viaduc. Deux escaliers coudés débouchent sur la promenade entre les plates-bandes.
- Le tronçon travaillé mesure 896,41 m, entre les raccordements aux bâtiments existants. L’axe de l’allée passe par `(6270.87, 16.615, 1095.43)` dans le repère du jeu. Rester au centre sous les cinq treilles. L’exercice de contrôle conserve un couloir de 1,58 m de large sur 879 m.

La halle possède 36 étals couverts et la place 22 étals forains. Le viaduc comporte 64 travées, dont deux accès, un passage et 61 vitrines. Les travées sont ajustées aux traversées de rues présentes dans la carte. Les 74 arbres du relevé initial ont été remontés sur le jardin, puis 62 autres ajoutés sur les longueurs dégarnies. Les houppiers sont réduits au débouché des passerelles. La hauteur du tablier est constante sur ce tronçon. Les plantations, les fleurs, les marchandises, les enseignes et les lumières sont des interprétations. L’horloge est fixe. Le calque ne reconstitue pas la totalité de la Coulée verte.

## Relevés et références

Les modèles sont construits pour IKAROS. Les photographies servent à déterminer la silhouette, les matériaux et les détails.

- Le [LiDAR HD de l’IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0, et les [données du fond de Paris Est](../../CREDITS.md) permettent d’estimer les dimensions. Les dalles COPC utilisées sont `0653_6861`, `0653_6862`, `0654_6861` et `0654_6862` en Lambert-93 et IGN69. En mètres, `x = E − 647900`, `z = 6862100 − N` et `y = H − 26,9`. Le modèle de la halle est calé sur la corniche basse à 13,18 m, le bandeau vitré à 16,23 m et le faîtage à 22,52 m dans le repère du jeu.
- © [contributeurs d’OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Les emprises et orientations reprennent la [halle](https://www.openstreetmap.org/way/23344389), le [marché de plein air](https://www.openstreetmap.org/way/118759777), la [Petite Mairie](https://www.openstreetmap.org/way/78146411) et son [clocher](https://www.openstreetmap.org/way/227141882). Les repères du viaduc viennent des chemins 78148923, 78146442, 78146276, 78146459, 78146499, 228005266 et 78145308, du [passage Hennel](https://www.openstreetmap.org/way/291249023) et des escaliers 123763288 et 78509804.
- La [fiche municipale du marché Beauvau](https://www.paris.fr/lieux/marche-couvert-beauvau-5480), la [rénovation](https://mairie12.paris.fr/pages/marche-d-aligre-renovation-de-la-halle-beauvau-10364), le [reportage sur le marché couvert](https://www.paris.fr/pages/un-petit-tour-au-marche-couvert-beauvau-aligre-34125) et les [images d’inauguration](https://mairie12.paris.fr/pages/inauguration-de-la-halle-beauvau-renovee-le-samedi-24-mars-10440) guident la couverture, les devantures, la fontaine et les fanions. Les deux faces du petit pavillon de l’horloge suivent les [deux portes côté place](https://www.routard.com/fr/guide/france/ile-de-france/paris/12eme-arrondissement/place-d-aligre) et cette [vue de la place d’Aligre](https://commons.wikimedia.org/wiki/File:P1060956_Paris_XII_place_d%27Aligre_rwk.JPG).
- La [promenade de Bastille à Vincennes](https://www.paris.fr/pages/de-bastille-a-vincennes-par-la-coulee-verte-4932) et la [randonnée sur la Coulée verte René-Dumont](https://www.paris.fr/pages/la-coulee-verte-rene-dumont-l-endroit-ideal-pour-une-rando-urbaine-36101) fournissent les repères du jardin. Les vues des [arcades](https://en.lebonbon.fr/paris/tops-spots/daumesnil-hidden-gems-12th/), des [ponts métalliques](https://happypontist.blogspot.com/2017/01/french-bridges-17-viaduc-des-arts-paris.html) et des [treilles](https://pvtistes.net/forum/partagez-vos-temoignages-et-vos-bons-plans/138649-la-coulee-verte-paris-11-et-12e.html) complètent le dessin. Les devantures et objets exposés s’inspirent du [Viaduc des Arts](https://www.leviaducdesarts.com/en/) et des [boutiques d’artisans](https://www.ontheluce.com/paris-promenade-plantee/). Les [lanternes de la promenade](https://www.livetheworld.com/activities/france/coulee-verte-rene-dumont) ont été adaptées aux entrées des treilles.

## Reproduction locale

Depuis la racine du jeu dans une copie de construction, utiliser le même environnement Python que pour les calques du 11ᵉ. Les mesures sont dans les scripts. Les fichiers de relevé bruts et les photos ne sont pas nécessaires pour reconstruire le calque.

```sh
source ../env.sh
"$py" -B tools/paris_douze_aligre/build.py --output ../aligre.ikh
"$py" -B tools/paris_douze_aligre/build.py --check --output ../aligre.ikh
"$py" -B tools/paris_douze_aligre/verify.py ../aligre.ikh
```

Le constructeur repart des 58 448 blocs arrêtés à `voltaire.ikh`. Il vérifie la taille des composantes avant de retirer 917 triangles obsolètes. Les pages 16079 et 16121 contiennent à la fois des retours du viaduc et deux composantes de l’ancienne nef de [Saint-Antoine](https://www.openstreetmap.org/way/94236417), respectivement de 272 et 275 triangles. La page 50712 contient la halle et la Petite Mairie. Ne pas traiter ces pages une seconde fois dans les autres calques. Les arbres du jardin proviennent de deux pages d’origine et de neuf pages de `faubourg.ikh`. La dernière passe recale les arbres de Daumesnil et Montgallet à l’aide du [tableau des axes](../paris_douze_axes/arbres.csv), nécessaire à la reconstruction. Elle modifie 18 pages, dont neuf communes au viaduc, en déplaçant 279 arbres et en retirant 15 implantations gênantes. Les 136 arbres du jardin restent en place.

Installer le calque brut avec les quatre autres calques du 12ᵉ, puis recaler ensemble leurs indices avant de recalculer les caches du projet.

```sh
cp ../aligre.ikh assets/paris/aligre.ikh
"$py" -B tools/paris_douze/assemble.py
"$py" -B tools/paris_douze_aligre/build.py --check
"$py" -B tools/paris_douze_aligre/verify.py
```

Le premier contrôle compare chaque bloc au générateur, indépendamment du décalage final des nouveaux indices. Le second relit le binaire et teste les triangles ajoutés, y compris les détails de proximité, les quatre côtés de la fontaine et la présence des vitrages opalins. Il déplie les trois modèles d’arbres du jeu avec l’échelle et l’orientation de chaque instance. Il vérifie les couloirs de vol par séparation de volumes sur toute leur longueur. Ce contrôle géométrique sur CPU reste limité au calque. Les contacts avec les autres constructions et les personnages nécessitent un test de la scène assemblée dans le moteur.
