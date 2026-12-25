# IKAROS 0.23 · Trains et métros à Paris

Les cinq grandes gares déjà modélisées accueillent douze trains en mouvement et quatorze rames stationnées. Quatre métros circulent aussi sur les deux sections aériennes jouables. Chaque convoi reste sur sa propre paire de rails. Les [voyageurs](voyageurs.md) suivent les arrivées et les départs.

| Lieu | Trains en mouvement | Métros | Rames stationnées | À observer |
|---|---:|---:|---:|---|
| Gare du Nord | 3 | 0 | 3 | Cabines profilées et portes sous la grande verrière |
| Gare de l’Est | 3 | 0 | 4 | Approches décalées entre les marquises |
| Saint-Lazare | 2 | 0 | 3 | Voies obliques et alignement des trains sur les quais |
| Montparnasse | 2 | 0 | 2 | Départs sous la dalle du jardin Atlantique |
| Austerlitz | 2 | 2 | 2 | Croisement à deux hauteurs sous la nef |
| Bastille | 0 | 2 | 0 | Rotation des caisses sur le viaduc courbe |

La carte montre le passage de la [ligne 5 à Austerlitz](https://www.bonjour-ratp.fr/lignes-metro/ligne-5/) et celui de la [ligne 1 à Bastille](https://www.bonjour-ratp.fr/lignes-metro/ligne-1/). Sur le tablier d’Austerlitz, les portes restent fermées car la section modélisée ne comporte pas de quai d’embarquement. Les passages souterrains sont hors du périmètre.

## Ce qui est simulé

- Les [repères des gares](../../tools/paris_reperes.json) et les [quais de la carte](../../tools/paris_quais.py) fournissent les axes et les niveaux. Une rame de Saint-Lazare occupe la paire de rails voisine pour éviter les poteaux de la charpente qui traversaient l’ancien modèle.
- Les [mouvements](../../src/rail.hpp) suivent le temps de simulation. Une manœuvre comprend un arrêt, l’ouverture des portes côté quai, leur fermeture, une accélération et un freinage. Au bout du segment, la rame change de sens après une pause. Les deux bogies déterminent l’orientation de chaque voiture, notamment à [Bastille](../../tools/paris_arsenal.py).
- Les horaires, les livrées et la longueur des rames sont adaptés au jeu. Les manœuvres restent dans les emprises vérifiées, sans trajet intergare ni raccord fictif entre deux quartiers. Le périmètre ferroviaire de cette phase est Paris.
- Les [modèles](../../src/rail_render.hpp) partagent leurs géométries entre les voitures et les portes coulissantes. Deux niveaux de détail sont disponibles pour chaque modèle. Les feux changent de sens, les afficheurs montrent la gare ou la ligne et un marchepied se déploie à l’arrêt. Le profil de la cabine, les ouvertures et la vitesse des impacts sont calculés avec la même pose que le rendu.

## Marquises de la gare de l’Est

L’ancienne toiture laissait 140 triangles de zinc au-dessus des quais. Le [correctif hors ligne](../../tools/rail_canopies.py) retire les 121 fragments indépendants de la dernière passe de toiture. Les six lots concernés conservent leurs identifiants. Leurs douze triangles utiles restent dans l’ordre et à leurs coordonnées d’origine. Les 41 autres lots sont inchangés.

Le bloc 13520 est remplacé par `toits.ikh`. Sa taille d’origine reste indispensable pour relire la chaîne d’archives. Le [chargeur](../../src/station_trains.hpp) écarte les 19 fragments réintroduits lors de cette passe et conserve les huit triangles des bâtiments voisins. Le traitement utilise le bloc déjà décompressé, sans nouvelle lecture au lancement.

Pour reproduire la correction après la génération de `est.ikh`, partir du fichier de référence du [manifeste initial](../../tools/paris_toits/original.sha256) et utiliser une nouvelle destination. L’outil refuse une source déjà corrigée et une destination existante.

```sh
python3 tools/rail_canopies.py /chemin/initial/est.ikh /chemin/sortie/est.ikh
```

## Contrôles sur processeur

```sh
cmake --build build --target rail_test
ctest --test-dir build -R '^rail$' --output-on-failure
PYTHONPATH="$PWD/tools" python3 -B -m unittest discover -s tests -p 'test_rail_canopies.py'
```

Le [test de circulation](../../tests/rail.cpp) contrôle les cycles et leur relecture, les ouvertures, les flancs, le toit, les vitesses de collision et les deux niveaux de détail. Il compare 295 320 points de gabarit et 19 688 appuis de bogies à la carte chargée. Les modèles occupent ensemble 1 024 592 octets de sommets et d’indices sur la compilation Linux contrôlée. La mémoire résidente et la fluidité demandent une mesure matérielle distincte.

Le [test des marquises](../../tests/test_rail_canopies.py) compare les triangles conservés à ceux du relevé initial, vérifie les limites des lots et contrôle la compatibilité avec `toits.ikh`.
