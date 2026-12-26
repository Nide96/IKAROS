# Port du Louvre · deux passages au ras de la Seine

Sous le **pont Royal**, longer le bord clair du quai bas côté Seine. Après la voûte, revenir d’un mètre vers la terre pour contourner la borne. Sous le **pont des Arts**, garder les cinq appuis en pierre d’un côté et la borne noire de l’autre. Les deux itinéraires fonctionnent dans les deux sens.

## Deux niveaux distincts

La surface importée montait jusqu’à 7,41 m au milieu du chemin sous le pont Royal et à 5,23 m sous le pont des Arts. Les retours de hauteur du tablier avaient été interpolés avec ceux de la berge. Le [générateur](../../tools/paris_port91.py) prolonge le niveau du quai bas entre les deux ouvertures de chaque ouvrage. Les soutènements, le pavage et la pente des accès sont découpés directement dans le terrain.

| Ouvrage | Longueur traitée, raccords compris | Intervention |
|---|---:|---|
| Pont Royal | 45,8 m | Chemin bas autour de 1,4 à 1,6 m. L’accès routier rejoint le tablier historique du jeu en pente douce. Les arches du maillage résident sont conservées. |
| Pont des Arts | 51,5 m | Chemin bas autour de 2,3 m. Les cinq nervures de la première travée rejoignent leurs appuis en reculant leur pied de 1,05 m vers le mur. Le plancher de bois et les piles restent en place. |

Quai François-Mitterrand, deux garde-corps à croisillons suivent le couronnement sur environ 34 m. Les montants et la main courante restent présents au loin. Les croisillons et les lisses basses sont affichés à proximité. Une borne d’amarrage du bloc 45321 descend de 1,46 m sur son nouvel appui, sans déplacement horizontal.

La recoupe reprend les dalles 1831, 1895 et 1963. Cette dernière conserve les bornes du calque des [quais](../v90/quais.md). Là où la bosse atteignait les triangles de rive, les arêtes descendant sous l’eau ont été subdivisées à 16 cm au-dessus de l’eau avant de déplacer le haut de berge. La génération compare les positions des sommets immergés et le contour à Y = 0. L’écart maximal mesuré par la distance de Hausdorff après conversion en flottants 32 bits est de 0,114 mm. Le seuil de rejet est de 0,2 mm.

## Contrôle CPU

Sur les 48 352 stations utilisables, avec ce seul ajout sur la base v90, la [sonde](../v88/sonde.cpp) relève 48 alertes au Port du Louvre contre 68 et une au pont Royal contre deux. Les 22 alertes levées incluent des positions où la hauteur de la voie supérieure contaminait la voie basse. Trois anciens contacts ont disparu. Aucun nouveau contact n’a été relevé.

Une alerte de dévers apparaît à X 3551,72 et Z −210,08. La différence de hauteur atteint 58,2 cm vers la Seine pour 3 mm sur l’axe. Les alertes qui subsistent incluent les arbres déjà relevés en v90, la rampe et les sondes transversales qui sortent du chemin. Au pont Royal, l’axe OSM passe trop près de la naissance de l’arche. La trajectoire vérifiée se décale de 2,23 m vers la Seine sous la voûte.

Le [test](../../tests/port91.cpp) vérifie 1 086 appuis, 2 798 balayages de coque et 13 contacts attendus sur les tabliers, appuis, garde-corps et borne. Le vol bas est contrôlé à 34 cm puis à 1,80 m sur trois trajectoires distantes de 21 cm. Le test traite la géométrie statique. Les six comparaisons géométriques avant et après sur CPU incluent les triangles résidents du pont Royal. Le même test passe sur la carte assemblée de 53 887 blocs. Le [registre final](bilan.csv) confirme les 48 alertes du Port du Louvre dont 16 contacts, contre 19 contacts en v90.

## Sources et limites

- © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Axes [54201721](https://www.openstreetmap.org/way/54201721) et [54201553](https://www.openstreetmap.org/way/54201553), contours 176396894 et 176396893, murs 629480826, 629480828, 590769125 et 590769126, grilles 1065753732 et 1066285751.
- IGN LiDAR HD, Licence Ouverte 2.0, dalles 0650 et 0651, rangée 6863. Projections locales du [relevé v90](../v90/quais.md). Profils tous les deux mètres autour des ouvrages, premier quartile des retours dans un rayon de 48 cm. Le laser aéroporté voit principalement le pont au-dessus du passage. Les niveaux sous les ouvrages sont interpolés depuis les seuils de part et d’autre. La chaussée du pont Royal rejoint le modèle existant, plus bas que le relevé IGN.
- Les photographies servent de repères visuels. [Pont Royal et pavillon de Flore](https://collections.louvre.fr/ark:/53355/cl010532483), album du Louvre 1939 à 1993. [Promenade de rive droite](https://www.lotsafunmaps.com/Paris_France/Right_Bank_of_the_Seine_River_Promenade.html), sous le pont des Arts. [Angle du quai François-Mitterrand](https://voicemap.me/tour/paris/ile-de-la-cite-where-paris-was-born/sites/start-corner-of-pont-des-arts-and-quai-francois-mitterrand), garde-corps. Dates de prise de vue des deux dernières images non établies. La forme exacte des appuis, des ferrures et des bordures est interprétée. Aucune photo n’est incorporée au jeu.

Pour générer le calque intermédiaire avant assemblage, exécuter `python3 tools/paris_port91.py --out .work/port91/port91.ikh` avec l’environnement Paris sur la base de 53 806 blocs. L’assemblage doit utiliser le nom `portlouvre.ikh` et réindexer les deux nouveaux blocs. Les reprises 4131 et 50131 conservent les deux niveaux de détail du [pont des Arts](../../tools/paris_arts.py).
