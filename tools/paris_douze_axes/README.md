# Le 12ᵉ au niveau du trottoir

La scène couvre la partie du 12ᵉ comprise dans la zone de vol de 60 km². Elle prolonge le travail du 11ᵉ sur 34 axes commerçants, de la rue de Lyon au boulevard de Picpus. Le faubourg Saint-Antoine conserve les vitrines de la version précédente. La gare, le viaduc des Arts, la halle Beauvau et la place du marché ont leurs propres calques.

## Composition

- 609 devantures issues de 609 points d’activité distincts. La rue Montgallet compte 24 magasins d’informatique, des enseignes d’électronique et de réparation, des moniteurs de démonstration et des rayons de composants. Les suspensions et les plans de travail identifient les boutiques d’aménagement intérieur.
- 168 stores, 50 terrasses avec 99 tables, 22 enseignes perpendiculaires d’hôtels et 10 étals sous les stores de commerçants. Aux Cadrans possède un lambrequin rouge sur son store vert. Les brasseries du boulevard Diderot, le Café Aouba et plusieurs vitrines d’Aligre portent des enseignes spécifiques.
- 392 candélabres, 126 emplacements de stationnement vélo, 122 plaques de rue, 68 bancs, 56 corbeilles et 7 boîtes postales. Les 1 200 bandes de 186 traversées reprennent l’orientation des rues et le relief de la chaussée.
- La rue Crémieux a 35 façades de maisons alignées sur les murs du jeu. Portes à panneaux, soupiraux, volets à persiennes, descentes de zinc, appuis et plantations en pot restent visibles à courte distance. Cinq bandes de pavage découpées sur 143 mètres suivent les triangles du terrain sous les deux trottoirs, les bordures et la partie centrale.

Les teintes, la forme des montants, les produits en vitrine et les noms génériques relèvent de la direction artistique. Les commerces ont pu évoluer depuis le relevé. La rue Crémieux réutilise les volumes et toitures existants, y compris les immeubles plus hauts aux extrémités.

## Sources

Les voies, les adresses, les commerces et une partie du mobilier proviennent de l’extrait local © [contributeurs d’OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, SHA-256 `aaae1985604d779a10a1df4229d91ee39643dfaaad2c6b8750d950abbb9af920`. La limite simplifiée du secteur provient de la [relation 9525](https://www.openstreetmap.org/relation/9525) projetée en Lambert-93. Les murs, hauteurs, arbres, sols et masques de rues réemploient les archives de la carte de Paris, dont © IGN, Licence Ouverte 2.0 et © Ville de Paris, ODbL 1.0. Voir les [crédits du projet](../../CREDITS.md).

Les photographies de référence ont servi à étudier les proportions et les palettes. Aucun cliché n’est incorporé au jeu.

- [Rue Crémieux, Haven In](https://havenin.com/rental/parisbastille) et [Stay Wild Travels](https://staywildtravels.com/hidden-gems-in-paris/)
- [Avenue Daumesnil, Yespark](https://www.yespark.fr/parkings/4546-place-louis-armand-paris-12)
- [Terrasse du 217](https://www.foodyparis.com/places/12460666/le-217-brasserie-restaurant)
- [Wimotic](https://wimotic.fr/qui-sommes-nous) et [Synatek](https://synatek.fr/) pour les magasins d’informatique
- [Aux Cadrans](https://aux-cadrans.wherevi.com/) et [Café Aouba](https://cafeaouba1938.com/)

## Reconstruction locale

Depuis la copie de travail de la phase 18 avec les archives du jeu montées sous `assets/paris`, lancer ces commandes. Les résultats restent dans le dossier du relevé.

```sh
source ../env.sh
code=tools/paris_douze_axes
out=../axes/repro
mkdir -p "$out"
"$py" -B "$code/sector.py" "$out" ../../phase3-023/furniture/paris.osm.pbf
"$py" -B "$code/streets.py" "$out" --out "$out/daumesnil.ikh"
"$py" -B tools/paris_onze_axes/verify.py "$out/daumesnil.ikh" "$out"
```

Le relevé réutilise le filtrage des fronts de rue, les gabarits de fenêtres, les passages piétons et le mobilier du 11ᵉ. Il réserve les emprises de la gare, de la halle et du viaduc. `faces.csv` alimente aussi le générateur des étages. `shops.csv` et `items.csv` décrivent le choix final. Le jeu ne lit que l’archive binaire.

La génération place les 543 blocs de détails après `voltaire.ikh`, à partir de l’index 58 448. Le montage des calques de la gare et d’Aligre décale les identifiants. Le contenu décompressé doit conserver l’empreinte SHA-256 `63670e40557e81536f8548415084782dd5262695f48dafe07a14bd510066bf7a`. Les 407 209 triangles se répartissent sur trois portées de 52, 95 et 164 m et sur une grille de 96 m de côté.

## Passants et contrôles sur CPU

Les 211 passants empruntent 27 circuits de trottoir, dont le parvis de la gare et un couloir entre les étals de la place d’Aligre. Les densités et les pauses devant les vitrines sont mises en scène. Les profils de hauteur de `src/douze_walks.inc` reprennent 69 251 sondages répartis sur sept lignes parallèles tous les 10 cm. Le précontrôle écarte les obstacles de la carte, les objets ajoutés en vitrine et les bandes trop proches de la chaussée.

Cette commande utilise la même scène que le jeu monté, simule 120 secondes à intervalles de 100 ms, vérifie les poses, véhicules, obstacles, appuis et contacts, puis compare le profil recalculé au fichier embarqué. Elle ne mesure aucune performance graphique.

```sh
PYTHON="$py" bash "$code/check_walks.sh" "$out"
```

## Alignements de Daumesnil et Montgallet

Les arbres de ces deux voies partagent des blocs avec le viaduc des Arts. Pour éviter de réécrire deux fois la même page, le générateur du calque `aligre.ikh` appelle `arbres.corriger` après la plantation de la promenade. Ce passage recale 279 troncs et en retire 15 faute d’emplacement dégagé. Les 136 plantations en hauteur restent en place.

Le fichier `arbres.csv` conserve le numéro de bloc, la ligne, les anciennes coordonnées horizontales, la nouvelle position en trois dimensions et l’échelle. Une échelle nulle indique une suppression. Le générateur vérifie les coordonnées initiales avant chaque remplacement. La recherche d’emplacement utilise le masque de chaussée, les murs, les autres arbres, les passages piétons, le mobilier, les véhicules et l’emprise des 27 circuits de marche. Lorsqu’un arbre est proche de ces circuits, le contrôle projette aussi les branches basses des modèles 3D du jeu pour ménager le passage à hauteur de tête. Pour reproduire la table à partir du relevé précédent sans modifier celle du dépôt, lancer les commandes suivantes.

```sh
"$py" -B "$code/alignements.py" "$out" "$out/arbres.csv"
cmp "$out/arbres.csv" "$code/arbres.csv"
```
