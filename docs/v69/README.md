# IKAROS 0.23 · Phase 6 · Des carrefours reliés

Sur le boulevard de Sébastopol, huit voitures tiennent entre les deux feux. Quand la huitième s’arrête, la suivante patiente avant la traversée. Observez la tête de la file au passage au vert, puis la dernière voiture. Les départs se propagent le long de la rue. À Perth, le même principe s’applique dans les deux sens de Walcott Street, en conduite à gauche.

Ce sont **deux circuits pilotes**. Le tracé vient des routes du jeu. La demande, les vitesses de circulation et les horaires des feux sont des scénarios synthétiques. Ils ne décrivent ni les comptages ni la signalisation réelle de ces rues.

## Voir les changements

Le lancement habituel utilise l’heure de pointe. L’horloge de la circulation avance indépendamment des changements de lumière. Les temps ci-dessous donnent des repères depuis le début de la scène en pointe.

| Ville et lieu | Horloge | À observer |
|---|---:|---|
| Paris · boulevard de Sébastopol | 34 à 40 s | La file remplit la section de 64,71 m entre les lignes d’arrêt. Les conducteurs repartent successivement. |
| Paris · voie cyclable | 58 à 60 s | Un cycliste passe sur le boulevard pendant qu’un piéton traverse la rue latérale. |
| Perth · Walcott Street, côté Venn et Learoyd | 44 à 47 s | Le piéton s’engage après la fermeture des deux sens de circulation. |
| Perth · vers Woodroyd Street | 54 à 61 s | Les files se forment en sens opposé sur 124,62 et 122,62 m. Le vert à la sortie libère de la place. |

Pour choisir un scénario depuis les sources, lancer une seule des commandes suivantes à la racine du jeu.

```sh
./jouer.sh
IKAROS_TRAFFIC=calm ./jouer.sh
IKAROS_TRAFFIC=local ./jouer.sh
```

Le choix vaut pour tout le lancement. `peak` est le mode par défaut, `calm` réduit la circulation et `local` rétablit les règles indépendantes antérieures sur ces axes. Pour rejouer un vol à l’identique, conserver le même scénario. La 2 CV reste une rencontre occasionnelle sur son propre parcours parisien de 9,026 km.

## Résultats sur les circuits

| Scénario | Voitures sur la boucle | Période des feux | Tour d’une voiture | File maximale par sens | Arrêt le plus long | Lignes franchies |
|---|---:|---:|---:|---:|---:|---:|
| Paris calme | 5 | 64 s | 64 s | 1 | 18,68 s | 10 |
| Paris pointe | 11 | 96 s | 96 s | 8 | 28,68 s | 22 |
| Perth calme | 12 | 64 s | 128 s | 1 et 1 | 9,80 s | 48 |
| Perth pointe | 36 | 128 s | 256 s | 16 et 16 | 37,80 s | 144 |

Le [contrôle sur processeur](../../tests/corridors.cpp) à 480 Hz suit chaque conducteur sur un tour, raccord inclus. Il compte comme arrêt une vitesse inférieure à 2,5 % de la vitesse libre locale. Les **224 franchissements** se font sans entrée au rouge. Aucun chevauchement n’a été détecté entre les voitures de chaque circuit et les autres usagers testés. Les marges minimales entre les enveloppes des voitures en pointe sont de 1,35 m à Paris et 1,27 m à Perth.

Les deux piétons par circuit sont suivis sur deux périodes de feux pour couvrir les changements de sens. Les contrôles portent aussi sur les roues, les feux de freinage, les contacts avec le drone et les véhicules qui devraient être visibles depuis une caméra fixe et une caméra FPV virtuelle. Le contrôle de visibilité interroge les données du moteur à 60 Hz. Les mesures de fluidité sur matériel graphique se font séparément.

Les trajectoires témoins de la rue de Sèvres et de Burwood Street sont identiques au mode local aux 256 instants comparés par scénario. Les exclusions des voies rapides de Perth sont conservées. Les dix départs de la 2 CV passent le contrôle sur 6 144 000 positions sans franchissement au rouge.

## De SUMO au jeu

1. [L’exporteur](../../tools/sumo_corridors.py) mesure les distances sur le tracé existant et vérifie que les deux sites appartiennent à la même boucle. Il recale les pieds des feux, les traversées et les cheminements sur le relief du jeu. Le carrefour indépendant du circuit parisien 435 est replacé avant le passage de la voie cyclable. Sur le circuit 379 de Perth, les deux directions partagent chaque traversée.
2. Eclipse SUMO 1.29.0 simule huit périodes par scénario, par pas de 0,1 s. La demande et le décalage entre les feux sont fixés à la préparation. Un second créneau d’entrée en pointe laisse le temps à la sortie de libérer de la place. Les téléportations sont désactivées. Toute collision signalée interrompt la génération.
3. Les [positions et vitesses FCD](https://sumo.dlr.de/docs/Simulation/Output/FCDOutput.html) et les [états des feux](https://sumo.dlr.de/docs/Simulation/Output/Traffic_Lights.html) permettent de contrôler le raccord des trois dernières périodes. L’exporteur refuse une entrée au rouge, un arrêt sur le passage, une capacité dépassée pendant la fermeture aval ou un tour incomplet. À Perth les deux groupes de conducteurs échangent leurs positions après une période. Il faut deux périodes pour retrouver chaque conducteur à son point de départ.
4. Le [lecteur](../../src/traffic_corridor.hpp) interpole les positions des conducteurs sur les courbes des cartes. Les roues, les feux de freinage, le rendu et les volumes de collision utilisent la même horloge. Les piétons attendent au moins trois secondes après la fermeture de toutes les approches et finissent au moins une seconde avant leur réouverture. Leurs détours sur le trottoir s’appuient sur les préférences de la [phase 5](../v68/README.md).
5. Les deux fichiers `corridor.ikc` totalisent 274 900 octets. Ils contiennent les positions, les états des feux et le profil du sol. Le jeu fonctionne hors ligne avec ses propres données. Il ne lance aucun processus SUMO. Les feux suivent le programme précalculé, sans adaptation en direct à des véhicules ajoutés pendant le vol.

Le chargement contrôle la taille, le format, la somme de contrôle et la correspondance avec les routes et carrefours via les [profils locaux](../v66/sumo.md). Si les données du circuit sont absentes ou incompatibles, les deux feux et les trajectoires associées sont écartés ensemble. Les autres axes conservent leurs règles. Les 413 approches de Paris et 937 de Perth sont le nombre d’enregistrements de la base locale, pas le nombre de nouveaux feux.

## Reproduire les données

Utiliser Python avec NumPy et SciPy, un compilateur C++20, les dépendances de compilation du jeu et les exécutables `sumo` et `netconvert` 1.29.0 dans le chemin de recherche. Pour un autre emplacement, ajouter `--bin /chemin/vers/bin` à l’appel de l’exporteur. Les commandes écrivent dans un répertoire neuf et comparent les deux résultats aux fichiers livrés.

```sh
work=$(mktemp -d)
c++ -std=c++20 -O3 -Isrc $(pkg-config --cflags sdl3 freetype2 libpng json-c) \
    tools/paris_traffic_probe.cpp -o "$work/probe" -lz -pthread -lglm -lpng16 -lturbojpeg
python3 -B tools/sumo_corridors.py --out "$work/out" --probe "$work/probe"
cmp "$work/out/paris/corridor.ikc" assets/paris/corridor.ikc
cmp "$work/out/perth/corridor.ikc" assets/perth/corridor.ikc
```

Le fichier `results.json` de chaque ville contient les capacités et temps de saturation issus de SUMO. L’exporteur utilise un seuil de 0,15 m/s pour son propre décompte. Le tableau ci-dessus utilise le contrôle du moteur. Chaque dossier de scénario conserve le réseau, les commandes de feux, les trajectoires et le relevé de collisions.

Pour contrôler les comportements à partir d’une compilation de développement avec les tests activés, lancer depuis la racine du dépôt les commandes ci-dessous. Les deux essais rapides de CTest utilisent 24 Hz. L’option `--sweep` passe à 480 Hz pour les contacts.

```sh
ctest --test-dir build -R '^(corridors|corridors_calm|traffic_rules|sumo_queue|street_views)$' --output-on-failure
IKAROS_TRAFFIC=calm build/corridors_test --sweep
IKAROS_TRAFFIC=peak build/corridors_test --sweep
build/deuche_test --sweep
python3 -B -m unittest discover -s tests -p test_sumo_corridors.py
```

## Sources cartographiques

Données dérivées des cartes du jeu, © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Les repères du boulevard incluent les nœuds 25554525 et 25207379 et la piste entre 6369010758 et 6369010757. Sur Walcott Street, les jonctions retenues correspondent aux nœuds 1835773884 et 1835780838. Les notices de [Paris](../../assets/paris/NOTICE.txt) et de [Perth](../../assets/perth/NOTICE.txt) précisent les autres sources. Les temps de traversée et le placement de la signalisation sont propres à la simulation.
