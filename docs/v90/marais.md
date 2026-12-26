# 3ᵉ · Du passage de l’Ancre au Grand Veneur

Le [relevé de départ](../v89/alertes.csv) compte **46 positions sur 15 voies**, dont 41 contacts. Une même porte pouvait produire plusieurs contacts. Les positions recensées ci-dessous sont celles de départ. Le bilan après intégration relève de la sonde commune aux quatre arrondissements.

| Voie | Positions | Diagnostic et intervention | Repères OSM |
|---|---:|---|---|
| Passage de l’Ancre | 6 | Deux entrées sous le bâti, coude ouest, cour à ciel ouvert. Reprise des jambages, du sol et des caniveaux. Cinq devantures colorées, pots et parapluies chez Pep’s. | 1095207496, 263190243, 263190244, 263190246, nœud 8523499170 |
| Passage Molière | 2 | Deux seuils décalés des nœuds OSM. Six devantures sur la rive nord, dont la Maison de la Poésie avec doubles portes et affiches. | 56228797, 56228798, 56228791, nœud 1427038398 |
| Passage Brantôme | 1 | Le tunnel était fermé aux deux bouts. Réouverture sous le bloc 14216 déjà retouché. | 955254543 |
| Rue Brantôme | 4 | Recul du pied de façade près du Maure et passage couvert au nord. Le lampadaire en sortie nord reste en place. | 189728965, 189728966 |
| Passage du Maure | 7 | L’escalier débouchait sur une pente accidentée. Seize marches entre les deux niveaux, palier en chicane, retours de façade, trois grilles ouvertes. | 331277127, 331363057, 331363058, nœuds 3383366725, 3383366727, 3383366729 |
| Rue Bernard de Clairvaux | 2 | Passage sous deux blocs. Les pieds de façade sont recalés sur le même axe et le même intrados. | 955254537 |
| Passage des Ménétriers | 3 | Deux porches séparés par un tronçon ouvert conservé, avec élargissement du débouché oriental. | 955254538, 30612852, 867533399 |
| Rue du Grenier Saint-Lazare | 1 | Le contact coïncide avec un lampadaire à proximité de x 4702,5 et z −621,3. L’obstacle reste visible et solide. | 674696303 |
| Passage des Gravilliers | 2 | Deux portes cochères et trois marches descendantes dans la cour. | 123971335, 1118177489, 123971336 |
| Ruelle de la Roche | 1 | Le passage suivant est interdit d’accès. Portail fermé en relief côté Archives nationales, sans percer le mur du contrôle. | 1231059977, 530803153, nœud 715636659 |
| Passage Meslay | 3 | Deux porches, vantaux rabattus et raccord du sol à la cour. | 1450764005, 1450764006, 1450764007 |
| Passage du Pont aux Biches | 1 | Le palier supérieur plongeait trop tôt. Palier repris, 44 marches, deux rampes latérales et un plafond sur la partie haute. | 16876674, 56347056 |
| Rue du Grand Veneur | 7 | Deux seuils couverts à orientations différentes. Pierres de taille, ferrures et bandeaux nominatifs. | 58150017, 58150000 |
| Rue de Hesse | 5 | Le même porche traversait plusieurs pans de mur. Un seul intrados, sol continu, grille rabattue. | 58149998 |
| Allée Arnaud Beltrame | 1 | Débouché de l’allée sous le bâti rétabli, avec les deux seuils et leurs raccords au sol. | 1070911140, 1217897954 |

## Ce qu’on sait et ce qu’on a interprété

Les [contributeurs d’OpenStreetMap](https://www.openstreetmap.org/copyright) fournissent les axes, couvertures, escaliers, accès et repères commerciaux sous ODbL. La [Ville de Paris](https://www.paris.fr/lieux/la-maison-de-la-poesie-1628) confirme la localisation de la Maison de la Poésie. La [description du passage du Pont aux Biches](https://www.vivrelemarais.fr/2013/11/respectons-anciennes-denominations-rues-gravees-paris/) mentionne la couverture sous un immeuble. Aucun cliché ou logo importé.

Le [LiDAR HD de l’IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0, est lu en Lambert 93 et NGF IGN69. Le relevé produit les 10ᵉ et 80ᵉ centiles de tous les retours et la médiane des seuls points de classe 2. Chaque fenêtre mesure 1 m le long du trajet sur 1,50 m de large. Les niveaux du jeu sont rapportés à la Seine à 26,90 m NGF.

Au Maure, la médiane de sol passe de 6,79 à 9,19 m, puis reste proche de 9,21 m. Au Pont aux Biches, l’instrument voit surtout le bâti et une couverture intermédiaire. Les deux extrémités, le relief précédent et le tracé de l’escalier servent à restituer la pente. Seul l’intrados de la tête d’escalier est ajouté, la silhouette complète de l’immeuble en surplomb reste à étudier.

Les contours des ouvertures suivent les murs présents dans le jeu. Les largeurs libres, hauteurs sous plafond, nombres de marches, vantaux, vitrines, décor et éclairage sont interprétés. Les boutiques sont fermées. Les grilles ouvertes représentent un état de jour sans gestion des horaires. Les marches prennent la forme de triangles du terrain, partagés par le rendu et la collision.

## Reproduction et contrôle CPU

À la racine du dépôt, avec l’environnement Python de préparation de Paris et les dalles locales IGN.

```sh
py=python3
export PYTHONPATH="tools${PYTHONPATH:+:$PYTHONPATH}"
mkdir -p .work/marais90
"$py" tools/paris_marais90_survey.py .work/paris100/lidar > .work/marais90/survey.csv
"$py" tools/paris_marais90.py --out .work/marais90/marais.ikh
```

Le fichier produit est temporaire. L’assemblage doit réindexer les ajouts de ce fichier après Sentier. Les trois calques antérieurs `maraissud.ikh`, `maraisrues.ikh` et `maraisnord.ikh` restent en place. La génération prend comme base les 53 672 blocs jusqu’à `templecour.ikh`, vérifie l’empreinte des onze blocs bâtis avant découpe et reprend onze blocs de terrain. Le lot isolé ajoute 73 blocs. Deux générations ont produit le même fichier octet pour octet.

Le [test CPU](../../tests/marais90.cpp) vérifie 576 balayages sur 32 segments dans les deux sens, 189 appuis sur les 63 marches et 17 plafonds, ainsi que l’obstacle des Archives. Les balayages sont des contrôles géométriques. Ils ne mesurent ni la fluidité de la Radeon ni le comportement des acteurs mobiles. À vérifier en vol rasant, surtout à la sortie haute du Maure et aux deux virages de l’Ancre.
