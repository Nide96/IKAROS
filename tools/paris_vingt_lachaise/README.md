# Paris 20ᵉ · Père-Lachaise

En arrivant de la rue de la Roquette, suivre la pente vers l’est-nord-est (cap 62°). La grille est ouverte, ses deux battants sont repliés à l’intérieur. Après les deux piles aux sabliers ailés, la voie pavée monte entre les rangées de chapelles familiales. Le chemin axial conduit vers la chapelle de l’Est et le mausolée de Thiers. Le crématorium et ses galeries se trouvent plus au nord-est.

## Repères et interprétation

- Le [portail de Godde](https://www.appl-lachaise.net/le-pere-lachaise/les-batiments/la-porte-principale-1822/) reprend la silhouette à deux piles arrondies, les motifs en relief, les inscriptions et la frise ajourée de la [vue de face](https://commons.wikimedia.org/wiki/File:Entr%C3%A9e_principale_Cimeti%C3%A8re_P%C3%A8re_Lachaise_Paris_9.jpg). Le mur descend le long du boulevard et porte une évocation du [monument aux Parisiens morts pendant la Première Guerre mondiale](https://www.paris.fr/pages/au-pere-lachaise-le-monument-aux-parisiens-morts-pendant-la-premiere-guerre-6116). Les lignes de noms sont suggérées, sans lettres ni patronymes inventés.
- La [chapelle de l’Est](https://www.paris.fr/lieux/chapelle-du-cimetiere-de-l-est-19440) est reconnaissable à son fronton à denticules et à sa croix. À droite, le [mausolée de Thiers](https://commons.wikimedia.org/wiki/File:P%C3%A8re-Lachaise_-_Division_55_-_Thiers_01.jpg) a son propre profil avec quatre colonnes, un tympan en relief et une baie latérale. Les détails sculptés sont simplifiés.
- La [façade du crématorium](https://www.obseques-infos.com/crematoriums/75/paris/crematorium-de-pere-lachaise-040d) comporte une entrée tripartite et des assises alternées. Une coupole polychrome côtelée, deux cheminées, les galeries du columbarium et les parterres de la cour complètent l’ensemble.
- Les 88 petites chapelles et 3 734 caveaux ou stèles sont une **évocation procédurale** des [alignements de sépultures](https://www.ontheluce.com/wp-content/uploads/2024/03/pere-lachaise-autumn-colours-1440x900.jpg.webp). Ce modèle ne reproduit ni la densité réelle ni les concessions individuelles. Les voies servent de masque d’exclusion. Seule l’avenue principale et ses deux branches immédiates bénéficient du pavage ajouté. Les intérieurs sont fermés.

Les positions dérivent de la cartographie © contributeurs [OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, notamment l’[emprise 13859706](https://www.openstreetmap.org/way/13859706), l’axe 156449753 et les bâtiments 70148655, 156649519 et 24781731. Les 816 tronçons et 56 contours de bâti conservés dans le plan recoupent la parcelle et ne sont pas un inventaire de lieux. Le relevé [LiDAR HD de l’IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0, dalle LHD_FXX_0655_6863_PTS_LAMB93_IGN69, a servi à contrôler les grands profils. Le sommet du crématorium se situe vers 93,8 m dans le repère du jeu. Les choix de teintes et d’ornements restent artistiques. Aucune photographie n’est incluse dans l’archive.

## Vérifications locales

Depuis la copie de travail de la 0.68.3-dev, avec les dépendances des outils de Paris Est et les ressources de la 0.68.2-dev.

```sh
source ../env.sh
d=tools/paris_vingt_lachaise
"$py" "$d/plan.py" ../../phase3-023/furniture/paris.osm.pbf --check
"$py" "$d/build.py" --check
"$py" "$d/verify.py"
```

Le générateur repart du dernier bloc de reuilly.ikh. Pour produire une couche avant recalage, utiliser `build.py --output /chemin/lachaise.ikh`. La comparaison décodée tolère le décalage d’indices des blocs ajoutés par l’assemblage du 20ᵉ. Les remplacements 50906, 50927, 50946 et 51315 gardent leurs identifiants. Onze arbres ont été réimplantés pour dégager la chapelle et ses abords.

Le contrôle géométrique teste un volume de 4 m de large sur 3,60 m de haut à travers la porte, puis 112 m de montée à 5,6 % dans un couloir de 2 m de large sur 1,43 m de haut. Il inclut les arbres et les détails de cette couche ainsi que le terrain et le fond de faubourg. Il exclut les autres ajouts du 20ᵉ, les personnages et les véhicules en mouvement.
