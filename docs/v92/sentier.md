# Sentier, Ponceau et seuils du Marais

Pour traverser le **passage du Ponceau**, viser le cartouche de la rue Saint-Denis à une hauteur de 1,5 à 2 m au-dessus des dalles. Les deux verrières se succèdent vers le boulevard de Sébastopol. Redescendre avant chaque retour de plafond. Le vol inverse emprunte le même axe. Le passage Lemoine, plus au nord, enchaîne trois porches et plusieurs virages serrés. Les deux impasses de Montmartre et de Saint-Denis demandent de faire demi-tour dans la cour.

## Bilan des 25 stations

La [sonde](../v88/sonde.cpp) compare les dénivelés et lance une corde de 2 m à 1,80 m du sol. Sur les 25 stations des 2ᵉ et 3ᵉ [signalées précédemment](../v91/alertes.csv), douze contacts ont disparu. Les treize signaux conservés ont une cause identifiée. Aucun nouveau signal sur ces deux arrondissements avec ce calque seul.

| Voie | Avant | Après | Intervention ou diagnostic | Voies OSM |
|---|---:|---:|---|---|
| Cité Montmartre | 3 | 0 | Porche biais du 55, lettres sur pierre claire, grilles ouvertes, cour en impasse. Suppression du store rouge qui barrait le haut de la baie. | 240052021 |
| Cité Beaurepaire | 1 | 0 | Seuil, porche et caniveaux jusqu’au second coude. | 1246260454, 308250357 |
| Impasse Saint-Denis | 2 | 0 | Pavage de la cour en pente, porche, vantaux repliés et végétation. | 34857301, 1246261533, 1246261532 |
| Passage de la Trinité | 1 | 0 | Porche étroit, plaque de l’ancien hôpital au droit du nœud 12778312979 et raccord jusqu’à la sortie est. | 54989457, 54989428 |
| Cour Greneta | 1 | 0 | Seuil oriental et retour de cour. Façade partagée avec le Grand-Cerf. La partie ouest sous bâti haut reste en l’état. | 54971715, 1355016338, 1355016339 |
| Cour du Roi François | 1 | 0 | Porche d’entrée et cheminement coudé jusqu’au fond de cour. | 1408564726, 55006033 |
| Passage Lemoine | 2 | 0 | Trois porches et raccord des caniveaux dans la chicane, sans élargir le mur intérieur du coude. | 1279480209, 1279480206, 1279480207, 55015192, 1279480210 |
| Passage du Ponceau | 1 | 0 | Les deux accès, deux couvertures vitrées et 42 vitrines en retrait. | 1116140289, 25765666 |
| Passage Sainte-Foy | 4 | 4 | Marches et palier [déjà reconstruits](../v89/foy.md). Aucun contact sur les quatre cordes. | 25765679 |
| Rue Ménars | 2 | 2 | [Couronne d’arbre](../v90/sentier.md) du bloc 38601, conservée. | 4251084 |
| Passage du Maure | 5 | 5 | Deux rampes de ferronnerie ajoutées aux seize marches. Les cinq écarts transversaux au palier haut correspondent au dénivelé. | 331363058 |
| Rue du Grenier Saint-Lazare | 1 | 1 | [Lampadaire](../v90/marais.md) du bloc 48028 devant la corde, à 4702,47 et −621,39. Maintenu. | 674696303 |
| Ruelle de la Roche | 1 | 1 | Seuil en pierre et frise de bronze côté Archives nationales. Le contrôle d’accès reste fermé. | 1231059977, 530803153 |

## Relevés et interprétations

Les tracés et le mobilier proviennent de l’extrait local de [Montorgueil](../v84/README.md), © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Les emprises de porche croisent les segments couverts, les positions réelles des façades du modèle et les ruptures du profil IGN. Pour la cité Montmartre, la photo du portail et la couverture haute sur les seize derniers mètres complètent le tracé OSM.

Le [relevé longitudinal](../../tools/paris_sentier92_survey.py) exploite les dalles IGN LiDAR HD 0651_6864 et 0652_6864, Licence Ouverte 2.0. Une station par mètre sur 1,50 m de large. Altitudes du jeu en mètres, IGN69 diminué de 26,90 m. Au Ponceau, le sol de classe 2 atteint 8,36 m côté Saint-Denis et 8,41 m côté Sébastopol. La distance entre les deux façades dans la carte atteint 94,29 m. L’axe est redressé entre les seuils.

| Tronçon depuis le premier point OSM | Médiane des percentiles 80 par station | Faîtage modélisé |
|---|---:|---:|
| 21 à 34 m | 18,09 m | 18,15 m |
| 44,1 à 74,9 m | 20,10 m | 20,15 m |

Les plages basses déterminent les longueurs de couverture. Les retours LiDAR ne permettent pas d’identifier la matière du toit ni d’observer tous les sols sous les immeubles. Les deux pans vitrés, les suspensions, les travées hautes et l’alternance des façades textiles sont des interprétations. Les fonds de vitrines sont fermés, leurs enseignes génériques. La largeur intérieure nominale est de 2,70 m. Les plafonds opaques sont à 12,33 m d’altitude et les impostes cintrées descendent jusqu’à environ 3,30 m au-dessus du sol. Les grilles ouvertes servent le vol en jeu, y compris à la cité privée Montmartre. Elles ne décrivent aucun droit d’accès réel. Les rampes du Maure, la frise des Archives et les plantes sont des détails interprétés.

Repères photographiques consultés, sans intégration des images dans le jeu.

- [Portail de la cité Montmartre](https://commons.wikimedia.org/wiki/File%3APortail_Acc%C3%A8s_Cit%C3%A9_Montmartre_-_Paris_II_%28FR75%29_-_2022-01-16_-_1.jpg), Chabe01, 16 janvier 2022, CC BY-SA 4.0. Inscription et ferronnerie du portail fermé.
- [Passage Lemoine](https://commons.wikimedia.org/wiki/Category%3APassage_Lemoine_%28Paris%29), vues de Chabe01 du 12 juin 2021, licences indiquées sur les fiches. [Description des cours et porches](https://paris-promeneurs.com/le-passage-lemoine/).
- [Plaquette de la Ville de Paris, page 28](https://passagesetgaleries.fr/wp-content/uploads/2017/02/Passages-couverts-plaquette-ville-de-Paris.pdf#page=16) et [notice du Ponceau](https://passagesetgaleries.fr/passage-du-ponceau/). Cartouche à volutes, inscription sur trois lignes et imposte rayonnante. État photographique non daté, consulté le 26 décembre 2026.

## Reproduction et contrôle CPU

Le [générateur](../../tools/paris_sentier92.py) reprend la base à 53 887 blocs après Follereau. Les empreintes des onze blocs bâtis et des six blocs de stores sont contrôlées avant découpe. Les onze tuiles de sol sont recoupées ensemble à partir de la révision active, sur environ 520 m d’axes. Le calque comporte 28 reprises et 43 ajouts. Les indices ajoutés sont réaffectés lors de l’assemblage avec les autres secteurs.

Le [masque routier](../../tools/paris_seuils_sentier92.py) retire les fausses chaussées de sept axes et rejoint les neuf débouchés sur rue. Pour le seul Sentier, 2 019 pixels ont changé dans six tuiles. Le même script traite deux tuiles supplémentaires près du Palais-Royal. Cour Greneta, le masque était déjà piéton. Le chemin piéton ouest du Ponceau est annoté en enrobé dans OSM. Au débouché, la texture unifie le trottoir pour éviter une fausse branche de chaussée. Le béton indiqué sous la galerie est interprété en dalles claires. Les stores de la Trinité, Greneta, Saint-Denis et du Ponceau sont raccourcis sur le même biais pour la toile et pour le lambrequin.

```sh
mkdir -p .work/sentier92
python3 tools/paris_sentier92_survey.py .work/paris100/lidar > .work/sentier92/ign.csv
python3 tools/paris_sentier92.py --out .work/sentier92/sentier92.ikh
python3 tools/paris_seuils_sentier92.py assets/paris/streets.iks --out .work/sentier92/streets.iks
```

Le [test de collision](../../tests/sentier92.cpp) exerce 558 balayages à trois hauteurs et trois déports dans les deux sens, puis 3 357 points d’appui. Il contrôle aussi les plafonds, les vitrines, le volume libre sous les verrières et le portail des Archives. Le [test du masque](../../tests/test_paris_sentier92.py) suit les axes par pas de 25 cm au maximum et vérifie que la chaussée reste présente côté rue. Tests réussis sur CPU avec le calque isolé, ainsi que les 576 balayages et 189 appuis de `marais90`. Les vues Embree ont servi à corriger les stores et le raccord des caniveaux. Ces contrôles ne mesurent ni la fluidité sur Radeon ni le scintillement en mouvement.
