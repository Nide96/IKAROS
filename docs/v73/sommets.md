# Paris · Sept silhouettes de proximité

Sur les 200 secteurs du [catalogue](../../tools/paris-200.csv), un contrôle en plongée a fait ressortir un cas particulièrement visible sur la Seine. Un petit immeuble avec fenêtres occupait l'emplacement de la statue de la Liberté. Aux Invalides, les deux flèches de Sainte-Clotilde s'arrêtaient au niveau de la corniche. La forme du toit courant avait aussi remplacé une partie du clocher de Saint-Pierre de Chaillot.

## Mesures et références

Les nuages [LiDAR HD de l'IGN](https://geoservices.ign.fr/lidarhd) sont exprimés en Lambert-93, avec des altitudes NGF. Dans IKAROS, X = E − 647 900, Z = 6 862 100 − N et Y = altitude − 26,90 m. Les noms des dalles prennent la forme `LHD_FXX_0647_6862_PTS_LAMB93_IGN69.copc.laz`. Les [empreintes des six dalles et de celle de Montmartre](points-ign.sha256) identifient les sources. Leur licence est indiquée dans la [notice de Paris](../../assets/paris/NOTICE.txt).

La première passe compare la surface supérieure des triangles du jeu aux retours classés « bâtiment », par cases de 50 cm. Pour les sept sites ci-dessous, une seconde passe conserve toutes les classes. Par exemple, la pointe de la torche de l'île aux Cygnes est rangée en classe 1, absente de la première passe. Les centres des profils sont mesurés dans les tranches supérieures du nuage. L'orientation des sections carrées vient de leur rectangle englobant. Les positions et cotes sont arrondies pour la modélisation.

| Secteur et référence visuelle | Dalle | Centre X, Z en m | Sommet observé Y en m | Intervention |
|---|---|---|---|---|
| 142 · [Flamme de la Liberté](https://www.bookadayin.com/blog/best-american-monuments-paris) | 0648_6863 | 811,08 / −810,61 | 10,87 | Socle sombre et flamme à trois pointes sur l'îlot |
| 146 · [Saint-Alexandre-Nevsky](https://parismamanetmoi.com/2011/12/07/cathedrale-orthodoxe-saint-alexandre-nevsky-de-paris/) | 0648_6865 | 906,21 / −2 302,12 | 63,28 | Toits pyramidaux conservés, bulbes et croix au sommet |
| 149 · [Statue de la Liberté](https://www.merveilles-du-monde.com/Statue-de-la-Liberte/Copie-de-la-statue-de-la-Liberte-de-Paris.php) | 0647_6862 | −756,70 / 749,58 | 22,63 | Suppression du bloc à fenêtres, piédestal, drapé, tablette, couronne et torche |
| 167 · [Sainte-Clotilde](https://www.sainte-clotilde.com/patrimoine/) | 0650_6863 | 2 165,22 / −180,49 | 71,93 et 73,13 | Flèches distinctes, pinacles, trois portails en ogive et rosace, nef conservée |
| 177 · [Grande Mosquée](https://www.timeout.fr/paris/sites-et-monuments/la-grande-mosquee-de-paris) | 0652_6861 | 4 736,10 / 1 660,70 | 51,73 | Remplacement de deux demi-volumes par un minaret à décor géométrique et lanternon |
| 182 · [Saint-Pierre de Chaillot](https://eglise-chaillot.com/visiter-leglise/decoration-saint-pierre-de-chaillot/) | 0648_6864 | 666,98 / −1 190,40 | 81,19 | Clocher à retraits successifs, passage du carré à l'octogone et trois entrées cintrées |
| 197 · [Sainte-Trinité](https://www.wilmotte.com/wp-content/uploads/2023/02/dossier-de-presse-l-inauguration-cscor-paris-19-octobre-2016.pdf#page=5) | 0648_6863 | 819,21 / −554,43 | 39,17 | Pierre claire, ouvertures étroites, tambour central et quatre bulbes latéraux avec croix |

Y désigne une altitude dans le jeu. La hauteur du bâtiment au-dessus du parvis s'obtient en retranchant l'altitude locale du sol. Le point culminant n'est pas forcément échantillonné sur chaque flèche fine. Les deux sommets de Sainte-Clotilde partagent la cote modélisée de 73,12 m. Les quatre bulbes secondaires du quai Branly partagent une cote de 32,10 m. Les profils et les matières sont interprétés. Les relevés utilisés pour construire ces formes servent aussi au contrôle. Une évaluation indépendante de la précision demanderait d'autres données. Les photos ne sont ni appliquées sur les maillages ni redistribuées.

Les [élévations de rue](../../tools/paris_portails.py) suivent les coupes du nuage à différentes hauteurs. Le détail des encadrements vient de la [vue de face de Sainte-Clotilde](https://commons.wikimedia.org/wiki/File%3AP1020460_Paris_VII_Basilique_Sainte-Clotilde_fa%C3%A7ade_rwk.JPG), du [porche de Chaillot](https://www.travelgumbo.com/saint-pierre-de-chaillot-church-paris/) et du [dossier du maître d’œuvre du quai Branly](https://www.wilmotte.com/wp-content/uploads/2023/02/dossier-de-presse-l-inauguration-cscor-paris-19-octobre-2016.pdf). Le tympan de Chaillot est évoqué par des volumes en relief. Les sculptures individuelles et les intérieurs ne sont pas modélisés.

## Reproduction du complément

Depuis la racine du projet, avec Python, NumPy, Shapely 2 et un compilateur C++ pour les ombres des sculptures, produire un fichier dans un dossier neuf. Les autres quartiers de la carte doivent être présents.

```sh
sortie=$(mktemp -d .work/reliefs-XXXXXX)
python3 tools/paris_sommets.py "$sortie/sommets.ikh"
cmp "$sortie/sommets.ikh" assets/paris/sommets.ikh
PYTHONPATH=tests python3 -m unittest test_paris_sommets
```

Le [constructeur](../../tools/paris_sommets.py) vérifie les secteurs sources avant de les modifier dans la nouvelle archive. Le lecteur applique `sommets.ikh` après `toits.ikh`. Sept secteurs sont repris, vingt-sept sont ajoutés, y compris les [devantures de la butte](butte.md). Les gros volumes restent dans la couche des bâtiments. Les éléments fins sont chargés à courte distance. La collision utilise les mêmes triangles. La [génération du panorama](../../tools/paris_toits/README.md#panorama-parisien-de-la-023) simplifie séparément les silhouettes hautes pour éviter de les regrouper dans une même tuile à travers Paris. Les détails bas, comme la Flamme près de l'Alma, restent réservés au survol de proximité.
