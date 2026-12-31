# Place Jules Joffrin

La couche `joffrin.ikh` remplace la mairie du 18ᵉ, creuse deux accès au métro et installe le manège entre l’église et l’entrée principale. Les 27 blocs ajoutés portent 55 429 triangles, dont 3 979 dans les volumes permanents. Les autres sont répartis selon les distances de visibilité du moteur.

## Repères

- **Mairie**. Depuis la place, viser le centre des trois grilles au point local (4 044,38 m, −3 918,37 m). La façade orientée vers le nord-nord-est reprend les cinq travées, les baies cintrées, les statues du balcon et le fronton à horloge. Les hauteurs des ailes et du comble sont calées sur le LiDAR HD de l’IGN, dalles 0651_6866 et 0651_6867. Le faîtage principal atteint 61,54 m dans le jeu, soit 88,44 m NGF. Les détails sculptés sont interprétés, les portes sont fermées et les aiguilles sont fixes.
- **Ligne 12**. Le panneau rouge de l’accès principal est à l’est de l’escalier, près de (4 056,36 m, −3 937,96 m). Pour regarder vers le bas des marches, se placer à l’ouest de la trémie, au niveau du (4 050,66 m, −3 940,35 m). Le second accès se trouve rue Ordener. Les deux descentes sont en relief sur 3,21 m de dénivelé. La grille, les inscriptions, les lampes et le plan schématique sont dessinés par le générateur. L’escalier mécanique reste fixe et la partie souterraine de la station s’arrête au palier inférieur.
- **Parvis**. Le manège de dix chevaux occupe un disque d’un peu plus de huit mètres, centré en (4 062,7 m, −3 946,53 m). Le décor s’inspire des auvents et des moulures dorées visibles suivant les années. Le manège est immobile. Cinq traversées, six réverbères et six jardinières complètent la place.

## Relevés et vues

La projection Lambert-93 a pour origine locale (647 900, 6 862 100). L’axe Z augmente vers le sud. Les altitudes du [LiDAR HD de l’IGN](https://geoservices.ign.fr/lidarhd), sous Licence Ouverte 2.0, sont décalées de −26,90 m. Emprises et tracés © contributeurs OpenStreetMap, [ODbL 1.0](https://www.openstreetmap.org/copyright).

- [Emprise de la mairie](https://www.openstreetmap.org/way/28882087) et [façade principale photographiée par la Ville de Paris](https://www.paris.fr/pages/mairie-de-paris-mairie-d-arrondissement-qui-fait-quoi-33533).
- [Accès RATP](https://www.ratp.fr/vos-lignes/vos-stations/jules-joffrin), [escalier principal](https://www.openstreetmap.org/way/403643149) et [sortie avec escalier mécanique](https://www.openstreetmap.org/way/403643142).
- [Garde-corps en ferronnerie](https://commons.wikimedia.org/wiki/File%3AAcc%C3%A8s_Station_M%C3%A9tro_Jules_Joffrin_Place_Jules_Joffrin_-_Paris_XVIII_%28FR75%29_-_2022-01-29_-_4.jpg) et [panneau extérieur](https://commons.wikimedia.org/wiki/File%3AAcc%C3%A8s_Station_M%C3%A9tro_Jules_Joffrin_Place_Jules_Joffrin_-_Paris_XVIII_%28FR75%29_-_2022-01-29_-_2.jpg).
- [Manège](https://www.openstreetmap.org/way/1469778251), [vue depuis la place](https://commons.wikimedia.org/wiki/File%3APlace_Jules_Joffrin_-_Paris_XVIII_%28FR75%29_-_2021-08-04_-_2.jpg) et [vue devant l’église](https://www.apu.fi/artikkelit/mita-pariisissa-kannattaa-nahda-juuri-nyt-mondo-esittelee-tunnelmalliset-brasseriet-kiinnostavat-taidegalleriat-muotiputiikit-nousevat-korttelit-ja-muut-loydot).
- Passages piétons OSM 1193791170, 1193791173, 1193791183, 1193791184 et 1193791185.

Aucune photographie n’est embarquée. Le plan du métro est une illustration originale sans fonction d’orientation.

## Reconstruction et vérification

Utiliser l’environnement Python de Paris Est depuis la racine du jeu, avec le dossier `tools` dans `PYTHONPATH`. Les contrôles sont indépendants du rendu.

```sh
python3 -B -m paris_joffrin.build --check
python3 -B -m paris_joffrin.verify
```

Pour reconstruire la couche installée en conservant l’ordre d’assemblage, obtenir son indice initial avant de la remplacer.

```sh
base=$(python3 -c 'import struct; print(struct.unpack("<4sII",open("assets/paris/joffrin.ikh","rb").read(12))[1])')
python3 -B -m paris_joffrin.build --base "$base"
```

L’assemblage demande aussi la couche de Notre-Dame-de-Clignancourt. Le bloc 14 085 contient à la fois l’ancienne mairie et une partie de l’ancienne église. Le bloc 6 947 perd une cheminée de l’ancienne aile ouest. La dalle de terrain 111 est retaillée en conservant ses UV et sa pente autour des trémies. Le contrôle de surface vérifie les 16 384 m² de la dalle par union et par somme des triangles projetés. Le contrôle de hauteur vérifie 15 points par marche, soit 645 points dans les deux trémies, avec une garde minimale de 40 cm sous les marches.
