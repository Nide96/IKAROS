# Le début de la rue Montmartre

Depuis la pointe Saint-Eustache, longer l’angle du Florida et garder l’église à gauche. Les premières vitrines à droite exposent les sacs de Jack Gomme puis le matériel de pâtisserie de Déco Relief. La rangée se poursuit vers l’impasse Saint-Eustache et la rue du Jour.

## Implantation

Les [coordonnées du générateur](../../tools/paris_montmartre_sud.py) proviennent des murs chargés sur la carte à 53 277 blocs. La [sonde](../../tools/montorgueil_probe.cpp) recherche les parements continus de part et d’autre des voies [159099439](https://www.openstreetmap.org/way/159099439) et [1317151311](https://www.openstreetmap.org/way/1317151311). Le Florida suit trois plans du bloc 14139. Les seuils, les pieds des tables et les chaises suivent le sol des dalles à cet endroit. Les huit triangles enlevés aux stores dans les blocs 9511 et 11674 sont vérifiés par empreinte avant remplacement. Les autres accessoires de ces blocs restent intacts.

Le jeu ajoute **dix commerces sur douze pans de mur**. Les trois menuiseries du Florida, sa plaque de rue, les deux pans de store crème reliés à l’angle et le store latéral permettent de repérer la bifurcation. Quatre petites tables avec des chaises et des tasses bordent la terrasse. L’accès central aux portes fermées reste libre. Les neuf autres vitrines sont sur les murs disponibles. L’écart par rapport aux points des boutiques tient compte des angles, du mur continu réellement modélisé et des étals précédents. Le secteur de l’église conserve ses murs et les cheminements de la version précédente.

| Repère | Éléments interprétés | Références |
| --- | --- | --- |
| [Florida](https://florida-leshalles.fr/) | Bandeau sombre, stores et chaises rouges | [Vue d’angle](https://www.sortiraparis.com/album-photo/92555-restaurant-florida-les-halles) |
| [Jack Gomme](https://jackgomme.com/pages/nos-boutiques) et [Nat & Nin](https://www.nat-nin.com/pages/les-boutiques) | Sacs en volume sur trois étagères | [Intérieur rue Montmartre](https://www.nat-nin.com/pages/boutique-montmartre) |
| [Déco Relief](https://www.deco-relief.fr/fr/content/12-boutique-patisserie-confiserie-moule) | Moules, boîtes, enseigne orange sur fond brun | [Photographie de la devanture](https://www.debuencomer.com/paris/decorelief.php) |
| [Jacadi](https://www.jacadi.fr/store/1811) et [Des Petits Hauts](https://despetitshauts.com/pages/store-locator) | Portants, vêtements et menuiseries bleues ou claires | [Jacadi à Paris](https://paris.opendi.fr/856577.html) et [vitrines de l’enseigne](https://despetitshauts.com/blogs/infos/a-travers-nos-vitrines) |
| [Les Beaux Quartiers](https://www.openstreetmap.org/node/7995599787) et [Vogue Optique](https://www.openstreetmap.org/node/10005223529) | Images encadrées et montures côté impair | [Agence](https://www.leboncoin.fr/boutique/4222466) et [opticien](https://eyewear-clarisvirot.com/pages/nos-boutiques) |
| [Presto Fresco](https://prestofresco.fr/contact/) | Peinture jaune, bandeau bleu et cartes des plats | [Photographie de 2019](https://www.peufef.fr/2019/12/10/mes-bonnes-adresses-presto-fresco/) |
| [Mokuba](https://mokuba.fr/) | Devanture crème, bandeau sombre, rubans et bobines | [Photographie](https://static.where-e.com/France/Mokuba-France_111b92046a497880b4d15d21feb243b5.jpg) |

Les coordonnées des enseignes reprennent les nœuds du même extrait que [Montorgueil](../v84/README.md), © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Les photographies consultées restent la propriété de leurs auteurs, sans redistribution. Les dates de prise de vue sont souvent absentes. Les lettres, l’aménagement des vitrines, les couleurs et les proportions sont des interprétations. La liste décrit les lieux représentés dans le jeu, sans garantie d’exhaustivité ni d’ouverture actuelle.

## Contrôle CPU

Le [test](../../tests/montmartre_sud.cpp) contrôle les deux sens sur sept segments, trois hauteurs et trois lignes à 70 cm d’écart. Il passe ensuite devant chaque vitrine et au-dessous des stores de la terrasse. Le total est de 178 balayages avec le gabarit du drone. Les 120 sondages vers les façades doivent rencontrer la nouvelle menuiserie ou sa vitre avant le mur d’origine. Deux montées supplémentaires vérifient le contact avec la toile.

Les emprises des vitrines ont aussi été comparées aux [235 implantations](../../tools/paris_sentier_etals.json), aux [86 plaques](../../tools/paris_sentier_plaques.json) et aux 79 circuits de la [carte précédente](../v84/README.md). La réserve autour de chaque segment piéton inclut le rayon de retournement augmenté de 55 cm. Les emprises restent distantes d’au moins 82 cm de ces réserves et de 35 cm des devantures et plaques de ce calque. Ce contrôle en plan s’ajoute à celui des poses et des sacs en mouvement.
