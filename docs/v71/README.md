# IKAROS 0.23 · Les défis chrono de Paris et Perth

Dans **Vol**, choisis le moteur **Auto**, **Vulkan** ou **OpenGL**, puis **Paris** ou **Perth** et **Défis chrono**. Choisis le parcours puis ton **Fantôme**. Le jeu propose ton record personnel par défaut. Tu peux aussi voler seul ou suivre un vol importé. En [phase 9](../v72/README.md), les cinq courses et leurs chronos sont partagés entre les deux moteurs. Sur PC, Auto privilégie Vulkan si disponible.

## Battre un temps

Tous les départs se font en stationnaire, en Sport FPV et sans vent. Le passage de la porte turquoise déclenche le chrono. Les trois portes dorées terminent chacune un secteur. Attendre au départ ne coûte rien. Le fantôme suit le temps écoulé depuis la première porte. Il n’a aucun effet sur le drone, la circulation ou les obstacles.

| Carte et départ | Parcours | Bronze | Argent | Or |
| --- | --- | ---: | ---: | ---: |
| Paris 17 | Arcades de Rivoli | 12,9 s | 8,9 s | 7,2 s |
| Paris 01 | Rase-mottes à Iéna | 14,5 s | 10,1 s | 8,2 s |
| Paris 20 | Percée de l’Étoile | 17,4 s | 12,1 s | 9,9 s |
| Perth 01 | Passe du Quay | 13,0 s | 9,0 s | 7,4 s |
| Perth 04 | Slalom de la Swan | 25,8 s | 18,0 s | 15,0 s |

Le temps est comparé à la milliseconde. L’égalité donne la médaille. Le record correspond à un seul vol complet. Chacun des trois meilleurs secteurs peut provenir d’un autre vol complet.

- **R** reprend le secteur en cours. Les reprises et les vols assistés restent hors classement et ne peuvent pas servir de fantômes partagés.
- **Entrée** au bilan relance une tentative complète. **F4** permet de quitter le défi ou de l’ouvrir depuis un départ urbain.
- En OpenGL, **J** ouvre la Blackbox depuis le bilan et **N** permet de refaire le défi sélectionné. En Vulkan, le bilan propose directement l’export du fantôme. Pour consulter une relecture, passe par **Outils → Blackbox**.

## Échanger un vol

1. Une fois le parcours terminé sans assistance, utilise **E** ou **R1 / RB** au bilan Vulkan. Tu peux aussi sélectionner un vol éligible dans la Blackbox OpenGL et choisir **Exporter .ikg**. Le fichier se trouve dans `runs/partage/`.
2. Dépose le fichier `.ikg` sur la fenêtre du lanceur. Il sélectionne la ville, le parcours et le fantôme importé. Cette opération remplace la référence importée de ce parcours.
3. Reviens à **Record personnel** pour te mesurer à ton meilleur temps, ou à **Désactivé** pour masquer la trajectoire de référence.

Le jeu conserve les records dans `local/defis/` et les références reçues dans `local/fantomes/`. Chaque nom distingue le parcours, sa révision et les conditions du défi. Un import ne rapporte aucune médaille et ne modifie aucun record personnel.

## Vérification

Les [seuils des cinq parcours](../../src/city_trials.hpp) ont été établis avec le contrôleur Sport et le modèle de vol à 480 Hz. Pour chaque parcours, quinze valeurs de commande avant ont été essayées, avec correction d’altitude et de trajectoire à 60 Hz. Les temps de référence à 50 %, 74 % et 94 % ont été arrondis au dixième supérieur. Ce sont des vols simulés de calibration. La difficulté pour les joueurs reste à évaluer en pilotage manuel.

Le [format local](../../src/trial_ghost.hpp) contient la version, le parcours, les temps intermédiaires et les positions et orientations horodatées du drone. Les commandes et chemins locaux restent dans la Blackbox. La lecture vérifie notamment la taille (8 Mio et 36 000 poses au maximum), l’ordre des portes, les intervalles et la cohérence des temps. Elle ne certifie pas l’identité du pilote.

Le [test de transfert](../../tests/trial_times.cpp) refait quinze vols avec le moteur physique, vérifie le passage d’un profil local à un autre et présente au lecteur des fichiers incompatibles, tronqués ou incohérents. Le [test de Rivoli](../../tests/rivoli.cpp) vérifie aussi les reprises de secteur, l’export au clavier et à la manette et la réouverture d’une Blackbox. Ces contrôles s’exécutent sur CPU.

```sh
cmake --build build --target trial_times_test rivoli_test launch_menu_test
ctest --test-dir build -R '^(trial_times|rivoli|launch_menu)$' --output-on-failure
```
