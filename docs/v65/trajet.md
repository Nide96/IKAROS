# IKAROS 0.23 · La 2 CV dans Paris

Une seule 2 CV tricolore circule dans Paris. Son parcours de **9,025 km en 21 min 20 s** passe par Rivoli, la Concorde, les Champs-Élysées, l’Arc de triomphe, le boulevard Haussmann, la Madeleine et l’Opéra. Elle continue son trajet hors champ et peut être croisée en vol libre. La livrée s’inspire d’une photo prise depuis une terrasse parisienne. Le modèle a été dessiné pour le jeu. La photo et les plaques visibles dans la rue ne sont pas distribuées.

Le vol libre choisit un des dix décalages de départ à l’ouverture du jeu. Tous sont espacés de 128 secondes pour conserver les priorités aux passages piétons. Le décalage reste identique pendant la partie, y compris si le drone s’éloigne. Les tests et les séquences de référence conservent une horloge fixe pour pouvoir être reproduits.

## Comment le parcours est construit

Le [tracé source](../../tools/paris_deuche.json) réunit 154 tronçons orientés de la [BD TOPO® V3](https://www.data.gouv.fr/datasets/bd-topo-r), en Lambert-93. © IGN, décembre 2026, [Licence Ouverte 2.0](https://www.etalab.gouv.fr/licence-ouverte-open-licence/). La [notice de Paris](../../assets/paris/NOTICE.txt) détaille les sources du relief. Le parcours et les horaires sont conçus pour le jeu. Certaines rues, dont Rivoli, ont des restrictions de circulation en ville.

Le [générateur](../../tools/paris_deuche.py) reprend le placement sur voie du [trafic de Paris](../../tools/paris_traffic.py), adoucit les raccords et relève la chaussée de la carte. Le retour par la place de l’Opéra évite un véhicule arrivant de face dans la rue de la Michodière. Les 18 050 positions espacées d’environ 50 cm forment une boucle de 9 024,76 m en plan. Le [jeu](../../src/deuche_route.hpp) les interpole entre deux positions et incline la voiture en fonction du relief entre les essieux distants de 2,40 m.

## Vérification hors ligne

Depuis la racine du dépôt, avec les fichiers de Paris et un dossier de compilation déjà configuré, on peut recalculer la géométrie et les horaires sans accès réseau. Le générateur utilise Python, NumPy, SciPy, un compilateur C++20, GLM et zlib. L’option `--check-ign` compare aussi le tracé au cache complet des tronçons IGN si celui-ci est disponible.

```sh
work=$(mktemp -d)
python3 tools/paris_deuche.py --output "$work/route.csv"
cmake --build build --target ikaros_deuche deuche_test
build/ikaros_deuche "$work/route.csv" "$work/candidate.ikv"
cmp "$work/candidate.ikv" assets/paris/deuche.ikv
python3 -m unittest discover -s tests -p test_paris_deuche.py
ctest --test-dir build --output-on-failure -R '^deuche$'
build/deuche_test --sweep
```

Le CSV contient les coordonnées `x,y,z` du pivot à 80 cm du sol. Le [calculateur d’horaires](../../tools/deuche_schedule.cpp) cherche les vitesses et les attentes possibles en tenant compte des feux, des autres véhicules et des passages piétons. Il crée un fichier distinct que `cmp` compare au [fichier du jeu](../../assets/paris/deuche.ikv). Le [test Python](../../tests/test_paris_deuche.py) vérifie que la boucle publiée suit le relevé, passe par Rivoli et fait le tour de l’Arc. Le [test C++](../../tests/deuche.cpp) suit la voiture en mouvement pendant un tour complet.

Avec `--sweep`, le test parcourt les dix départs à 480 Hz, soit 6 144 000 positions en mouvement et à l’arrêt. À chaque départ, la voiture passe quatre feux sans en franchir un au rouge. Les enveloppes de collision conservent au moins 47 cm avec les autres véhicules et 74 cm avec les piétons aux passages protégés. La vitesse culmine à 8 m/s et l’accélération à 2 m/s². La distance parcourue en trois dimensions est de 9 025,83 m. Ces résultats valent pour les flux actuels du simulateur.

Sur cette carte, 72 200 positions de la voiture donnent 938 600 contrôles de dégagement sur le décor. Aucun obstacle détecté, y compris parmi les 4 565 véhicules garés et 447 panneaux ou feux contrôlés. L’écart vertical maximal au centre de la voie atteint 6 mm. Les roues suivent le tangage du châssis, sans suspension indépendante dans les dévers. Sur 288 800 contacts théoriques, l’écart absolu au sol reste sous 1,81 cm dans 95 % des cas et atteint 5,24 cm au maximum. Ces contrôles échantillonnés sur CPU portent sur la carte actuelle.
