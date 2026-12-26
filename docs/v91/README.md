# Le Caire, le port du Louvre, la Canopée et Raoul-Follereau

[Bilan par station](bilan.csv)

Pour décoller devant les trois reliefs de la place du Caire, lancer `./jouer.sh --vulkan --extreme-110 --paris 53`. Entrer et virer à droite à la première fourche pour rejoindre la rue Saint-Denis. En vol libre à ce départ, **F4** lance le nouveau défi **Fil de soie**. Les départs précédents, les clés des défis et les anciens records restent à leur place.

## Que regarder en vol

| Secteur | Points de repère | Calque assemblé | Blocs ajoutés |
|---|---|---|---:|
| [2ᵉ · Passage du Caire](caire.md) | Six accès, trois galeries, cinq verrières et 146 travées de vitrines. Les 181 m chronométrés utilisent la galerie Saint-Denis. | `caire.ikh` | 58 |
| [1ᵉʳ · Port du Louvre](port.md) | Passages sous les ponts Royal et des Arts, tabliers, appuis métalliques et garde-corps. La promenade basse suit la rive. | `portlouvre.ikh` | 2 |
| [1ᵉʳ · Canopée](canopee.md) | Trois paliers dégagés, deux cheminements de 127,87 m, bornes du parvis Pierre-Lescot et deux panneaux. | `parvis.ikh` | 4 |
| [10ᵉ · Place Raoul-Follereau](raoul.md) | Deux porches vers Monseigneur-Rodhain et Valmy, douze arcades, passerelle privée, bassin et 19 marches. | `follereau.ikh` | 17 |

La carte de Paris passe de 53 806 à **53 887 blocs**. Le [chargeur](../../src/metro.hpp) réutilise les prédécesseurs des blocs partagés et conserve la portée des détails. La découpe des galeries et les raccords du port alimentent le même index pour l’affichage et les collisions. Le dernier calque du Marais et les trois cartes restent en place. Aucun réglage de manette, de physique ou de qualité graphique n’est modifié.

Les fiches de chaque secteur décrivent les hypothèses, les sources et les licences. Les relevés IGN et les axes OpenStreetMap ne donnent pas la décoration des boutiques, les formes exactes sous les tabliers ou les hauteurs sous toutes les parties couvertes. Le jeu en donne une interprétation locale.

## Contrôle différentiel sur CPU

La [sonde](../v88/sonde.cpp) reprend les mêmes axes et les mêmes critères que le [contrôle précédent](../v90/README.md). Sur 48 826 stations, 48 352 sont exploitables et 474 restent exclues, faute de cinq mesures de sol. L’alerte porte sur une variation dans l’axe d’au moins 30 cm, un écart de niveau transversal d’au moins 45 cm ou un contact du drone à 1,80 m du sol. Ces signaux sont des demandes de vérification. Un escalier, un mur de soutènement ou un arbre peuvent les expliquer.

| Arrondissement | Avant | Levées | Nouvelles | Après | Contacts avant | Contacts après |
|---|---:|---:|---:|---:|---:|---:|
| 1ᵉʳ | 236 | 22 | 1 | 215 | 105 | 102 |
| 2ᵉ | 24 | 6 | 0 | 18 | 20 | 14 |
| 3ᵉ, contrôle inchangé | 7 | 0 | 0 | 7 | 2 | 2 |
| 10ᵉ | 65 | 11 | 0 | 54 | 45 | 38 |
| **Total** | **332** | **39** | **1** | **294** | **172** | **156** |

Le [registre](bilan.csv) contient 333 lignes de données, soit les 332 positions de départ et une nouvelle. Le [relevé courant](alertes.csv) compte 293 alertes maintenues et une apparition au port, côté Seine, près du pont des Arts. En X 3 551,72 et Z −210,08, la sonde mesure 58,2 cm en travers et 3 mm dans l’axe. Aucun nouveau contact n’est détecté. Les 156 contacts comprennent 81 structures, 63 arbres, 11 détails et un élément résident. La sonde trouve une corde libre sur deux mètres en se décalant de 1,50 m au plus dans 109 cas. Ce test local ne garantit pas la traversée de toute la voie.

Au Forum, les 31 contacts sur les relevés de 2016 restent comptabilisés. Les anciens axes traversent les devantures du jeu. Les passages sûrs vérifiés se trouvent à côté, entre les vitrines et les garde-corps. Sur la place Raoul-Follereau, les trois alertes restantes concernent deux arbres et le dénivelé près de la passerelle. Au Caire, les six stations signalées sont libres. Les cinq vols Acro font chacun demi-tour en dehors du passage et reviennent à la place du Caire.

## Reproduire les données

Depuis la racine du dépôt, utiliser le même environnement que pour le [Sentier](../v90/sentier.md). Les quatre générateurs partent du dernier calque de la v90. Seul l’[assembleur](../../tools/paris_quartiers91.py) fournit les indices définitifs des blocs ajoutés.

```sh
py=python3
export PYTHONPATH="tools${PYTHONPATH:+:$PYTHONPATH}"
osm=.work/phase3-023/furniture/paris.osm.pbf
d=.work/controle91
mkdir -p "$d"
for nom in caire port91 canopee91 raoul91
do
  "$py" "tools/paris_$nom.py" --out "$d/$nom.ikh"
done
"$py" tools/paris_quartiers91.py "$d/caire.ikh" "$d/port91.ikh" "$d/canopee91.ikh" "$d/raoul91.ikh" --out "$d/assemblage"
for nom in caire portlouvre parvis follereau
do
  cmp "$d/assemblage/$nom.ikh" "assets/paris/$nom.ikh"
done
"$py" tools/paris_seuils91.py assets/paris/streets.iks --out "$d/streets.iks"
cmp "$d/streets.iks" assets/paris/streets.iks
"$py" tools/paris_caire_survey.py .work/paris100/lidar/*0652_6864* > "$d/profils.csv"
cmp "$d/profils.csv" docs/v91/profils.csv
```

Le contrôle différentiel utilise une copie locale des en-têtes antérieurs dans `.work/caire91/base`. La sonde précédente s’arrête au calque 112 et la nouvelle au 116. Le [contrôle des positions](controle.py) compare les stations aux coordonnées non arrondies.

```sh
g++ -std=c++20 -O2 -Isrc docs/v88/sonde.cpp -lz -o "$d/terrain"
"$py" docs/v88/releve.py "$osm" "$d/terrain" "$d/alertes.csv" "$d/axes.json"
cmp "$d/alertes.csv" docs/v91/alertes.csv
g++ -std=c++20 -O2 -I.work/caire91/base docs/v90/sonde.cpp -lz -o "$d/avant"
g++ -std=c++20 -O2 -Isrc docs/v90/sonde.cpp -lz -o "$d/apres"
"$py" docs/v91/controle.py "$osm" "$d/avant" "$d/apres" "$d/bilan.csv"
cmp "$d/bilan.csv" docs/v91/bilan.csv
```

Après modification, reconfigurer CMake et [recalculer l’éclairage](../v82/controle.md) à partir des données définitives. Le volume du Caire comprend 649 803 sondes dans un repère orienté suivant la galerie Saint-Denis.

## Vérification du 26 décembre 2026

Le contrôle des ouvertures a conduit à recentrer de 19 cm la troisième porte du défi pour libérer le bord droit de l’anneau, puis à vérifier les quatre anneaux sur 16 rayons chacun. Le contrôle des devantures replace le café au droit du mur, rue du Caire. Le [plan du Centre-Nord](../v82/Paris-Centre-Nord.html) suit sa nouvelle position. Les 692 commerces de la base parisienne et les 138 de Perth sont conservés. Les vitrines propres aux galeries sont modélisées à part.

Les quatre calques assemblés, le masque de voirie, les profils du Caire, les positions de devantures et les deux CSV de contrôle ont été reproduits à l’octet près. La régénération du mobilier commun avec les nouvelles surfaces retrouve les 826 objets parisiens et les 277 de Perth. Deux cotes de mobilier près des Halles diffèrent de 0,01 mm à l’arrondi, pour la corbeille 9810384970 et le vélo 6886286575. Le jeu garde leurs hauteurs précédentes.

Les **162 tests CTest** et **186 tests Python** ont réussi. L’éclairage Embree de Paris et de Perth a été recalculé après le déplacement de la devanture. Les cinq vols du [test du Caire](../../tests/caire.cpp) reproduisent les 23 640 enregistrements à l’identique entre les deux compilations de contrôle.

La passe de repérage et la passe finale utilisent **AMD Radeon 780M Graphics** sous Vulkan, RADV PHOENIX et Wayland, en Extrême 110 % avec TAA hors écran. Le second contrôle fournit le film du départ 53 et les 29 vues de jeu de la visite, dont le départ du défi, le fantôme et l’arrivée. Les trois rapports individuels confirment la carte sélectionnée pour Paris, Perth et le Val d’Or. Les 257 empreintes du manifeste ont été revérifiées avec le film définitif.

Le comparateur utilise 26 paires de vues géométriques calculées sur CPU à caméra fixe. Les matériaux définitifs, les arbres et les passants sont visibles en mode Vulkan. Les cinq courbes de vol proviennent de la simulation CPU. Ces contrôles ne permettent pas de conclure sur la fluidité en vol ni sur un éventuel scintillement en mouvement.
