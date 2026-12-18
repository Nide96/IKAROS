# IKAROS 0.10.0 · Façades de Paris

[Comparer sept vues à caméra identique](comparatif.html) · [Sources et licences](../../assets/paris/NOTICE.txt) · [Relevé des façades](../../assets/paris/facades.json)

![Rue de Rivoli, entre le jardin des Tuileries et les arcades, dans le moteur du jeu](paris-rivoli.png)

## Visiter les rues

Depuis la racine du jeu, lancer une ligne au choix. Le premier nombre sélectionne la qualité élevée, le deuxième l’échelle de rendu en pourcentage et le dernier le point de départ.

| Commande | Départ |
|---|---|
| `./jouer.sh --paris 2 100 17` | Rue de Rivoli, le long des arcades face aux Tuileries |
| `./jouer.sh --paris 2 100 18` | Rue du Louvre, façades des deux côtés de la chaussée |
| `./jouer.sh --paris 2 100 19` | Rue de Rivoli, vers Châtelet |

Avant de décoller, **N** ou **L1 + droite** passe au site suivant. Pour rester dans le quartier, décoller avec **Espace** ou le stick gauche vers le haut. **Entrée** ou **Croix** ramène au pont pour la démonstration automatique. Les 16 autres départs et le circuit d’Iéna sont décrits dans le [guide de la Seine](../v09/README.md).

![Départ 17 en vue poursuite, capture du jeu en 960 × 600](paris-site17.png)

Pour retrouver le premier cadrage, choisir le site 17, passer en FPV avec **C** ou **Triangle**, puis monter d’une dizaine de mètres en GPS. **L** ou **L1 + gauche** change l’éclairage. Pour tenter une traversée sous les arcades, rester à environ deux mètres du sol, franchir une arche perpendiculairement à la rue et pivoter dans l’axe de la galerie. Les piliers et les vitrines sont solides. Ralentir aux croisements, les huit galeries ont des extrémités fermées.

![Ombres des piliers et reflets dans les vitrines d’une galerie](paris-galerie.png)

## Ce que représentent les images

Les 70 panoramas à 360° ont été pris le 8 mai 2025 par Immergis pour la Ville de Paris et diffusés sur l’instance IGN de [Panoramax](https://explore.panoramax.fr/fr/instances) sous Licence Ouverte 2.0. Les deux séquences et les crédits complets figurent dans [NOTICE.txt](../../assets/paris/NOTICE.txt).

Le relevé couvre 59 pans de mur de 58 immeubles. Les longueurs de façade cumulées atteignent 671 m face aux Tuileries et 432 m sur les autres tronçons de Rivoli et de la rue du Louvre. Cette somme compte les deux côtés de certaines rues et exclut les interruptions. Les autres quartiers de la carte de 50,27 km² utilisent le rendu généré.

Le moteur affiche 72 vues redressées des étages. Chaque vue a un identifiant de bâtiment, deux extrémités dans le plan de la ville, une position de caméra et une orientation. Le préparateur calcule, pour chaque texel, la direction vers un point du mur dans le panorama d’origine. Ce procédé conserve les vrais volets et garde-corps. La profondeur des balcons photographiés reste approximative. Des déformations, des ombres de la prise de vue ou des raccords sont visibles en vol rasant. La lumière des fenêtres est simulée.

Les 181 arches, les devantures en retrait, les corniches, les lanternes et les descentes d’eau sont des reconstructions. La géométrie des ouvertures est partagée avec les collisions. Le modèle ménage 24 passages entre des bâtiments mitoyens. La hauteur de la corniche et le rythme des piliers ont été harmonisés sur Rivoli. Les dimensions ne constituent pas un relevé architectural.

## Autres quartiers

Les 89 726 emprises retenues correspondent au carré de préparation de 8 192 m de côté, au-delà du disque de vol. Les attributs utilisables de la [BD TOPO de l’IGN](https://www.data.gouv.fr/datasets/bd-topo-r) sont les suivants.

| Attribut | Emprises renseignées | Effet dans le jeu |
|---|---:|---|
| Matériau des murs | 47 989 | Pierre, brique, enduit ou autres finitions estimées |
| Date d’apparition | 60 397 | Style et largeur des travées |
| Toiture | 47 627 | Zinc, ardoise, tuile ou toit plat |
| Étages compatibles avec la hauteur | 48 435 | Espacement vertical des fenêtres |

Le matériau du gros œuvre peut être caché par un parement. La date d’apparition ne garantit pas la date de construction. Quand une valeur manque ou semble incohérente, le jeu estime le détail à partir des dimensions et des autres informations disponibles.

La préparation a rapproché 17 552 autorisations de [terrasses et étalages](https://opendata.paris.fr/explore/assets/terrasses-autorisations/) de la façade exposée la plus proche dans une limite de 9 m. Après filtrage et dédoublonnage, 10 701 pans ont reçu une devanture et 10 506 un store. Une autorisation donne un indice sur la présence d’un commerce. Le modèle invente la forme et les couleurs du store.

## Rendu et mesures

Les textures photographiques partagent un tableau de textures OpenGL. Les trois profils utilisent des côtés de 192, 384 ou 768 pixels, des niveaux de détail et un filtrage anisotrope jusqu’à 8× selon le pilote. Le profil Élevé ajoute une carte d’ombres de 2 048 × 2 048 couvrant 192 m dans le plan du soleil. Sa grille est stabilisée et son influence s’estompe entre 54 et 84 m. Les éclairages Soleil et Heure bleue adaptent les reflets des vitrages, des chaussées et des vitrines.

**F9** affiche les FPS. Pour comparer les deux parcours avec le même éclairage, utiliser les commandes suivantes dans une session graphique.

```bash
./jouer.sh --benchmark-rivoli 2 100 1
./jouer.sh --benchmark-paris 2 100 1
```

Le premier test déplace la caméra sur 780 m le long des façades à 26 m/s. Le second reprend Iéna et la tour Eiffel. Chacun chronomètre 30 secondes de rendu à échelle fixe après préchauffage. La dernière valeur sélectionne Classique (0), Soleil (1) ou Heure bleue (2). Vérifier la ligne `Renderer` et les dimensions de rendu du rapport texte dans `runs/`. Les captures proviennent du jeu sous Mesa llvmpipe. Les vues du comparatif sont en 1 440 × 810. Le débit sur la Radeon 780M reste à mesurer.

## Contrôles et préparation

Le jeu utilise les archives locales de `assets/paris/` (environ 337 Mio). L’archive `facades.ikf` contient les 72 projections (17,5 Mio). Les identifiants de couche sont inscrits dans les trois parties de `metro.iks`. Garder ces fichiers de la même version. Le manifeste ne contient que les métadonnées nécessaires au recalage et à la vérification des sources.

```bash
sha256sum -c docs/v10/SHA256SUMS
ctest --test-dir build -R '^paris' --output-on-failure
./jouer.sh --facades-gallery 1440
```

Le test `paris_assets` décompresse les secteurs, vérifie les limites, lit les textures et contrôle que chaque projection correspond à un seul quadrilatère. Le test `paris` valide les 19 décollages, les obstacles, les passages sous les galeries et les 37 balises d’Iéna sous trois vents. La galerie dédiée parcourt aussi les profils Élevé et Équilibré. Le comparatif conserve les images du moteur 0.9.0 avec ses propres données, aux mêmes positions et angles de vue.

La régénération est facultative. Elle requiert le ciel de Perth, les dépendances décrites dans le [guide de préparation](../v09/README.md), un compilateur C++20 et libturbojpeg. Le téléchargement de données ouvertes se fait uniquement pendant cette étape. Conserver les archives installées si l’on veut pouvoir retrouver ce relevé, car les données géographiques évoluent.

```bash
.work/paris/env/bin/python -B tools/paris_fetch.py
.work/paris/env/bin/python -B tools/paris_pack.py
ctest --test-dir build -R '^paris' --output-on-failure
```

Les originaux sont mis en cache dans `.work/paris/data/pano/`. Les SHA-256 sont vérifiés avant projection par `tools/paris_fronts.py` et `tools/paris_project.cpp`. Si une nouvelle extraction IGN change un mur, le préparateur exige un nouveau calage au lieu de plaquer la photo sur le mauvais immeuble.
