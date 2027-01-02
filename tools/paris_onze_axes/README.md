# Le 11ᵉ au niveau du trottoir

Ce calque de détail complète les façades inférieures et la voirie sur 27 axes du 11ᵉ arrondissement, dont Oberkampf, Roquette, Charonne, Lappe, Saint-Maur, le faubourg Saint-Antoine, les boulevards Voltaire et Richard-Lenoir et l’avenue Parmentier. Le secteur de la place Léon-Blum, celui du 8-Février-1962, les trois grandes places frontalières, les églises, le Cirque d’Hiver et le Bataclan sont réservés aux autres calques.

## Du relevé à la rue

Le relevé relie les activités d’OpenStreetMap aux façades réelles du jeu. Le premier filtre vérifie l’orientation du mur et trois lignes de vue vers la rue. Un second filtre vérifie les autres commerces, les murs, les arbres, les objets urbains, le masque de chaussée et les trajectoires des voitures. Les hauteurs des deux jambages et du seuil sont calculées sur les triangles de terrain de la 0.68. La menuiserie reste verticale sur les sols en pente. Les terrasses gardent l’axe des portes dégagé.

Les commerces disposent d’enseignes, de baies et de stores sur mesure. L’atlas fournit cinq types d’intérieurs en perspective, dont les machines à café et les tasses du Café Charbon. Les autres vitrines utilisent le verre réfléchissant de la ville. Les 31 opticiens présentent des montures sur deux niveaux et de grandes lunettes en vitrine. Les fromageries exposent des meules avec leurs étiquettes. Les bars à l’enseigne du Troquet ont leurs bouteilles et leurs tireuses. Les portants des boutiques de mode, les fauteuils et les miroirs des salons, les paquets des pharmacies et les hublots des laveries sont des silhouettes en relief limité aux courtes distances. Le Café Charbon, le Café des Anges, le Balajo et Le Voltaire ont une inscription propre. Les autres noms, les couleurs des boiseries et les objets exposés sont des interprétations. La sélection des 1 195 devantures correspond à 1 195 points distincts du relevé. Elle ne prétend pas décrire l’occupation actuelle de chaque parcelle.

- 387 stores et 90 terrasses avec 176 tables, chaises et tasses.
- 241 candélabres, 195 plaques de rue, 134 paires d’arceaux à vélo, 75 bancs, 49 corbeilles et 25 boîtes postales.
- 403 passages piétons et 2 000 bandes. Chaque bande est découpée aux arêtes de la chaussée existante et relevée de 16 mm pour limiter les interférences de profondeur. Le nombre de bandes et l’orientation sont déduits des lieux de traversée et de la largeur praticable.
- 232 pieds d’arbres aménagés sur le boulevard Voltaire. Les grilles et avancées de trottoir reprennent l’emplacement des arbres du jeu. La sélection préserve les passages piétons et les couloirs de circulation préexistants.

## Sources et références

La base de voirie, les usages et les objets urbains proviennent de l’extrait local © [contributeurs d’OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, SHA-256 `aaae1985604d779a10a1df4229d91ee39643dfaaad2c6b8750d950abbb9af920`. La limite simplifiée du 11ᵉ reprend l’étude de la carte des 60 km² dans le repère du jeu. Les murs, hauteurs, arbres, sols et masques de rues réutilisent les données préparées pour la carte de Paris, dont © IGN, Licence Ouverte 2.0, et © Ville de Paris, ODbL 1.0. Voir les [crédits du projet](../../CREDITS.md).

La palette, les silhouettes et les proportions ont été étudiées à partir de photographies consultées sans incorporation des clichés.

- [Ville de Paris, quartier Oberkampf](https://www.paris.fr/pages/priorite-a-la-marche-dans-le-premier-coeur-pieton-de-paris-27463)
- [Paris je t’aime, Café Charbon](https://parisjetaime.com/restaurant/cafe-charbon-p634)
- [Paris la douce, 77 rue de Charonne](https://www.parisladouce.com/2018/09/paris-77-rue-de-charonne-les-ateliers.html)
- [Terrasse rue de Charonne](https://www.oubruncher.com/brunch-l-atelier-saisonnier-paris-11-75011-9848.php)
- [Promenade du boulevard Richard-Lenoir](https://jetaimemeneither.com/10-romantic-places-paris-11eme-arrondissement/boulevard-richard-lenoir-paris/)
- [Boutiques de jeux du boulevard Voltaire](https://gigazine.net/gsc_news/en/20180428-paris-video-game-stores-street/)

## Reconstruction hors ligne

### Charonne et Lappe, base 0.70.0-rc.1

Les archives prêtes à jouer sont fournies. Pour les reconstruire depuis la racine du projet, définir `SURVEY` vers le répertoire des cinq fichiers du relevé initial et `PARIS_RC` vers le dossier `assets/paris` intact de la version 0.70.0-rc.1. La reconstruction doit partir de cette version pour retirer une seule fois les anciens balcons. Utiliser un environnement Python avec les dépendances des outils de carte.

```bash
py="${PYTHON:-python3}"
code=tools/paris_onze_axes
export PYTHONPATH="$PWD/tools:$PWD/$code${PYTHONPATH:+:$PYTHONPATH}"
out=$(mktemp -d)
cp "$SURVEY"/{roads.json,faces.csv,ground.npz,trees.npy,walls.npy} "$out/"
"$py" "$code/assembler_charonne.py" "$out" "$PARIS_RC"
"$py" "$code/verify.py" "$out/oberkampf.ikh" "$out"
cmp assets/paris/oberkampf.ikh "$out/oberkampf.ikh"
cmp assets/paris/voltaire.ikh "$out/voltaire.ikh"
PYTHON="$py" bash "$code/check_walks.sh" "$out"
```

Le nouveau calque possède 615 898 triangles en 885 blocs, à partir de l’index 56 657. Empreinte du contenu décompressé `505ad2b5c2caa608bfd9f4c253b4670af40143754b645608b3ad7b61d457449e`. La couche Voltaire conserve ses identifiants. Le jeu relit les sondes d’éclairage après modification des deux archives. Toujours reconfigurer CMake, reconstruire ikaros_local_light et régénérer les 23 fichiers de Paris avec la révision courante. Le contrôle du mouvement porte désormais sur 427 personnes et 60 circuits.

### Archives du relevé initial de la phase 17

Depuis la copie de travail de la phase 17, une fois les archives du jeu assemblées sous `assets/paris`, lancer les commandes suivantes. Le dossier de sortie ne remplace aucun fichier installé.

```sh
source ../env.sh
code=tools/paris_onze_axes
out=../axes/repro
mkdir -p "$out"
"$py" -B "$code/survey.py" ../../phase3-023/furniture/paris.osm.pbf "$out/roads.json"
"$py" -B "$code/fronts.py" assets/paris "$out"
"$py" -B "$code/build.py" "$out" --out "$out/oberkampf.ikh"
"$py" -B "$code/verify.py" "$out/oberkampf.ikh" "$out"
```

Le réglage de la fabrication est indiqué dans `../env.sh`. Le jeu utilise uniquement l’archive binaire. Les fichiers `faces.csv`, `shops.csv` et `items.csv` permettent de retrouver les positions avant et après filtrage.

Les 486 237 triangles se répartissent en 885 blocs locaux, sur trois portées de 52, 95 et 164 m. Ils ne sont jamais tous affichés ensemble. Le calque est fabriqué juste après `lointain.ikh`, à partir de l’index 56 585. Au montage, l’ajout des monuments antérieurs peut décaler les identifiants. Le contrôle `verify.py` accepte ce décalage et affiche l’empreinte des triangles décompressés, qui doit rester `b5807210e7f4e93a1c850c01dad485ff85f558ae7a9a1e2864faa62cf0b70e94`.

### Flux piétons de la phase 17

Le jeu anime 133 passants sur 17 circuits de trottoir. Ils se répartissent entre les rues Oberkampf, de la Roquette, de Charonne et du Faubourg-Saint-Antoine et les boulevards Voltaire et Richard-Lenoir. Le nombre de personnes et leur allure sont des choix de mise en scène. Les arrêts devant les vitrines s’appuient sur les positions du relevé. Les piétons ne traversent pas la chaussée sur ces circuits.

Les 43 904 sondages suivent sept lignes parallèles espacées selon la largeur disponible, avec un pas longitudinal de 10 cm. La simplification du profil de hauteur tolère 4 mm aux sondes. Le contrôle confronte chaque bande au masque routier et au mobilier des devantures, puis teste les positions et les contacts avec les ressources assemblées du jeu.

Depuis la même copie de travail, après la reconstruction du relevé ci-dessus, cette commande reprend le test CPU de Montorgueil dans un dossier temporaire, exécute deux minutes de simulation et compare le profil recalculé au fichier embarqué. Aucun accès au GPU n’est nécessaire.

```sh
PYTHON="$py" bash "$code/check_walks.sh" "$out"
```
