# IKAROS 0.23 · Du quai au hall et retrouvailles en ville

## Repères en vol

Ces instants utilisent l’horloge de la scène, en mode Soleil, au départ d’une nouvelle simulation. L’horloge peut différer du temps de vol affiché après un redécollage. Un passage du drone à proximité peut interrompre un geste.

| Lieu | Instant | À observer |
|---|---:|---|
| Gare de l’Est | 11 à 13,11 s | Le voyageur 69793 longe la rame régionale et gagne le bout du quai. |
| Elizabeth Quay ouest | 32 à 39 s | Le dernier visiteur s’arrête. Le guide attend et se tourne vers lui au moment des retrouvailles. |
| Parvis des Halles | 39 à 46 s | Le groupe s’étire sous la Canopée. Le dernier visiteur rejoint les deux autres à l’arrêt. |
| Murray Street | 27 à 48 s | Le livreur à pied portant un sac isotherme se décale vers le centre de la rue et dépasse les quatre visiteurs. |
| Murray Street | 62 à 94 s | Le livreur consulte son téléphone. Les visiteurs le dépassent à leur tour et il retrouve son trajet habituel. |

## Gare de l’Est

Sur chacune des trois voies de service, un voyageur de la voiture de tête continue jusqu’à la sortie du quai. La [trajectoire](../../src/voyageurs.hpp) utilise la position de la porte, le sens de la rame et les [horaires du service](../../src/rail.hpp). Le voyageur repart assez tôt pour retrouver sa place dans la file et laisser descendre l’autre personne avant de remonter.

| Identifiant | Distance le long du quai | Arrivée | Départ vers la rame |
|---|---:|---:|---:|
| 69793 | 10,53 m | 13,11 s | 78,19 s |
| 70635 | 10,53 m | 32,96 s | 99,06 s |
| 70230 | 12,55 m | 72,77 s | 126,70 s |

**Limite du décor.** La [façade vitrée du hall](../../tools/paris_gares.py) est fermée dans le maillage. Le trajet s’arrête sur le quai, à 1,15 m de cette façade. Les couloirs et la sortie sur rue restent à modéliser.

## Promenades

Sur les six [circuits de visiteurs](../../src/city_walks_paths.hpp), le dernier membre peut faire une pause en amont d’un arrêt prévu. Le guide se tourne vers lui pendant sa propre attente. Le groupe reprend progressivement son espacement. Le [calcul de la marche](../../src/pedestrian.hpp) partage l’instant et la durée de l’arrêt entre ces personnes.

À Murray Street, le premier livreur utilise le trajet du premier groupe, qui reste présent sous la pluie. Les deux itinéraires partagent un point de rendez-vous pour le dépassement. Si les visiteurs traversent sans s’arrêter, le livreur les dépasse près de l’adresse centrale. Le détour emprunte une bande vérifiée sur les deux sens du circuit. La [simulation](../../src/city_walks.hpp) calcule la vitesse latérale et l’orientation du sac pour les contacts. Cette manœuvre est planifiée sur ce parcours. Les autres rues et le dépôt d’un colis restent hors de cet essai.

La météo fixe peut réduire le nombre de groupes en plein air. Lors d’une averse en météo variable, les personnes déjà présentes gardent leur identité et leur trajet. Les [trajets vers les terrasses](navigation.md) utilisent leurs propres points de passage.

## Contrôles sur processeur

Le [test des promenades](../../tests/city_walks.cpp) rejoue 120 secondes au dixième de seconde, au sec puis sous la pluie. Il compare une lecture chronologique sur un fil et une lecture en ordre inverse répartie sur huit fils avec une caméra locale. Il vérifie les identités, les poses, la vitesse, les contacts corporels et le sac. La distance minimale entre les centres des personnages suivis atteint 1,191 m aux Halles, 1,137 m à Elizabeth Quay et 1,155 m à Murray Street, pour les deux météos.

Les contrôles du sol et du mobilier couvrent 12 006 points à Paris et 32 700 à Perth, dont 14 514 dans le nouveau passage. Le [test des voyageurs](../../tests/voyageurs.cpp) suit les 140 personnes de toutes les gares sur deux périodes de service et vérifie aussi le retour vers la file après chaque trajet au hall. Ces contrôles ne mesurent pas la cadence graphique.

```sh
ctest --test-dir build --output-on-failure -R '^(city_walks|voyageurs|crowd|actor_contacts|actor_replay)$'
```
