# Tuileries et Port du Louvre, 1er arrondissement

Longer le mur sud du jardin depuis la Concorde. À hauteur du Louvre, le trottoir se maintient au-dessus de la chaussée qui descend dans la trémie. De l'autre côté de la terrasse, l'allée du Bord de l'Eau monte en pente douce. Sur le port, viser le côté intérieur du chemin pour éviter les bornes d'amarrage. Les arbres et les appuis des ponts restent en place.

## Relevé et correctif

Le terrain interpolait entre deux hauteurs sur plusieurs mètres. Les pans inclinés empiétaient sur le trottoir. Le [générateur](../../tools/paris_quais90.py) recoupe les triangles du terrain à chaque changement de pente, avec un même bord pour les deux tuiles adjacentes. Le maillage sert au rendu et aux appuis. Les murs ont un léger fruit, une assise et un couronnement. Les montants et les deux lisses principales des garde-corps sont physiques. Les barreaux et les croisillons sont des détails proches.

| Emprise | Intervention |
| --- | --- |
| Quai des Tuileries | 281 m de trottoir, soutènement côté jardin, bordure de chaussée et trois tronçons de garde-corps. Maintien des ouvertures de 2,28 m et 3,17 m. |
| Quai Aimé Césaire | 358 m depuis la grille. Deux soutènements distincts bordent la trémie. À la station 295, le haut du jardin atteint 9,76 m, le trottoir 7,89 m et la voie basse environ 3,53 m dans le repère du jeu. Le garde-corps suit la rive du trottoir sur 94 m. Le tunnel sous la couverture reste à traiter séparément. |
| Allée du Bord de l'Eau | 106 m de chemin en stabilisé sous le mur intérieur de la terrasse. Hauteur du sol de 6,49 à 7,89 m. |
| Port du Louvre | Trois sections de 58, 120 et 116 m entre les ouvrages. La rampe attenante, sur 36,5 m, descend de 5,79 à 2,16 m entre les niveaux du quai haut et du port. Bord de Seine recoupé uniquement sur les faces sèches. |

Ces longueurs sont les stations projetées sur les cordes du relevé, raccords compris. Le programme conserve les faces en contact avec le lit de la Seine octet pour octet. Il contrôle les limites extérieures et les altitudes extrêmes des trois tuiles riveraines déjà reprises, 1764 après Ponts et 1896 et 1897 après Guichets. La tuile sèche 1766 partage aussi un calque antérieur. Treize tuiles sont remplacées. Cinq blocs supplémentaires servent aux garde-corps.

## Diagnostic par voie

La [sonde](../v88/sonde.cpp) et son [relevé](../v88/releve.py) ont été relancés sur la base de 53 672 blocs et ce seul ajout. Dans le 1er, 13 251 stations ont été parcourues, dont 44 sans les cinq appuis nécessaires. Les [423 alertes initiales](../v89/alertes.csv) deviennent **236**. On retrouve 235 positions initiales et une nouvelle alerte. Celle-ci se situe à X 3364,15 et Z −251,82. L'écart transversal atteint 66,6 cm auprès de la rampe mesurée, pour seulement 4 mm dans le sens de marche. Les 105 contacts restent présents.

Les colonnes **axe**, **travers** et **contact** portent sur le relevé après intervention. Elles se recoupent. La sonde réagit à partir de 30 cm sur l'axe en 2 m, 45 cm entre le centre et l'un des côtés à 2 m ou un contact à 1,80 m. Pour les autres emprises, les blocs cités servent à localiser les contrôles à venir. Une collision sur une corde OSM ne suffit pas à autoriser une ouverture dans le bâti.

| Voie | Avant | Après | Axe | Travers | Contact | Diagnostic et suite |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| Quai Aimé Césaire | 95 | 32 | 0 | 32 | 0 | 31 sondes franchissent le garde-corps de la trémie et une atteint le raccord à la grille, X 2610,71. |
| Port du Louvre | 89 | 68 | 16 | 57 | 19 | 15 contacts avec les arbres des blocs 41468, 41801 et 40951. Quatre aux ouvrages, dont deux sur le bloc 4131. Vérifier en priorité les superpositions de tablier aux X 2952 à 2979 et 3517 à 3529. |
| Quai des Tuileries | 77 | 2 | 0 | 2 | 0 | Départ en courbe côté Concorde, avant le profil continu. |
| Allée du Bord de l'Eau | 33 | 5 | 0 | 5 | 0 | Raccord occidental des voies 96233361 et 964866607. |
| Passage de la Canopée | 31 | 31 | 0 | 0 | 31 | Contrôler le niveau de vol dans le Forum. Les contacts portent sur plusieurs blocs, dont 52884 et 52885. |
| Rue des Innocents | 17 | 17 | 0 | 0 | 17 | 16 contacts avec des arbres, un avec le détail 47802. |
| Place Marguerite de Navarre | 15 | 15 | 2 | 15 | 0 | Revoir en coupe l'accès 689291451 avec les seuils du Forum. |
| Place du Louvre | 11 | 11 | 0 | 0 | 11 | Arbres des blocs 42924, 41460 et 38817. Vérifier l'axe de cheminement entre les rangées. |
| Passage des Deux Pavillons | 4 | 4 | 0 | 1 | 3 | Mesurer les deux entrées du bloc 14013. |
| Place Dauphine | 4 | 4 | 1 | 3 | 0 | Examiner les deux voies 53567908 et 53567927 ensemble. |
| Avenue du Général Lemonnier | 3 | 3 | 3 | 0 | 0 | Vérifier le profil de circulation du tronçon 14882406. |
| Village Saint-Honoré | 3 | 3 | 0 | 0 | 3 | Croiser les deux axes avec les porches du bloc 14078. |
| Allée Saint-John Perse | 3 | 3 | 0 | 3 | 0 | Relever la rive du chemin 776067745. |
| Place Maurice Quentin | 3 | 3 | 0 | 3 | 0 | Vérifier le dévers de l'emprise 1036607484. |
| Pont Royal | 2 | 2 | 1 | 2 | 0 | Contrôler le tablier indépendamment du terrain. |
| Terrasse des Feuillants | 2 | 2 | 0 | 0 | 2 | Arbres 43983. |
| Place du Marché Saint-Honoré | 2 | 2 | 0 | 0 | 2 | Arbres 42982 et 41859. |
| Galerie du Théatre Français | 2 | 2 | 0 | 0 | 2 | Relever piles et seuils 15108 et 49579. |
| Passage de Beaujolais | 2 | 2 | 0 | 0 | 2 | Mesurer les porches du bloc 13984. |
| Passage Potier | 2 | 2 | 1 | 0 | 1 | Niveau du seuil et élévation du bloc 13955. |
| Rue de Beaujolais | 2 | 2 | 0 | 2 | 0 | Revoir les bords de la voie 19856737. |
| Rue du Bouloi | 2 | 2 | 0 | 2 | 0 | Revoir les bords de la voie 34321458. |
| Allée Blaise-Cendrars | 2 | 2 | 2 | 2 | 1 | Relever la rupture de niveau au bloc 13440. |
| Rue Sainte-Opportune | 2 | 2 | 0 | 0 | 2 | Un contact bâti 14141 et un arbre 38729. |
| Place de la Concorde | 1 | 1 | 0 | 1 | 0 | Raccord de la voie 1330892444. |
| Passage des Jacobins | 1 | 1 | 0 | 0 | 1 | Contrôler le bâti 13892. |
| Passage des jacobins | 1 | 1 | 0 | 0 | 1 | Autre libellé OSM, bâti 13863. |
| Galerie de Nemours | 1 | 1 | 0 | 0 | 1 | Partage le bloc 49579 avec la galerie du Théâtre Français. |
| Passage du Perron | 1 | 1 | 1 | 0 | 0 | Vérifier le seuil de la voie 220149432. |
| Galerie Véro-Dodat | 1 | 1 | 0 | 0 | 1 | Vérifier l'ouverture du bloc 14046. |
| Rue Henri Robert | 1 | 1 | 1 | 0 | 0 | À contrôler avec la place Dauphine. |
| Allée Elsa Triolet | 1 | 1 | 0 | 0 | 1 | Arbre 39895. |
| Allée Jules-Supervielle | 1 | 1 | 1 | 0 | 0 | Profil de la voie 569285568. |
| Passage de la Reine de Hongrie | 1 | 1 | 0 | 0 | 1 | Seuil du bloc 15420. |
| Rue Montorgueil | 1 | 1 | 0 | 1 | 0 | Raccord de la voie 146715473. |
| Rue Rambuteau | 1 | 1 | 1 | 0 | 0 | Profil de la voie 1242762597. |
| Rue des Lavandières Sainte-Opportune | 1 | 1 | 0 | 0 | 1 | Arbre 41866. |
| Rue de la Grande Truanderie | 1 | 1 | 0 | 0 | 1 | Arbre 39763. |
| Rue de la Petite-Truanderie | 1 | 1 | 0 | 0 | 1 | Même bloc arboré 39763. |

## Contrôles et sources

Le [test CPU](../../tests/quais90.cpp) vérifie 611 niveaux, 202 balayages dans les deux sens et les contacts avec les soutènements et garde-corps. Le chemin passant près du bloc 45321 contourne ses bornes côté terre. Les vues géométriques ne mesurent ni la fluidité ni les matières du rendu Vulkan.

- © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, extrait local `.work/phase3-023/furniture/paris.osm.pbf`. Axes 179123285, 468885444, 444342115, 964866607, 54201721 et 54201553. Murs 751327844 et 1209533135. Garde-corps 1319135688 à 1319135690.
- IGN LiDAR HD, Licence Ouverte 2.0, dalles Lambert-93 0650 et 0651, rangées 6862 et 6863. X = Est − 647900, Z = 6862100 − Nord, Y = altitude IGN69 − 26,90. Comparaison des profils du jeu avec le premier quartile des retours disponibles dans un rayon de 48 cm, tous les 12 m puis 6 m sur les zones resserrées. Les tabliers et le mobilier peuvent masquer le sol. Les changements de pente et les limites sont interpolés manuellement à partir des profils voisins.
- Les teintes, la forme des dalles et du couronnement, le dessin des grilles et le parapet de la trémie sont interprétés. Aucune photographie de détail vérifiée pour ce lot. Les portails des tunnels, les dessous de pont et la ligne d'eau demandent des relevés spécifiques.

Pour régénérer le calque isolé avant assemblage, utiliser `python3 tools/paris_quais90.py --out .work/quais90/quais.ikh` sur la base arrêtée à `templecour.ikh`. Les ajouts sont réindexés à l'assemblage.

## La nouvelle alerte au pied de la rampe

Sur la voie 54201553 à X 3364,15 et Z −251,82, la sonde lit 1,823 m au centre, 2,489 m vers la rampe et 1,612 m côté Seine. L’écart transversal maximal passe de 29,2 à 66,6 cm. La variation sur les deux mètres de l’axe reste de 4 mm. Le test vérifie les deux niveaux et la traversée de la corde dans les deux sens à 1,80 m. À 32 cm environ avant cette station, le biseau en bord de Seine dépasse 10° et le drone ne peut pas s’y poser. Cette limite existait déjà. La bande décalée de 60 cm vers la terre passe les contrôles d’appui.

Les deux vues de la rampe et du quai comparent la géométrie sur CPU. Les photographies d’ensemble du [port du Louvre](https://en.wikipedia.org/wiki/Port_du_Louvre) et de [l’accès au tunnel des Tuileries](https://www.leparisien.fr/info-paris-ile-de-france-oise/transports/paris-a-pied-a-cheval-ou-a-velo-la-nouvelle-vie-du-tunnel-des-tuileries-13-10-2019-8172030.php) illustrent le contexte. Elles ne donnent pas les cotes du raccord. Les anneaux, les détails du parapet et l’accès sous le tablier nécessitent toujours des vues rapprochées.
