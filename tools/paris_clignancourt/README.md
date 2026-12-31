# Paris 18ᵉ · Notre-Dame-de-Clignancourt

Depuis la place Jules-Joffrin, viser le portail central au cap 22°. Le porche s’ouvre sur une voûte à caissons. Les portes en bois au fond sont fermées. Pour découvrir le clocher, longer le toit de la nef vers le nord-est, passer le transept aux bras arrondis et rejoindre le chevet.

## Relevés

Les contours suivent l’[église](https://www.openstreetmap.org/way/36855293) et sa [clôture](https://www.openstreetmap.org/way/143323953) dans le plan des contributeurs d’OpenStreetMap, ODbL 1.0. Les hauteurs ont été contrôlées dans deux dalles du [LiDAR HD de l’IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0. Le repère de la simulation a son origine à 647900, 6862100 en Lambert-93 et à 26,90 m en IGN69. Le point local (4061,42 m, −3961,28 m) correspond à l’axe du portail. L’axe U suit la façade, V va vers la place.

| Repère | Altitude locale observée |
| --- | ---: |
| Sol devant les marches, médiane | 30,58 m |
| Faîtage de la nef, maximum | 50,14 m |
| Croisée du transept, maximum | 50,95 m |
| Flèche, dernier retour haut observé | 67,33 m |

La flèche est surmontée d’une croix fine ajoutée d’après les photographies. Sa hauteur est estimée. Le point le plus haut du modèle atteint environ 69 m dans le repère du jeu. Les deux ailes basses en fond de parcelle et les aménagements paysagers sont simplifiés.

## Références visuelles

- [Façade sur la place](https://commons.wikimedia.org/wiki/File:Eglise_Notre-Dame_de_Clignancourt_%40_Paris_18_%2832175774843%29.jpg) et [vue de trois quarts](https://commons.wikimedia.org/wiki/File:Paris_18e_Notre-Dame_de_Clignancourt_276.jpg). Les trois entrées, la baie à meneaux, les deux niches et le cadran du fronton constituent les repères principaux.
- [Portail à caissons](https://montmartre-hier.blogspot.com/2011/11/eglisenotre-dame-de-clignancourt.html) et [profil des bas-côtés](https://www.chantiersducardinal.fr/actualites-des-projets/sur-le-chantier-de-notre-dame-de-clignancourt.html).
- [Clocher et abat-son](https://www.montmartre-secret.com/article-eglise-notre-dame-de-clignancourt-37566930.html) et [chevet polygonal](https://petermathews.net/images/full-3947-paris-notre-dame-de-clignancourt.jpg).

Les statues, moulures, ouvertures et grilles sont des interprétations géométriques. Les cadrans sont fixes. Aucune photographie n’est intégrée.

## Reconstruction et tests

Depuis le répertoire de travail de la 0.68.4-dev, avec le Python des outils de Paris.

```sh
source ../env.sh
d=tools/paris_clignancourt
"$py" "$d/survey.py" ../../toits-paris/lidar
"$py" "$d/build.py" --check
```

Pour générer un fichier intermédiaire destiné à l’assemblage du quartier, exécuter `"$py" "$d/build.py" --base 62500 --output ../eglise/final.ikh`. L’assembleur recale les 21 nouveaux blocs. Les trois remplacements 6946, 14084 et 14116 gardent leurs identifiants. Le complément du portail, soit 77 triangles anciens dans le bloc 14085, est retiré par la couche voisine de la mairie.

Le générateur vérifie les normales, les triangles identiques et le dégagement sous le porche. Le contrôle porte sur un volume de 3,82 m de largeur, 3,96 m de hauteur et 6,81 m de profondeur jusqu’à 60 cm des portes. Il inclut tous les niveaux de détail du modèle et exclut le trafic et les autres couches. Sur les 46 802 triangles du modèle, 4 850 constituent la structure permanente.
