# IKAROS 0.21 en développement · Les passants à Paris et Perth

Dans le lanceur, choisis **Vol libre**, **Vulkan** et le profil **Moyen**. À Paris, pars du **Louvre (10)** et longe la cour Napoléon à hauteur de piéton. Observe un duo sur une ligne droite et suis-le dans un virage. Le départ **Rivoli · Tuileries (17)** mène aux arcades. À Perth, regarde les passants depuis la passerelle d’**Elizabeth Quay (1)**. Le profil Moyen affiche désormais les détails du visage à moins de 12 m. Le profil Élevé conserve son seuil de 22 m.

Depuis la racine du projet, chacune de ces commandes ouvre un départ différent.

```sh
./jouer.sh --sdl-gpu --paris 10 --medium
./jouer.sh --sdl-gpu --paris 17 --medium
./jouer.sh --sdl-gpu --perth 1 --medium
```

## Comportements

- Les marcheurs seuls changent de rythme, dévient légèrement dans la largeur disponible et peuvent s’arrêter de 0,96 à 2,56 s. Certains regardent de côté ou consultent leur téléphone. Les deux pieds se posent sur la pente pendant une pause.
- Sur les promenades assez larges, des duos partagent une allure, tournent la tête et font des gestes. Ils se décalent l’un derrière l’autre à l’approche du virage. Chaque personne ou duo possède ses propres points de demi-tour dans la zone praticable.
- Les circuits de Paris et des quais de Perth restent dans des bandes mesurées sur la carte. Le passage près du mobilier à l’est du quai conserve sa ligne. Dans les autres rues de Perth, les variations de rythme rejoignent la trajectoire prévue à chaque limite de segment de 24 s. Le tracé de ces rues est inchangé.
- Le temps de simulation et l’identité du passant déterminent sa pose. Les contacts du drone et le dessin partagent les mêmes positions et articulations. Un changement de caméra, de qualité ou une relecture ne relance pas le comportement.

Les itinéraires restent locaux. Il n’y a pas encore de choix de destination à travers la ville ni d’évitement entre groupes.

## Travail du processeur

Sur une machine avec au moins quatre processeurs logiques, deux fils de calcul persistants peuvent préparer la même image. L’un construit les passants des circuits principaux de Paris ou du front de mer de Perth. L’autre garde les véhicules, les cyclistes, les autres piétons et l’environnement. Un seul instant de simulation est en cours de préparation. Les deux calculs se terminent avant toute réutilisation des données.

Le second fil reste au repos au lac et loin des circuits concernés. Si sa création échoue, le premier assure les deux tâches. Le moteur OpenGL reçoit une géométrie assemblée. Le moteur Vulkan transfère les deux parties dans l’ordre du dessin, en décalant les indices de la seconde partie. Il n’ajoute aucun appel de dessin.

## Contrôles sur processeur

Le test `crowd` vérifie les arrêts, la diversité des trajectoires, la continuité de la vitesse, le passage d’une carte à l’autre et la concordance des sommets et indices entre le calcul séquentiel, le calcul parallèle et les données préparées pour Vulkan. Il vérifie aussi que le pantalon reste à l’intérieur de l’ourlet sur un pas en avant et un pas en arrière aux trois niveaux de détail.

Le contrôle étendu interroge le relief et les obstacles à 2 000 instants espacés de 175 ms sur les 234 marcheurs des circuits parisiens et les 44 marcheurs des quais de Perth. Il ne couvre pas les autres rues de Perth.

| Circuits | Positions contrôlées | Écart maximal au sol | Distance minimale entre centres | Positions à l’arrêt |
| --- | ---: | ---: | ---: | ---: |
| Paris | 468 000 | 1,79 cm | 77 cm | 19 091 |
| Quais de Perth | 88 000 | 0,97 cm | 84 cm | 3 783 |

Le contrôle n’a rencontré aucun obstacle dans les volumes sondés. Les positions à l’arrêt représentent 4,1 % des observations, dont 7 494 avec un téléphone en main. Un arrêt de deux secondes compte pour plusieurs observations. Ces mesures décrivent les circuits échantillonnés pendant 349,825 s.

Pour reproduire les contrôles depuis la racine du projet avec les cartes installées, utiliser une compilation Release.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 5 --target crowd_test
ctest --test-dir build -R '^crowd$' --output-on-failure
build/crowd_test --sweep
build/crowd_test --serial
build/crowd_test --parallel
```

Les deux dernières commandes impriment pour chaque vue la médiane, le 95e centile et le 99e centile en microsecondes, puis le nombre moyen de sommets. Le chronomètre va de la soumission des tâches à la disponibilité de la géométrie assemblée. Les deux modes produisent le même contenu. Ce test n’inclut ni transfert vers la carte graphique, ni rendu, ni attente du limiteur.

### Résultats CPU du 21 décembre 2026

Sur le Ryzen 7 PRO 8840HS, chaque vue fixe utilise le niveau de détail 2. On laisse passer 100 images, puis on chronomètre 800 images entre les temps de simulation 12 et 41 s. La pluie commence à mi-parcours. On alterne quatre séries par configuration. Le tableau donne la médiane des quatre médianes de chaque vue, arrondie à la microseconde. Le [relevé par série](cpu.csv) inclut les centiles et la géométrie produite.

| Vue | 0.20 RC1 | 0.21 en série | 0.21 automatique | Écart entre les deux modes 0.21 |
| --- | ---: | ---: | ---: | ---: |
| Rue de Rivoli | 763 µs | 899 µs | 782 µs | −13,1 % |
| Tour Eiffel | 299 µs | 365 µs | 298 µs | −18,2 % |
| Elizabeth Quay | 175 µs | 226 µs | 188 µs | −17,0 % |
| Louvre | 367 µs | 461 µs | 359 µs | −22,1 % |
| Seine | 79 µs | 81 µs | 82 µs | +1,2 % |

La 0.20 fournit un repère avec son ancien contenu. Seules les deux colonnes 0.21 isolent l’effet du parallélisme. Sur la Seine, le second fil reste au repos. Rivoli reste la vue la plus coûteuse. Son 99e centile atteint 1,14 ms en mode automatique contre 0,93 ms sur la 0.20. Une baisse du temps médian ne garantit donc pas une baisse des pics.

La trace du vol freestyle Paris et Perth contient les mêmes 9 480 échantillons que la référence 0.20. La comparaison porte sur les positions, les vitesses, l’attitude et les commandes enregistrées sur processeur.

## Vols de contrôle sur Radeon 780M

Le simulateur a contrôlé le périphérique Vulkan au démarrage puis à la fin de chaque vol. Les rapports indiquent tous `AMD Radeon 780M Graphics (RADV PHOENIX)`, pilote `radv`, sous Wayland. Les deux versions utilisent SDL GPU, le profil Moyen dynamique, la météo variable, le MSAA 4×, le filtre temporel et une limite de 60 images/s en 1 920 × 1 200. La synchronisation verticale est désactivée.

Chaque version effectue un passage par trajet. Le 99e centile et le maximum correspondent aux intervalles entre les images, attente du limiteur comprise. Une seule série plafonnée permet de vérifier la fluidité sur ces parcours. Elle ne permet pas de déduire le débit maximal ou le temps de calcul de la puce graphique. Les [relevés des deux versions](vulkan.csv) donnent aussi les durées de travail hors limiteur et les échelles de rendu.

| Trajet | Images/s 0.20 | Images/s 0.21 | P99 0.21 | Maximum 0.20 | Maximum 0.21 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Paris · Rivoli | 59,99 | 59,99 | 16,69 ms | 16,96 ms | 16,77 ms |
| Paris · Seine | 59,99 | 59,99 | 16,68 ms | 16,83 ms | 16,97 ms |
| Perth · Elizabeth Quay | 59,99 | 59,98 | 16,68 ms | 18,35 ms | 19,63 ms |
| Lac alpin | 59,99 | 59,99 | 16,68 ms | 16,75 ms | 17,09 ms |

Les 7 200 images de la 0.21 sont restées sous le seuil de 20,83 ms, soit 48 images/s. Les contrôles visuels à hauteur des passants se déroulent après le chronométrage. Les captures portent le suffixe `-passants.png`. On y voit un arrêt sous les arcades à Rivoli, un duo devant la pyramide du Louvre et une traversée de la passerelle à Perth.

Les mesures restent dans les archives locales du relais. Les identifiants permettent de retrouver les résultats.

| Version | Paris | Perth et lac |
| --- | --- | --- |
| 0.20 RC1 | `df5e1cabe897862360dbd356` | `8eb39bbb5becb596232edcb2` |
| 0.21 dev | `5aa4a78c67651f7cd1192b14` | `e394e1901954f2b9fe8151d5` |
