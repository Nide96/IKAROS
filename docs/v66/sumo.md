# IKAROS 0.23 · Circulation avec Eclipse SUMO

La [phase 6](../v69/README.md) relie désormais deux feux sur chacun des circuits pilotes du boulevard de Sébastopol et de Walcott Street. Cette fiche décrit les profils indépendants conservés sur les autres axes.

Sur la rue de Sèvres, observez la seconde voiture. Elle allume ses feux de freinage tandis que la première attend au rouge. Après le passage au vert, l’espace se rouvre progressivement. À Perth, Walcott Street permet aussi d’observer le temps laissé au piéton pour atteindre le trottoir.

## Portée

[Eclipse SUMO](https://sumo.dlr.de/) intervient pendant la préparation des cartes. Les courbes de vitesse proviennent de simulations du modèle de suivi Krauss. Le jeu reste autonome, sans serveur, sans TraCI et sans installation supplémentaire. Les mesures de terrain, les comptages réels et une simulation continue de toutes les rues interconnectées restent hors du périmètre.

| Données de la simulation | Paris | Perth |
|---|---:|---:|
| Carrefours à deux approches contrôlées | 82 | 5 |
| Sites de traversée avec feu piéton | 181 | 396 |
| Passages zébrés | 68 | 195 |
| Approches avec enregistrement SUMO | **413** | **937** |
| Véhicules simulés pour le calcul | 826 | 1 874 |
| Suivants passant sous 95 % de la vitesse libre dans SUMO | 341 | 702 |
| Céder-le-passage conservant leur règle locale | 34 | 22 |
| Taille du fichier `queues.ikq` en octets | 175 958 | 399 182 |

Chaque *approche* correspond à un sens d’arrivée associé à une ligne d’arrêt. Une intersection peut en avoir deux. Le nombre de véhicules est celui du calcul hors ligne, indépendant du nombre de voitures visibles dans le jeu.

## Du circuit à la simulation

1. [L’exporteur](../../tools/sumo_traffic.py) lit les circuits `traffic.ikt` et leurs règles `junctions.ikj`. Pour chaque approche, il calcule la tangente, la vitesse moyenne des deux dernières secondes de trajet libre et l’attente prévue par le jeu.
2. Il crée un tronçon longitudinal indépendant de 250 m en amont et de 350 m en aval. Les tronçons restent séparés pour conserver la topologie du jeu, y compris les routes superposées. [netconvert](https://sumo.dlr.de/docs/Networks/PlainXML.html) produit les réseaux. Dans SUMO, le feu représente la fenêtre d’arrêt imposée au conducteur. Une priorité au piéton peut ainsi produire un freinage sans ajouter de feu dans le décor.
3. SUMO calcule 30 s à 10 Hz avec deux voitures espacées de 8 s. Le temps de suivi est de 1,25 s aux carrefours doubles et 1,55 s aux passages piétons. Aux carrefours doubles, la reprise conserve la fenêtre de trois secondes nécessaire au dégagement. La simulation fixe la variabilité de conduite et de vitesse à zéro pour obtenir un résultat reproductible.
4. Les [traces FCD](https://sumo.dlr.de/docs/Simulation/Output/FCDOutput.html) fournissent les vitesses longitudinales. L’exporteur extrait 25 échantillons de freinage, 33 de démarrage et 151 pour le véhicule suiveur, normalisés par la vitesse d’approche. La dernière valeur du suiveur ramène le déficit résiduel, d’au plus 2 %, à zéro en 0,1 s.
5. Le [lecteur IKQ1](../../src/sumo_queue.hpp) intègre les vitesses par trapèzes et interpole entre les points. Les [règles du moteur](../../src/traffic_rules.hpp) maintiennent la priorité, la ligne d’arrêt exacte, le retour à l’horaire du circuit et une marge de sécurité supplémentaire en virage. Les collisions, les relectures et le dessin interrogent le même état au même instant. Le jeu conserve ses courbes, ses hauteurs de chaussée et la conduite à gauche à Perth.

Le format IKQ1 comporte un en-tête de 20 octets, puis 426 octets par approche. Le lecteur vérifie les empreintes CRC32 des deux archives d’entrée et des données, les longueurs et les bornes cinématiques. Un cache absent, obsolète ou invalide laisse les règles locales disponibles. La ligne `SUMO approaches` du rapport Vulkan vérifie le nombre de profils effectivement acceptés.

## Les voies rapides de Perth

L’ancien générateur déduisait un passage possible de la largeur de la chaussée et du relief. Il pouvait ainsi faire traverser des piétons sur une voie rapide et provoquer un freinage inutile. La vérification a écarté **19 traversées** sur la carte de Perth, dont 12 sur les axes principaux et 7 sur les bretelles. La correction retire ensemble le marquage, les feux ou panneaux, la traversée et le freinage associé. Les circuits des voitures restent identiques. Une traversée peut régler les deux sens, d’où les 33 approches en moins.

Le [contrôle géographique](../../tools/traffic_freeways.py) utilise le même [extrait de Perth](mobilier.md) que le mobilier. Il retient les traversées à 7 m au plus d’un axe autoroutier en surface, approximativement perpendiculaires à celui-ci (écart inférieur à 30°). Il écarte les cas ambigus avec une autre rue compatible à 11 m ou moins, ou un passage répertorié dans un rayon de 20 m. L’absence de voie cartographiée reste un indice. Les 19 emplacements ont également été vérifiés dans la scène à l’instant où le piéton atteignait le milieu de la chaussée.

Les [coordonnées des exclusions](../../tools/perth_freeways.csv) constituent une base adaptée © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), sous [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). Le générateur de carrefours réutilise ces points sans base géographique externe. Après une modification de la voirie, contrôler la nouvelle liste de candidats avant de recalculer les vitesses. Sur les données livrées, ce contrôle produit un inventaire vide et une copie identique.

```sh
# Utiliser l’environnement cartographique décrit dans mobilier.md.
work=$(mktemp -d)
python3 -B tools/traffic_freeways.py assets/perth/junctions.ikj "$work/junctions.ikj" \
  --pbf "$PERTH_PBF" --audit "$work/exclusions.csv"
cmp "$work/junctions.ikj" assets/perth/junctions.ikj
```

### Promenades le long des bretelles

Le [second contrôle](../../tools/perth_walks.py) concerne les boucles de marche qui longent les routes. Sur les 3 200 boucles initiales, 43 se trouvaient à plus de 12 m de toute autre rue ou chemin cartographié, à moins de 15 m d’une voie rapide en surface sur tout le trajet et à moins de 12 m sur plus de 70 % des échantillons. Le contrôle laisse les promenades parallèles cartographiées en place. La classification reste une approximation du lieu réel.

Les 201 personnages concernés empruntent désormais 98 boucles plus courtes choisies parmi 612 possibilités sur le terrain du jeu. Les remplaçantes restent à plus de 18 m des voies rapides, à moins de 8 m d’une autre rue ou d’un chemin, à plus de 3 m des traversées et des autres boucles. La distance minimale de 3,5 m est mesurée par rapport à l’axe des trajectoires des véhicules. Les secteurs aménagés à la main sont exclus. Les 3 157 parcours conservés gardent leurs indices, leur géométrie et leur horaire. Le fichier contient au total 3 255 boucles et 14 662 personnages répartis sur la carte. Seul un sous-ensemble est affiché autour de la caméra.

Le [tableau des remplacements](../../tools/perth_walks.csv) fixe les choix sans recalcul géographique à l’exécution. Il est publié sous [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/), © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright). Les deux premières colonnes de coordonnées désignent le premier point du parcours remplacé. Une ligne sans ancien identifiant ajoute une boucle en fin de liste pour conserver le nombre de passants. Les positions sont exprimées en mètres dans le repère du jeu.

Pour vérifier les parcours indépendamment des voitures, utiliser l’environnement de [mobilier.md](mobilier.md) avec NumPy, SciPy et contourpy. La variable `PERTH_PBF` doit désigner le fichier de référence. La commande sans `--pbf` ni `--audit` recharge directement le tableau livré. Elle fonctionne sans osmium ni Shapely.

```sh
work=$(mktemp -d)
c++ -std=c++20 -O3 -Isrc $(pkg-config --cflags sdl3 freetype2 libpng json-c) \
    tools/paris_traffic_probe.cpp -o "$work/probe" -lz -pthread -lglm -lpng16 -lturbojpeg
python3 -B tools/perth_walks.py --probe "$work/probe" --pbf "$PERTH_PBF" \
    --audit "$work/perth_walks.csv" --out "$work/walks.ikt"
cmp "$work/perth_walks.csv" tools/perth_walks.csv
cmp "$work/walks.ikt" assets/perth/walks.ikt
```

## Reproduction

Les fichiers distribués ont été produits avec Eclipse SUMO 1.29.0. Les programmes [sumo et netconvert](https://sumo.dlr.de/docs/Installing/index.html) servent uniquement à la régénération. Exemple pour un environnement Python isolé, depuis la racine du dépôt.

```sh
work=$(mktemp -d)
python3 -m venv "$work/env"
"$work/env/bin/python" -m pip install --only-binary=:all: eclipse-sumo==1.29.0 sumo-data==1.29.0
python3 -B tools/sumo_traffic.py --out "$work/calc" --bin "$work/env/bin"
cmp "$work/calc/paris/queues.ikq" assets/paris/queues.ikq
cmp "$work/calc/perth/queues.ikq" assets/perth/queues.ikq
```

Le dossier de chaque ville contient le réseau, les feux, les véhicules, les journaux d’exécution, les traces et le détail des approches dans `approaches.json`. Le script refuse de remplacer un dossier de ville existant.

## Contrôles sur CPU

```sh
cmake --build build --target ikaros_clearance deuche_test sumo_queue_test
ctest --test-dir build -R '^(traffic_rules|sumo_queue|deuche)$' --output-on-failure
PYTHONPATH=tools:tests python3 -B -m unittest test_sumo_traffic test_traffic_freeways
build/ikaros_clearance assets/paris/traffic.ikt assets/paris/junctions.ikj 64 --cycle
build/ikaros_clearance assets/perth/traffic.ikt assets/perth/junctions.ikj 64 --cycle
build/deuche_test --sweep
```

Le contrôle sur 128 s vérifie 8 192 instants par ville, y compris les traversées de retour. Il compare les véhicules régulés avec leurs voisins, les poteaux et les piétons des traversées au même instant. Aucune intersection fautive détectée sur ce parcours. Les instants sont échantillonnés et ce contrôle ne constitue pas une garantie pour toute interaction possible.

La 2 CV reste une rencontre occasionnelle à Paris. Son horaire a été recalé sur le nouveau trafic sans changer son circuit de 9,026 km en 21 min 20 s. Sur dix décalages de départ à 480 Hz, 6 144 000 positions vérifiées, aucun feu rouge franchi, une marge minimale de 0,478 m avec les véhicules et de 0,741 m avec les piétons contrôlés.
