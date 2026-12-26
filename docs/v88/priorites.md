# Paris à hauteur de trottoir · Quatre lots de travail

[780 stations à examiner](alertes.csv) · [Galeries et défis terminés](README.md)

Le 26 décembre 2026, sur la carte locale à 53 564 blocs, j’ai retenu quatre parcours de contrôle. Le meilleur premier essai est **gare de l’Est → rue d’Alsace**. Il réunit le parvis d’un monument, une rupture de niveau importante et une correspondance piétonne. **Brady** est le candidat le plus net pour le prochain passage et son défi. Les deux objectifs peuvent avancer indépendamment du chantier des Halles.

## Un secteur par agent

| Lot | Premier parcours | Points à préserver et suite |
|---|---|---|
| 1ᵉʳ · Palais-Royal et Louvre | Place du Palais-Royal, galerie de Chartres, Valois et Beaujolais. Contrôler sous les arcades les 54 contacts de ces trois galeries, les seuils de boutique et les raccords du jardin. | Colonnes de Buren, Comédie-Française, librairie Delamain, guichets du Louvre, Saint-Eustache et Bourse de Commerce. Deuxième boucle sur le port du Louvre, le quai Aimé-Césaire et les Tuileries. |
| 2ᵉ · Bonne-Nouvelle et Sentier | Partir du Grand Rex, longer l’église Notre-Dame-de-Bonne-Nouvelle, descendre vers Sainte-Foy puis le Caire. À Sainte-Foy, 19 contacts sur le chemin OSM 25765679. Identifier marches, porches et grilles avant toute découpe. | Réexaminer les accès des galeries Montmartre et des Variétés, avec 8 et 3 contacts. Préserver Stern, le théâtre des Variétés, les marches des Panoramas et la lecture du palais Brongniart. Conserver les vols des départs 45 à 51. |
| 3ᵉ · République et Temple | Suivre le passage Vendôme côté République, puis le square du Temple et les Arts et Métiers. Vérifier les deux accès du passage, ses 7 contacts et les changements de niveau aux seuils. | Poursuivre vers l’Ancre, le Maure et la rue Brantôme. Garder les accès aux cours des Archives et la silhouette du prieuré Saint-Martin. Traiter séparément les rues du Grand-Veneur et de Hesse, sans percer les cours privées. |
| 10ᵉ · Gares et faubourgs | Gare de l’Est, rue d’Alsace et gare du Nord. Vérifier l’escalier, les paliers, le mur et les hauteurs de trottoir. Comparer les abords de Saint-Vincent-de-Paul depuis la rue Fénelon. Rue Georg-Friedrich-Haendel, 19 écarts de relief à revoir côté canal. | À Brady, 29 des 33 contacts se concentrent sur la voie 111652425. Séparer le couvert, la traversée 111652428 et le porche 111652423. Reprendre ensuite les seuils des portes Saint-Denis et Saint-Martin et les raccords du canal. |

### Distinguer une marche d’un défaut

- **Halles** · Les vues de géométrie des allées Blaise-Cendrars et Saint-John Perse montrent des trémies, des escaliers et des garde-corps. La sonde passe d’un niveau à l’autre. Conserver ces accès. Les 31 contacts sous la Canopée doivent être relus sur le bon étage, avec les [tests du Forum](../v83/README.md).
- **Berges** · Les trois axes quai Aimé-Césaire, port du Louvre et quai des Tuileries concentrent 257 dépassements de seuil de relief. Vérifier les rampes et les murs de soutènement sur des coupes transversales. Un quai haut au-dessus du port doit conserver son dénivelé.
- **Panoramas** · Les 30 stations signalées sur la nef principale relèvent du relief latéral. Aucune ne donne de contact à 1,80 m sur l’axe. À deux mètres du centre, la mesure peut déjà se trouver derrière une vitrine. Conserver le [gabarit traversable](../v86/vol.md).
- **Gare de l’Est** · Au point X 5036,18 et Z −2296,52, le terrain varie de 3,388 m sur une corde horizontale de 2 m. Le contrôle porte sur le terrain nu. Relever les volées et les paliers sur photo avant de modifier le modèle.
- **Couverture** · Les 430 stations incomplètes du 10ᵉ sont toutes à l’est de X 6141. Les 44 du 1ᵉʳ se trouvent entre X 3535 et 3683, côté Seine. Examiner les limites de la carte, l’eau et les dalles rapportées avant de conclure à un trou.

### Critères communs

1. Vérifier le sens et le niveau du chemin OSM. Distinguer entrée d’immeuble, accès privé, traversée publique et ouvrage à plusieurs niveaux. Croiser la bordure et le bâti avec les données de voirie, le LiDAR IGN et des photos de rue datées. Repérer sur les façades les commerces, librairies et théâtres identifiables.
2. Prendre une vue de toiture et deux vues de rue opposées. Raccorder le caniveau, les bordures, les abaissés piétons, les perrons et les portes. Vérifier la base des potelets, des arbres et des terrasses. Garder visibles et franchissables les accès existants.
3. Mesurer l’axe et les deux bords réels de chaque trottoir. Vérifier le contact de la coque et les trajectoires des piétons, vélos et voitures dans les deux sens. Comparer les mêmes cadrages après modification, y compris les regards en hauteur vers les tympans.
4. Un générateur et un dossier de travail distincts par lot. Partager les points de raccord des boulevards et de République. Un seul intégrateur applique les calques dans l’ordre, recalcule les indices, la lumière et le manifeste, puis compare les temps d’image sur la 780M. Préserver les commandes de vol et les travaux en parallèle sur les joysticks.

**Défi proposé après contrôle de Brady** · Entrer par le faubourg Saint-Denis et suivre la partie couverte jusqu’à la sortie vers Strasbourg. Définir les portes et les médailles après essais de la largeur libre et des contacts.

## Méthode de présélection

| Secteur | Stations exploitables | Relief | Contact | Au moins un critère | Incomplètes |
|---|---:|---:|---:|---:|---:|
| 1ᵉʳ | 13 207 | 334 | 166 | 484 | 44 |
| 2ᵉ | 8 931 | 46 | 53 | 90 | 0 |
| 3ᵉ | 9 097 | 9 | 48 | 55 | 0 |
| 10ᵉ | 17 117 | 67 | 88 | 151 | 430 |
| Total | 48 352 | 456 | 355 | 780 | 474 |

Ces comptages désignent des stations, plusieurs pouvant relever du même obstacle. Les deux critères se recouvrent sur 31 stations. Ce relevé ne certifie ni la fidélité des façades, ni la continuité d’un trottoir sans alerte.

[Relevé des axes](releve.py) et [sonde CPU](sonde.cpp) sur les voies nommées d’au moins 2 m par segment, dans les limites OSM des relations 20727, 9542, 20742 et 9528. Les ponts, tunnels, surfaces, espaces explicitement intérieurs ou privés, marches cartographiées comme telles et niveaux non nuls sont écartés. Les axes et limites proviennent de l’extrait local © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Les cotes sont celles du jeu fondé notamment sur le relief IGN, Licence Ouverte 2.0. Aucun nouveau relevé photographique de terrain n’a été réalisé pour ce tri.

La sonde compare la couche de sol centrale aux deux points à 1 m le long de la voie et à 2 m de part et d’autre. Elle retient un écart absolu longitudinal d’au moins 30 cm entre les deux extrémités, ou latéral d’au moins 45 cm par rapport au centre. Un balayage statique de la coque sur la même corde, dans les deux sens à 1,80 m au-dessus du centre, constitue le second critère. Le CSV donne les écarts en mètres et un indicateur de contact. L’eau, les escaliers, les passages à plusieurs niveaux, les arcades et le mobilier réclament un examen individuel.

Depuis la racine, avec osmium, pyproj et shapely dans l’environnement Python de préparation.

```sh
g++ -std=c++20 -O2 -Isrc docs/v88/sonde.cpp -lz -o /tmp/ikaros-sols
python3 docs/v88/releve.py "$source_osm/paris.osm.pbf" /tmp/ikaros-sols /tmp/alertes.csv
cmp /tmp/alertes.csv docs/v88/alertes.csv
```
