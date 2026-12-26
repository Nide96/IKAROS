# Passage du Prado, Paris 10ᵉ

**Départ 55, boulevard Saint-Denis.** Entrer sous le 18-20. Les consoles ajourées conduisent jusqu’à la coupole. Virer à gauche avant l’hôtel, passer devant la laverie puis ressortir au 12 rue du Faubourg-Saint-Denis. Au retour, virer à droite sous la couronne. Le défi **Prado · L’Équerre** impose le sens boulevard vers faubourg. En vol libre les deux sens sont ouverts.

## Géométrie

Le [calque](../../tools/paris_prado93.py) conserve les étages au-dessus des deux porches. Les seuils suivent les façades du jeu, à 0,94 m de l’extrémité OSM côté boulevard et 0,29 m au-delà côté faubourg. Les deux bras mesurent 55,61 et 63,27 m entre les points de référence. L’axe de leur intersection est décalé de 28 cm par rapport au sommet OSM pour fermer à angle droit les côtés de la rotonde octogonale. L’allée mesure 3,98 m entre vitrines et la rotonde 9,60 m entre faces opposées. Ces largeurs et le dessin des ferronneries sont restitués.

| De la rue vers le coude puis le faubourg | Égout, m | Faîtage, m | Travées |
|---|---:|---:|---:|
| Après le porche du boulevard | 13,61 | 14,55 | 2 |
| Galerie haute | 15,30 | 16,40 | 8 |
| Rotonde à lanterneau | 12,84 | 15,46 | 8 pans |
| Galerie ouest | 12,84 | 13,84 | 12 |

Dans le repère du jeu, les retours LiDAR se concentrent vers 16,3 à 16,4 m sur la galerie haute et 13,8 à 13,9 m sur le bras ouest. La première couverture, moins lisible, et le sommet du lanterneau sont interprétés. Les retours bas situent le dallage vers 9,2 m sous la galerie haute, 8,95 m au coude et 8,1 m à la sortie. Le sol est interpolé entre les relevés. Ses deux filets sont inclus dans le maillage de collision. Le [masque de rue](../../tools/paris_seuils_prado93.py) retire les fausses voies automobiles sur les deux trottoirs et dans le passage.

Les **50 baies commerciales** comprennent 20 vitrines côté boulevard, 6 sous coupole et 24 côté faubourg. Elles restent fermées. Plusieurs travées peuvent appartenir à un même commerce. Le Filao, Anga, L’Île aux Cerfs et PradoWash suivent les positions OSM projetées sur les alignements. Les autres vitrines, les couleurs des enseignes, les hublots de la laverie et les marchandises sont interprétés.

## Contrôles sur CPU

Sur le calque après garesnouveau, le [test](../../tests/prado93.cpp) effectue 328 balayages de coque, 2 100 contrôles du sol, 1 208 contacts latéraux et 2 068 sondes sur la couverture. Le vol Acro aller-retour à 480 Hz depuis le départ 55 parcourt 253,24 m en 64 s, circulation active et vent coupé. Les deux contacts relevés dans le bilan v92 ont disparu. Les vues géométriques sur CPU ne mesurent ni le scintillement en mouvement ni les performances de la Radeon.

## Sources

- © [Contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. [Porche du boulevard](https://www.openstreetmap.org/way/111656075), [coude](https://www.openstreetmap.org/way/111656078), [porche du faubourg](https://www.openstreetmap.org/way/111656076), [sortie](https://www.openstreetmap.org/way/111656079). Nœuds commerciaux 5459365356, 9610321070, 2772914970 et 13147599571.
- [LiDAR HD IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0. Dalle 0652_6864, SHA-256 `389ffbc56a34b99f8bbf97d29826192de800638739313575315f882e240847ad`. Lambert 93, X = E − 647900, Z = 6862100 − N, Y = IGN69 − 26,90.
- [Paris la douce, publication de janvier 2018](https://www.parisladouce.com/2018/01/paris-passage-du-prado-heures-troubles.html) pour les consoles polychromes, [Paris Adèle](https://parisadele.com/portfolio/passage-du-prado/) pour le porche et [galerie du Prado](https://www.passage-prado.org/galerie.php) pour la couverture octogonale. Dates exactes des prises de vue non établies. Photographies consultées, droits réservés, sans copie dans le jeu.
