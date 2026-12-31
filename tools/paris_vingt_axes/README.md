# Le 20ᵉ à hauteur de vitrine

La pente est déterminante à Ménilmontant. Le générateur recale les menuiseries sur les murs du jeu et prend appui aux deux extrémités de chaque enseigne. Sur le trottoir de La Laverie, deux marches rattrapent le dénivelé. Pour découvrir le quartier, on peut partir du café Aux Folies et descendre la rue Dénoyez. Plus à l'est, la rue Boyer passe devant La Bellevilloise.

## Quartier et choix artistiques

Le périmètre suit l'intersection entre le 20ᵉ et le secteur est de la carte de 60 km². La règle de sélection réserve les centres des murs voisins du Père-Lachaise, de Notre-Dame-de-la-Croix et de la place Gambetta aux calques de ces sites. Les limites de la zone de vol restent inchangées.

- 574 devantures sur 50 rues, 167 stores, 41 terrasses et 75 tables. Les commerces s'appuient sur 574 identifiants de points distincts. La Bellevilloise reprend le repère d'information de l'établissement. Les vitrines, produits, couleurs, lettrages et noms génériques sont interprétés.
- 1 630 sections de façades aux étages, 946 balcons et 600 souches de cheminées. Les ferronneries les plus fines se limitent à la proximité du drone.
- 165 plaques, 86 emplacements pour vélos, 65 bancs, 59 lampadaires, 53 corbeilles, 9 boîtes aux lettres et 1 276 bandes peintes sur 320 passages. Chaque bande épouse les triangles du revêtement.
- 49 compositions peintes originales sur 259,5 m de murs cumulés de part et d'autre de la rue Dénoyez. Les oiseaux, chats, fleurs, soleils, silhouettes des toits et lettrages évoquent les couches successives de peinture. Pour limiter le scintillement, les aplats de couleur sont découpés avant triangulation.

## Références

Les façades, terrains et masques de rues réemploient les archives du jeu incluant les relevés © IGN, Licence Ouverte 2.0 et © Ville de Paris, ODbL 1.0. Les positions des boutiques, les rues et les objets de voirie proviennent de l'extrait local © [contributeurs d'OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, SHA-256 `aaae1985604d779a10a1df4229d91ee39643dfaaad2c6b8750d950abbb9af920`. Les fichiers WKT simplifient en Lambert-93 local la [relation 9529](https://www.openstreetmap.org/relation/9529) et le [chemin 13859706](https://www.openstreetmap.org/way/13859706). Voir les [crédits du projet](../../CREDITS.md).

Les photographies de référence ont servi à étudier les couleurs, les volumes et l'ambiance des rues. Aucune image ni fresque existante n'a été reproduite dans le jeu.

- [Rue Dénoyez, Wonder Brunette](https://wonderbrunette.com/2016/07/19/paris-street-art-focus-sur-la-rue-denoyez/) et [Aux Folies, Ryo](https://ryo.co/fr/articles/france/paris/quartier-belleville-paris/)
- [Rue des Pyrénées, Fredélion](https://paris-20-gambetta.fredelion.com/fr/blog/rue-des-pyrenees-75020-paris)
- [La Laverie, On the Grid](https://onthegrid.city/paris/menilmontant/cafe-la-laverie) et [Balthazar, Privateaser](https://www.privateaser.com/lieu/56213-micro-brasserie-balthazar)
- [La Bellevilloise, Schlouk Map](https://www.schlouk-map.com/en/places/la-bellevilloise)

## Reproduction sur CPU

Depuis la copie de travail de la phase 19, sous `app`, utiliser le même environnement que pour le 12ᵉ. Le découpage des fresques requiert Shapely 2.2 et GEOS avec triangulation contrainte.

```sh
source ../env.sh
code=tools/paris_vingt_axes
out=../axes/repro
mkdir -p "$out"
"$py" -B "$code/sector.py" "$out" ../../phase3-023/furniture/paris.osm.pbf
"$py" -B "$code/streets.py" "$out" --out "$out/menilmontant.ikh"
"$py" -B "$code/check.py" "$out/menilmontant.ikh" "$out"
"$py" -B "$code/check.py" assets/paris/menilmontant.ikh "$out"
```

La version intermédiaire utilise la pile jusqu'à `reuilly.ikh` et commence au bloc 59 703. Le montage des monuments décale ce numéro. Le contrôle accepte le décalage et vérifie l'empreinte du contenu des 1 334 blocs. Il contrôle la géométrie des 1 095 166 triangles, leurs normales, les doublons, les identifiants des commerces et les compteurs d'objets.

## Éclairage et passants

Les 59 foyers lumineux se trouvent 4,24 m au-dessus des ancrages des mâts. La commande de génération des lampadaires réécrit `src/gpu/vingt_lamps.inc`. Le test de marche utilise la carte assemblée et refait le relevé de terrain dans un dossier temporaire, puis compare le résultat à `src/vingt_walks.inc`.

```sh
"$py" -B "$code/lamps.py" "$out/items.csv"
PYTHON="$py" bash "$code/check_walks.sh" "$out"
```

Les 209 passants empruntent 30 circuits de trottoir. Les profils latéraux utilisent sept lignes de sondages espacées selon la largeur des demi-tours et relevées tous les 10 cm le long du trajet. Les 77 000 échantillons donnent au minimum 0,586 m de marge à la chaussée et 0,680 m face au mobilier du nouveau calque. Pour conserver le format des altitudes sur 16 bits, les hauteurs sont stockées en millimètres par rapport au plan local de 48 m.
