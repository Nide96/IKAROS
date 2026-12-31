# Mairie du 11ᵉ, place Léon-Blum et place du 8-Février-1962

La couche `blum.ikh` remplace le volume générique de la mairie. Son front sud-est comporte trois grandes portes cintrées, les devises républicaines, une loggia à colonnes, des drapeaux et une horloge. Les ailes encadrent une cour ouverte. Sur le parvis, la statue en bronze de Léon Blum domine un socle de pierre. Bancs et candélabres encadrent la perspective. Le terre-plein circulaire comporte dix jeunes arbres supplémentaires, distincts des arbres d’alignement déjà présents.

Sept traversées entourent la mairie et quatre relient les trottoirs de la place du 8-Février-1962. Les 132 bandes suivent les ruptures de pente du sol et s’interrompent aux refuges. À Charonne, deux traversées perpendiculaires au boulevard Voltaire laissent les deux îlots libres entre les trois chaussées. Les passages latéraux suivent les bordures de la rue de Charonne et comportent respectivement sept et cinq bandes. Le mobilier des feux est fixe. Il ne commande pas la circulation.

Cinq volées de marches descendent dans des ouvertures réelles. Deux correspondent à Voltaire et trois à Charonne. Les marches, mains courantes, garde-corps et panneaux partagent les mêmes axes locaux. Les escaliers se terminent sur une paroi fermée. Les lignes sur les panneaux forment un décor schématique. Il n’y a ni quai ni réseau souterrain jouable.

## Sources du relevé

- **IGN BD TOPO**. Le bâtiment `BATIMENT0000000240756132` détermine l’emprise, l’orientation et la cour. Le repère du jeu prend pour origine le point Lambert-93 (647 900, 6 862 100), avec Z positif vers le sud. Le centre de la façade principale est (6 576,1 m, −131,6 m). Les deux extrémités de façade relevées sont (6 564,5 m, −123,0 m) et (6 587,4 m, −139,9 m).
- **IGN LiDAR HD**. La dalle `LHD_FXX_0654_6863_PTS_LAMB93_IGN69.copc.laz` permet d’estimer les principaux niveaux de toiture après déduction des 26,90 m du repère vertical. Le point culminant relevé au droit du lanternon est à 45,53 m dans le jeu. Les faîtages de la mairie sont proches de 37 m, les ailes latérales de 34 m. Ces valeurs sont des cotes dans le repère du jeu.
- **IGN orthophotographies**. Les images du secteur à 50 cm par pixel ont servi à relire le parvis, la cour, le rond-point et les alignements. Le masque routier suit les chaussées de la carte embarquée. La BD TOPO, les photos aériennes et les données LiDAR proviennent des archives locales du projet, © IGN, Licence Ouverte 2.0.
- **OpenStreetMap**. La statue est positionnée au nœud 12782550250. Les bouches de métro s’appuient sur les nœuds 1307259208, 1307259164, 256443444, 1577479591 et 1554676225. Les coordonnées sont ajustées à la bordure du trottoir. Les passages partent des chemins 1055821572, 1079633305, 1079633306, 1115075222, 1115075223, 1192095011, 962200884, 1190832267, 1191850044, 1191850045 et 1191850046. © contributeurs d’OpenStreetMap, ODbL 1.0.

Les sculptures, les couleurs des matériaux, le dessin des menuiseries, les panneaux et le mobilier sont des interprétations. Les détails du visage et des armoiries restent simplifiés. Le modèle ne reprend aucune photographie comme texture.

### Références visuelles consultées

- [Mairie du XIᵉ, vue oblique de juin 2013](https://commons.wikimedia.org/wiki/File:Town_hall_of_Paris_11e_arrondissement,_June_2013.jpg) et [façade latérale, Paris d’hier et d’aujourd’hui](https://parisdhieretdaujourdhui.wordpress.com/2021/02/19/mairie-du-11e-arrondissement-place-leon-blum-paris-11e-1900-2021/).
- [Perspective du parvis avec la statue](https://www.book-a-flat.com/photo/paris/20033/mairie11eme.jpg) et [silhouette de Léon Blum, L’Internaute](https://www.linternaute.com/actualite/biographie/1776184-leon-blum-biographie-courte-dates-citations/).
- [Entrée du métro Charonne, Bonjour RATP](https://www.bonjour-ratp.fr/stations-metro/charonne/) et [entrée de la station Charonne, Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Entr%C3%A9e_Station_M%C3%A9tro_Charonne_Paris_3.jpg).

## Fabrication hors ligne

Depuis la racine des sources de l’application, avec les archives de Paris présentes et Python disposant de NumPy et Shapely. Les versions utilisées sont NumPy 2.6.0 et Shapely 2.2.0 avec GEOS 3.14.1. La première commande valide l’archive intégrée sans la modifier. La seconde produit une couche indépendante, à assembler ensuite dans l’ordre de `src/metro.hpp`.

```sh
PYTHONPATH=tools python3 -B tools/paris_onze_places/build.py --check
PYTHONPATH=tools python3 -B tools/paris_onze_places/build.py --output /tmp/blum.ikh
```

La base de génération compte 56 585 blocs et se termine par `lointain.ikh`. Lors de l’assemblage, l’identifiant initial et les 22 identifiants ajoutés avancent du nombre de blocs ajoutés par `ambroise.ikh`. Les identifiants des trois remplacements sont inchangés. Le vérificateur compare toutes les données décodées, les limites, le nombre de triangles et les identifiants en tenant compte de ce décalage. Le fichier d’assemblage est celui à utiliser pour recalculer la lumière et les caches de la ville.

| Contrôle | Résultat |
| --- | --- |
| Bâti remplacé au bloc 50 727 | 90 triangles de la mairie d’origine retirés, sans couper les immeubles adjacents |
| Relief des blocs 50 412 et 50 462 | 2 × 128 m × 128 m, aucun trou ni recouvrement mesurable après conversion en float32 |
| Nouvelles surfaces | 44 655 triangles, dont 3 238 de silhouette |
| Détails | 18 212 triangles en couche intermédiaire, 20 375 à 132 m et 2 830 à 58 m |
| Triangles ajoutés | Aucun doublon exact, aucune surface nulle ni normale inversée |

### Contrôle des passages piétons

Les tableaux `BLUM` et `CHAR` de `build.py` indiquent pour chaque passage l’origine, la direction, la demi-largeur et les intervalles disponibles sur le bitume. Chaque bande mesure 47,4 cm de large. L’entraxe est de 96 cm. `sol.py` découpe les bandes suivant les triangles du terrain à 16 mm au-dessus du sol. Les bordures sont celles du jeu.

Le contrôle utilise le champ de distance à la bordure de `paris_onze_axes/terrain.py` et les emplacements du relevé `trees.npy`. Une grille de 26 × 181 points par bande couvre la peinture sur toute sa largeur. Un second échantillonnage, espacé de 2,5 cm au maximum, vérifie les arêtes des 576 triangles décodés dans l’archive. La marge minimale relevée est de 23,7 cm à l’intérieur de la chaussée et de 2,19 m par rapport à l’axe des troncs.

La vérification géométrique est un contrôle CPU. Les mesures de performances et les captures du moteur relèvent du protocole de vol du projet.
