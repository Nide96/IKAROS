# Place Gambetta et rue Malte-Brun

La couche locale `gambetta.ikh` remplace la mairie du 20ᵉ et le Théâtre national de la Colline. Elle installe une fontaine sur le terre-plein circulaire. Les deux bâtiments d’origine sont identifiés par leurs composantes connexes dans les blocs de bâti 50 964 et 50 944. Le générateur retire 1 492 et 628 triangles respectivement et conserve les autres composantes, y compris les immeubles mitoyens.

## Repères

- **Mairie**. Le milieu du front principal se situe à (8 009, −851,85) dans le plan XZ du jeu. La façade regarde vers la fontaine. Trois grandes portes cintrées, des grilles rouges, les baies de la salle des fêtes, les devises et le drapeau se lisent depuis le rond-point. Quatre piliers soutiennent le campanile ajouré. La cloche est visible sous la coupole. Les deux cours intérieures et la toiture du corps central sont dessinées pour le survol.
- **Fontaine**. Le centre du bassin se situe à (7 972, −831,42). Les douze bras métalliques supportent les facettes bleu-vert. Les douze jets secondaires et la gerbe centrale utilisent le matériau de projection du moteur. Les impacts des petits jets déterminent les zones d’ondulation de la surface. Le soubassement compense le relief déjà présent sous l’ouvrage.
- **Théâtre**. La façade en retrait sur la rue Malte-Brun se situe à (7 905,65, −797,955). Elle comporte un mur-rideau, des poteaux métalliques, une marquise, huit portes, des enseignes et six affiches graphiques originales. Le toit suit les principaux niveaux des retours laser.

Les deux édifices sont des modèles extérieurs. L’horloge est fixe. Le texte du couronnement est abrégé. Les décors, les formes de verrerie et le nombre de bras et de jets sont des interprétations. La couleur et les reflets des panneaux de la fontaine et des baies du théâtre simulent du verre sur des surfaces opaques.

## Relevés et vues de référence

Le repère Lambert-93 du jeu est (647 900, 6 862 100), avec Z positif vers le sud. Les altitudes sont en IGN69 moins 26,9 m. Les profils viennent du [LiDAR HD de l’IGN](https://geoservices.ign.fr/lidarhd), dalle `LHD_FXX_0655_6863_PTS_LAMB93_IGN69.copc.laz`, sous Licence Ouverte 2.0. Sur l’axe du portail, les hauteurs locales mesurées passent d’environ 77,5 m à la corniche à 83,5 m sur le grand comble et 90,1 m au sommet du campanile. La pointe sommitale est interprétée. Les positions du [bassin](https://www.openstreetmap.org/way/670947120), du [théâtre](https://www.openstreetmap.org/way/70151082) et de la [rue Malte-Brun](https://www.openstreetmap.org/way/34932381) reposent sur les données © contributeurs OpenStreetMap sous ODbL 1.0, comparées au bâti et au sol déjà livrés.

Les photographies ont servi de références visuelles. Aucune photographie n’est incorporée à la couche.

- [Vue de face de la mairie et de la fontaine, Ville de Paris](https://www.paris.fr/pages/a-la-mairie-du-20e-un-repere-urbain-au-centre-du-nouvel-arrondissement-32097)
- [Couronnement, pilastres et horloge, mairie du 20ᵉ](https://mairie20.paris.fr/pages/decembre-dans-le-20e-32365)
- [Fontaine en eau et détails des panneaux, galerie des visiteurs](https://www.tripadvisor.com/Attraction_Review-g187147-d15136847-Reviews-Fontaine_de_la_Place_Gambetta-Paris_Ile_de_France.html)
- [Entrée du théâtre de jour](https://www.colline.fr/publics/accessibilite) et [façade éclairée](https://www.colline.fr/les-ateliers-pour-tous/journee-pedagogique-avec-les-ecoles-dart-dramatique), La Colline

## Vérification

Depuis la racine des sources de l’application, avec NumPy, SciPy et Shapely 2.1 ou ultérieur, utiliser la commande suivante pour comparer tous les enregistrements à l’archive intégrée.

```sh
PYTHONPATH=tools python3 -B tools/paris_vingt_gambetta/build.py --check
```

Sans `--check`, le générateur écrit la couche intermédiaire sur les 59 703 blocs de la base terminée par `reuilly.ikh`. La phase d’assemblage doit ensuite recaler les 16 blocs ajoutés dans l’ordre du moteur. Les deux identifiants des blocs remplacés restent fixes. La vérification accepte ce décalage et compare les données décompressées. Les contrôles portent aussi sur les triangles dégénérés, les doublons exacts après conversion en float32 et la séparation des jets transparents.

| Modèle | Silhouette | Détails intermédiaires | Détails à 132 m | Total |
| --- | ---: | ---: | ---: | ---: |
| Mairie | 2 658 | 9 660 | 8 596 | 20 914 |
| Fontaine | 2 184 | 2 826 | 0 | 5 010 |
| Théâtre | 404 | 1 324 | 1 952 | 3 680 |
| Ensemble | 5 246 | 13 810 | 10 548 | 29 604 |


Les totaux ci-dessus concernent les trois monuments. Le mobilier complémentaire ajoute 1 880 triangles, six candélabres et six traversées. Les passages utilisent les positions OSM 7078599838, 11233310606, 9970049493, 7078599842, 7078599837 et 9970049491. Chaque bande suit la pente du maillage du jeu. Les candélabres sont interprétés et leurs six foyers sont limités à ce secteur. Le bassin utilise une gerbe centrale et des jets courbes, avec une transparence renforcée à distance de vol.
