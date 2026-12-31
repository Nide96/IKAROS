# Notre-Dame-de-la-Croix de Ménilmontant

Le plan est celui de l’[emprise 70001850](https://www.openstreetmap.org/way/70001850) © contributeurs OpenStreetMap, ODbL 1.0. Les deux coordonnées du plan local sont E − 647 900 et 6 862 100 − N, en Lambert-93. La cote verticale reprend le référentiel du jeu, 26,90 m sous la cote NGF.

Le profil a été mesuré dans le nuage [LiDAR HD de l’IGN](https://geoservices.ign.fr/lidarhd), dalle 0655_6864. L’axe de la nef part de (7 124, −1 234) vers l’est-nord-est. L’entrée culmine à 39,32 m dans le jeu, la nef à 67,45 m et la croix à 110,39 m. Le plus haut retour observé sur le clocher est à 110,35 m. Les 54 marches sont réparties en quatre volées de 21, 15, 9 et 9 marches avec des paliers ajustés au profil. Ce découpage et l’ornementation sont des interprétations.

Les [dimensions générales](https://parisjetaime.com/culture/notre-dame-de-la-croix-de-menilmontant-p1819), [vues du portail et du chevet](https://structurae.net/fr/ouvrages/eglise-notre-dame-de-la-croix) et [détails de la flèche](https://monumentum.fr/monument-historique/pa75200004/paris-20e-arrondissement-eglise-notre-dame-de-la-croix) ont guidé la modélisation. Seul l’extérieur est modélisé. Aucune photographie n’est incorporée.

## Reconstruction locale

Depuis la racine de la copie de travail, utiliser l’environnement de Paris Est avec Shapely, SciPy et NumPy. Le générateur contrôle le volume antérieur du bloc 54 927 pour préserver les bâtiments voisins. Préparer les autres calques en suivant leurs guides puis assembler une seule fois les quatre couches. Le recalage est réexécutable.

```sh
source ../env.sh
"$py" -B -m paris_vingt.croix
"$py" -B -m paris_vingt.assemble
```

La tuile de terrain 54 700 est reprise sous les marches. Le générateur vérifie les jonctions de bord de tuile et mesure analytiquement les intersections projetées des 54 marches avec le terrain sur une largeur de 22,96 m. Le contrôle de la porte du Père-Lachaise est dans `porte.cpp`. Le moteur de collision de la carte assemblée est interrogé dans les deux sens, avec des essais négatifs contre les piles et des commandes GPS et Sport à 480 Hz. Les parcours de mesure vidéo ont leurs propres contrôles de collision dans `src/gpu/est_inspection.hpp`.
