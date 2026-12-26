# Quatre verrières entre Saint-Marc et le faubourg Montmartre

Depuis la rue Saint-Marc, levez le nez à l’approche du passage transversal de la galerie des Variétés. Les plaques du graveur Stern sont sur le premier arc. Dans Jouffroy, l’horloge de l’hôtel Chopin annonce l’escalier à gauche. Dans Verdeau, la seconde horloge précède le coude vers la rue du Faubourg-Montmartre.

## Des points IGN aux volumes

Le [relevé](../../tools/paris_boulevards_survey.py) extrait les points du LiDAR HD IGN, dalle [0651_6864](https://data.geopf.fr/telechargement/download/LiDARHD-NUALID/NUALHD_1-0__LAZ_LAMB93_KE_2025-06-06/LHD_FXX_0651_6864_PTS_LAMB93_IGN69.copc.laz), Licence Ouverte 2.0. Les axes suivent les chemins [152319685](https://www.openstreetmap.org/way/152319685), [108264426](https://www.openstreetmap.org/way/108264426), [655016267](https://www.openstreetmap.org/way/655016267) et [108264420](https://www.openstreetmap.org/way/108264420), © contributeurs OpenStreetMap, [ODbL 1.0](https://www.openstreetmap.org/copyright).

Le [fichier de mesures](../../tools/paris_boulevards.json) conserve le nombre de points dans la bande centrale de 50 cm, à 30 cm au moins des extrémités. La médiane porte sur les retours des classes 1 et 6 entre 15 et 23 m au-dessus du zéro de la carte. Comme dans le reste de Paris, on retranche 26,90 m aux altitudes IGN69. Le sol de référence pour la dernière colonne suit le profil de jeu.

| Nef du sud au nord | Longueur vitrée retenue | Retours | Faîtage, repère Seine | Bas du vitrage, repère Seine | Hauteur du faîtage au-dessus du sol, sud puis nord |
| --- | ---: | ---: | ---: | ---: | ---: |
| Panoramas | 80,10 m | 415 | 19,73 m | 18,13 m | 9,59 puis 9,05 m |
| Jouffroy, côté hôtel Chopin | 67,60 m | 525 | 21,42 m | 19,16 m | 11,17 puis 11,57 m |
| Jouffroy, côté Grange-Batelière | 31,60 m | 275 | 17,64 m | 15,80 m | 9,47 puis 10,05 m |
| Verdeau | 39,00 m | 365 | 18,32 m | 15,76 m | 11,46 puis 11,92 m |

Les 218,30 m correspondent aux ouvertures retenues sous verre. Les vestibules, l’escalier et les autres zones sous les bâtiments ont leur propre couverture. On a conservé un faîtage horizontal par nef. La largeur libre, la flèche de chaque profil et les limites des pans restent des estimations. Les coupes transversales du nuage donnent une enveloppe. Les hauteurs des porches, le rythme des baies, les moulures, les montants et la position des luminaires sont interprétés d’après les photographies. Le passage nord de Jouffroy reprend le profil du premier à une échelle réduite.

## Trois silhouettes en vol

- **Panoramas**. Toit à deux versants droits, petits aérateurs de faîtage, lanternes centrales à quatre faces et fenêtres hautes sur enduit clair. Deux arcs franchissent la nef près de Stern. La position des plaques historiques est approchée à partir du croisement et de la boutique au 47.
- **Jouffroy**. Les deux verrières en ogive changent de hauteur de part et d’autre de l’escalier. Les lampes en applique alternent entre les deux rives. Au-dessus de l’hôtel Chopin, la menuiserie en trois parties, les grilles, le tympan rayonnant et le cadran permettent de reconnaître le fond de la première nef.
- **Verdeau**. La courbure se resserre en partie basse et les petites barres transversales dessinent une arête de poisson autour du faîte. Les lanternes à six faces pendent à des consoles latérales. Le cadran est en saillie devant le quadrillage du tympan. Les deux horloges ont des aiguilles fixes, indépendantes de l’horloge du jeu.

Le [générateur](../../tools/paris_boulevards_haut.py) conserve une seule nappe de verre par facette et les mêmes sommets aux jonctions. Les nervures principales, les flancs et les tympans sont permanents. Les tympans sont rentrés de 24 mm sous la nervure terminale pour éviter une superposition avec les jouées en zinc. Le verre participe aux collisions. La cote de 4,62 m est conservée au-dessus de l’embranchement de Jouffroy. Les arcs des Panoramas restent entièrement au-dessus du bandeau des commerces.

Pour l’ensemble des quatre parties hautes, 8 268 triangles sont permanents, 30 310 utilisent le seuil de 132 m et 4 028 celui de 58 m. La génération isolée sur les axes du relevé a produit 42 606 triangles sans dégénérescence ni doublon géométrique exact.

## Repères photographiques

Les images ont servi à observer les volumes et la disposition des détails. La géométrie est dessinée dans le générateur. Aucune photographie de cette liste n’est incluse dans les ressources du jeu.

| Passage | Sources et usage |
| --- | --- |
| Panoramas | [Jean-François Gornet, 16 mai 2013](https://commons.wikimedia.org/wiki/File:Passage_des_Panoramas,_16_May_2013.jpg), CC BY-SA 2.0, pour les pans droits, les aérateurs et les suspensions. [John75002, 20 mai 2007](https://commons.wikimedia.org/wiki/File:Enseigne_passage_panoramas_stern.jpg), CC BY-SA 3.0, et [vue d’ensemble publiée par HomeExchange](https://www.homeexchange.fr/blog/passages-paris/) pour l’enseigne et les arcs. |
| Jouffroy | [Chabe01, 27 mai 2022](https://commons.wikimedia.org/wiki/File:Horloge_Passage_Jouffroy_-_Paris_IX_%28FR75%29_-_2022-05-27_-_1.jpg), CC BY-SA 4.0, pour l’orientation du cadran. [Le Valentin](https://www.levalentin.net/fr/jouffroy/valentin-jouffroy-9) et [La Tête en l’air](https://www.la-tete-en-lair.net/passage-jouffroy9me) pour le profil, les consoles et le décor de l’hôtel. |
| Verdeau | [Clicsouris, mars 2007](https://commons.wikimedia.org/wiki/File:Paris_-_Passage_Verdeau_01.jpg), CC BY-SA 2.5. [Fabric of Paris, article du 25 octobre 2022](https://fabricofparis.com/2022/10/25/stopped-clocks.html) et [Génération Voyage](https://generationvoyage.fr/passages-couverts-secrets-paris/) pour le cadran, ses moulures, les appliques et le quadrillage. [Paris je t’aime](https://parisjetaime.com/culture/passage-verdeau-p1578) décrit la forme de la verrière. |

Les licences indiquées concernent les originaux déposés sur Wikimedia Commons. Les autres illustrations restent soumises aux droits de leurs auteurs. Les dates de prise de vue des pages commerciales ne sont pas toutes disponibles.
