# Chalon-Luxembourg et Ourscamp

Le calque 94 suit Village. Il remplace exclusivement les enveloppes génériques des deux ailes du 26 rue Geoffroy-l’Asnier ([w55626691](https://www.openstreetmap.org/way/55626691) et [w55626681](https://www.openstreetmap.org/way/55626681), ensemble [w1124000012](https://www.openstreetmap.org/way/1124000012)) et des 44 et 46 rue François-Miron ([w55620201](https://www.openstreetmap.org/way/55620201)). Géométrie des emprises © les contributeurs d’OpenStreetMap, ODbL. Les limites mitoyennes suivent les sommets d’origine du jeu.

La table `CUTS` conserve les deux empreintes SHA-256 décompressées de chaque bloc et les intervalles supprimés. Les 249 triangles à Chalon et 117 à Ourscamp sont contrôlés par rapport aux originaux. Les six blocs communs avec Miron sont comparés octet par octet après soustraction des coupes de Miron. Les dalles 2166 et 2230 conservent leurs bords, les coupes concernent le pavage privé, le sol de boutique et le jardin. Aucun meuble existant déplacé.

## Observations

La [vue Panoramax du 4 octobre 2026](https://panoramax.openstreetmap.fr/#pic=95f93004-c520-4a1e-b31e-cc2e8ff8e70f) et la [vue latérale](https://panoramax.openstreetmap.fr/#pic=467a6c32-a8b1-4646-a656-3897951511bc) de jerome92370 montrent l’archivolte en saillie et les baies grillagées. Le [portail de face](https://www.maraisvisites.com/Hotel-de-chalon-Luxembourg-Marais.htm) est fermé. Le [contrechamp dans la cour](https://p.monumentum.fr/galerie/maxi/00027/27002-francais-hotel-chalon-luxembourg-facade-cour-du-batiment-cote-rue-paris-iv.jpg) montre l’ouverture complète. Le jeu présente un état intermédiaire avec un seul vantail replié pour permettre le vol et voir les panneaux. Le générateur contrôle la rotation de 0 à 90° par pas de 1°. L’accès du jeu ne préjuge pas de l’ouverture au public. Les [vues du logis et du jardin](https://monumentum.fr/monument-historique/pa00086280/paris-4e-arrondissement-hotel-de-chalons-luxembourg) guident les baies, les motifs de brique, le perron, les oculi et les arbustes.

À Ourscamp la [vue récente de Miron](https://panoramax.openstreetmap.fr/#pic=30b031f5-a29c-4da6-a454-4b51412ef9aa) regarde le côté opposé. La [vue publiée le 1er mars 2022](https://visites-guidees.net/la-maison-dourscamp/) guide la demi-porte ouverte du 46 et le 44 fermé. Les [pans de bois](https://commons.wikimedia.org/wiki/File:Maison_d%27Ourscamp_(11).JPG) bordent le puits de lumière. Son fond à 12,55 m, d’après 25 retours IGN non classés, est interprété comme une verrière haute. Les rayonnages, le fond de boutique et les détails sculptés sont des approximations originales. Le [cellier en travaux](https://www.paris-historique.org/reprise-des-travaux-du-cellier/) reste inaccessible.

## Contrôles CPU

La dalle IGN LiDAR HD 0652 6862 en Lambert-93 et IGN69 fournit 200 020 retours dans la fenêtre. La transformation donne X = E − 647900, Z = 6862100 − N, Y = altitude − 26,9. Les écarts absolus médians des surfaces supérieures aux retours élevés valent 0,385 m à Ourscamp (1 519 points), 0,308 m sur l’aile d’entrée (2 518) et 0,380 m sur le logis (3 804). Les 90ᵉ centiles respectifs valent 1,271 m, 1,422 m et 1,621 m. Le fichier JSON conserve le nom de dalle, l’empreinte et les cotes.

```sh
python3 tools/paris_asnier_survey.py DOSSIER_LIDAR
python3 tools/paris_asnier.py --output .work/asnier/asnier.ikh
python3 tools/paris_asnier_survey.py DOSSIER_LIDAR --compare .work/asnier/asnier.ikh
```

Le test `tests/asnier.cpp` donne 1 386 contrôles CPU sans échec, monde chargé jusqu’à Asnier. Les demi-côtés des cubes libres sont mesurés par pas de 1 cm. Coordonnées X Y Z en mètres.

| Passage | Départ | Arrivée | Demi-côté libre |
|---|---|---|---|
| Chalon | 4890,404 11,63 248,996 | 4907,961 11,63 261,919 | 0,54 m |
| 46 rue François-Miron | 4936,182 10,4 177,308 | 4931,623 10,4 185,067 | 0,40 m |
| Cour haute | 4926,132 32 189,694 | 4926,132 15,2 189,694 | 0,77 m |

Archive de 831 007 octets, 52 832 blocs en entrée, 16 groupes ajoutés et 47 418 faces originales. SHA-256 `9de38a093defe0daaf326c7f2342ce941692fcab0f0beca0672894d7ffa5663a`. Le rendu matériel relève de la vérification d’ensemble.
