# Le 18ᵉ autour de la rue du Poteau

En quittant la place Jules-Joffrin vers le nord-ouest, le café du Poteau donne le départ du marché. Le store rayé rouge et anthracite surplombe la terrasse. Plus loin, les étals de la rue Duhesme prolongent la séquence jusqu'à la limite de vol. À l'opposé, sur les pentes de la Butte, les vitrines du Café Victor et de Francis Labutte gardent leurs linteaux horizontaux grâce aux soubassements et aux marches.

## Périmètre et détail

Les centres des façades retenues se trouvent entre les abscisses 2 810 et 5 110 et les ordonnées −4 040 et −3 415 du plan XZ. Le contour suit les arrondis de la zone de vol. L'église, la mairie et la place sont traitées à part. Les ornements et les extrémités de certains murs débordent de quelques mètres. Ce calque couvre une partie des rues du 18ᵉ.

- 375 points de commerce distincts sur 29 rues, 134 stores, 9 lambrequins avec lettrage et ampoules, 35 terrasses, 67 tables et 20 étals.
- 731 pans de façades, 133 balcons et 350 souches de cheminées. Les ferronneries fines apparaissent à courte distance.
- 114 plaques de rue, 107 stationnements vélo, 25 corbeilles, 8 boîtes aux lettres et 3 bancs. Les 963 bandes de 239 traversées piétonnes suivent les triangles du revêtement.
- 455 lampadaires équipés d'un foyer à 4,24 m de haut. Onze reprennent un point cartographié. Les autres complètent les tronçons sombres en tenant compte des arbres, de la chaussée et du mobilier.

Les positions et les activités viennent de l'extrait local. Les couleurs, les produits, le lettrage, les noms génériques et la disposition des tables sont des interprétations. La sélection des enseignes reflète la date de l'extrait.

## Sources

Les archives du jeu reprennent les données © IGN, Licence Ouverte 2.0 et © Ville de Paris, ODbL 1.0. Pour les rues et les commerces, l'extrait © [contributeurs d'OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, a pour SHA-256 `aaae1985604d779a10a1df4229d91ee39643dfaaad2c6b8750d950abbb9af920`. Voir les [crédits du projet](../../CREDITS.md).

Les photographies de référence ont servi à étudier les étals, les terrasses et le profil des rues. Le jeu ne contient aucune de ces images.

- [Marché du Poteau, Montmartre Addict](https://www.montmartre-addict.com/breve/a-vendre-marche-du-poteau/) et [terrasse de café, Privateaser](https://www.privateaser.com/lieu/41049-Le-cafe-des-potos)
- [Rue du Mont-Cenis, Communes.com](https://www.communes.com/images/orig/ile-de-france/paris/paris-18e-arrondissement_75018/paris-18e-arrondissement_373642.jpg) et [rue Caulaincourt](https://i.pinimg.com/originals/68/31/17/683117eaa7d9e7cf467d2197ad06fc55.jpg)
- [Rue du Poteau, musée Carnavalet](https://www.parismuseescollections.paris.fr/fr/musee-carnavalet/oeuvres/immeuble-53-55-rue-du-poteau-18eme-arrondissement-paris) et [rue Ordener, cartes postales anciennes](https://www.cparama.com/forum/viewtopic.php?p=46949)

## Reproduction sur CPU

Depuis la copie de travail de la phase 20, dans `app`, utiliser l'environnement des calques du 11ᵉ et du 12ᵉ.

```sh
source ../env.sh
code=tools/paris_poteau
out=../axes/repro
mkdir -p "$out"
"$py" -B "$code/sector.py" "$out" ../../phase3-023/furniture/paris.osm.pbf
"$py" -B "$code/streets.py" "$out" --out "$out/poteau.ikh"
"$py" -B "$code/lamps.py" "$out/items.csv"
"$py" -B "$code/check.py" "$out/poteau.ikh" "$out"
"$py" -B "$code/check.py" assets/paris/poteau.ikh "$out"
cmp "$out/poteau_lamps.inc" src/gpu/poteau_lamps.inc
PYTHON="$py" bash "$code/check_walks.sh" "$out"
```

Le générateur lit les calques jusqu'à `menilmontant.ikh` inclus. Le premier bloc provisoire est 63 000. Le montage final le renumérote. Le contrôle vérifie les normales, la surface des triangles et l'absence de doublons dans le calque. Il compare ensuite l'empreinte des 587 764 triangles des 725 blocs, indépendamment de la numérotation.

## Passants

Les 195 passants empruntent 35 circuits. Sept profils latéraux sont relevés à intervalles longitudinaux de 10 cm. Les 69 426 sondages vérifient un dégagement minimal de 0,609 m par rapport à la chaussée et de 0,688 m face au mobilier ajouté. Les hauteurs des trottoirs sont codées en millimètres signés sur 16 bits par rapport au plan local de 46 m.

Le test de mouvement s'appuie sur le moteur et la carte assemblée. Il contrôle les poses, les appuis, les distances entre les corps, les sacs et les réactions au drone. Il refait ensuite le sondage et compare le résultat à `src/poteau_walks.inc`.
