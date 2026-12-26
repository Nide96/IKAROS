# Passage des Jacobins, Paris 1ᵉʳ

La traversée du marché Saint-Honoré relie les deux côtés de la place. Au sud comme au nord, la chaussée s’arrête devant le parvis. Les deux rangées de colonnes encadrent une allée rectiligne qui passe sous les passerelles. Le drone peut la suivre dans les deux sens.

## Entre les deux façades

Les [accès sud](https://www.openstreetmap.org/way/25966713) et [nord](https://www.openstreetmap.org/way/749228630) encadrent un [cheminement couvert](https://www.openstreetmap.org/way/749228629) de 91,79 m. La valeur de couche −1 figurant dans OpenStreetMap exprime la superposition avec le bâtiment. Les retours au sol aux deux entrées sont autour de 8 m dans le repère du jeu. La photographie intérieure montre une traversée au niveau des parvis. Nous conservons ce niveau et les deux ailes du bâtiment.

La [géométrie](../../tools/paris_jacobins93.py) rapproche les seuils du nu des façades existantes, 64 cm avant le point sud et 54 cm après le point nord. La largeur de 9,30 m entre façades intérieures est une estimation à partir du profil de toiture et des vues de l’atrium. Le LiDAR situe la crête à 33,3 m, les deux extrémités autour de 32,3 m. Les retours sous la verrière forment deux groupes à environ 28 et 64 m de l’entrée sud, autour de 14 et 24,5 m de hauteur dans le repère de la carte. La largeur des passerelles, leurs garde-corps, la répartition des 34 colonnes, les menuiseries et les tons du verre sont interprétés.

Le [masque des trottoirs](../../tools/paris_seuils_jacobins93.py) retire la fausse chaussée dessinée au milieu de l’atrium. Les deux filets latéraux sont découpés dans les trois blocs de terrain concernés. La hauteur du dallage visible et les contacts reprennent ces mêmes triangles. La galerie est accessible, ses bureaux restent fermés.

## Contrôles sur CPU

Le [test](../../tests/jacobins93.cpp) vérifie 40 traversées de coque, dans les deux sens à cinq décalages et quatre hauteurs. Il contrôle 2 830 appuis au sol, 2 575 points de verrière, les passerelles, les impostes et les murs latéraux. Ces balayages statiques ne mesurent pas la fluidité sur GPU.

## Références

- Tracés © [Contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, extrait local parisien.
- [LiDAR HD IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0, dalles 0650_6864 et 0651_6864. Coordonnées Lambert 93, X = E − 647900, Z = 6862100 − N, Y = IGN69 − 26,90.
- [Intérieur du passage, Chabe01, 14 juin 2021](https://commons.wikimedia.org/wiki/File%3APassage_Jacobins_-_Paris_I_%28FR75%29_-_2021-06-14_-_1.jpg), CC BY-SA 4.0. [Vue depuis la rue Danielle-Casanova](https://www.parisinsolite.net/2015/07/rue-danielle-casanova-1er.html), publication de juillet 2015, et [détail de façade sur Structurae](https://structurae.net/fr/ouvrages/passage-des-jacobins), droits réservés. Consultées comme références, sans redistribution des images.
