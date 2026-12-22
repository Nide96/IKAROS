# IKAROS 0.21 · Phase 2 · Les piétons réagissent au vol

En **vol libre**, reste quelques secondes près d’un groupe, à hauteur des visages. Regarde les têtes se tourner vers le drone. Reviens en passant plus vite sur le côté. Les passants proches se baissent ou se protègent le visage. En prenant de la hauteur, tu les verras reprendre leur marche.

| Départ | Où regarder |
| --- | --- |
| Paris · Louvre (10) | Suis les duos dans la cour Napoléon. Compare les gestes du premier groupe à ceux des personnes qui s’éloignent. |
| Paris · Rivoli (17) | Sous les arcades, observe un marcheur s’arrêter et le suivant ralentir. Compare un passage sous la galerie à un vol au-dessus du toit. |
| Perth · Elizabeth Quay (1) | Sur la passerelle, suis les personnes qui se croisent puis garde le même cap à basse hauteur. |

Depuis la racine du jeu, lance le départ choisi avec une de ces commandes.

```sh
./jouer.sh --sdl-gpu --paris 10 --medium
./jouer.sh --sdl-gpu --paris 17 --medium
./jouer.sh --sdl-gpu --perth 1 --medium
```

## Les choix des passants

- **Destination.** À chaque tronçon, une personne ou un duo choisit une des trois haltes du parcours ou continue sans s’arrêter. Les choix varient au fil des tours. Si le groupe de devant prévoit une halte au même endroit et risque de l’occuper à l’arrivée, le suivant peut en choisir une autre. Le point de demi-tour varie selon la place disponible, jusqu’à cinq mètres.
- **Évitement.** Sur les circuits parisiens et les quais de Perth, les groupes laissent de l’espace devant eux, ralentissent et repartent progressivement. Les personnes seules se décalent au croisement et rapprochent leurs bras du corps. Les duos restent ensemble et se mettent en file dans les virages.
- **Rues de Perth.** Les 14 662 passants du réseau de rues choisissent une halte ou continuent sur chaque tronçon de 24 secondes. Les trajectoires enregistrées séparent déjà les deux sens. Les passants rentrent l’épaule et limitent le balancement du bras quand quelqu’un arrive en face. Leurs pieds restent sur le tracé existant.
- **Réaction au vol.** La simulation estime à quelle distance le drone va passer de la tête, d’après sa position et sa vitesse relatives. En stationnaire, il attire les regards. Un passage bas et rapide déclenche une réaction plus marquée. L’anticipation, la durée de récupération et le geste dépendent de chaque personne. Certains se baissent, d’autres lèvent un avant-bras. Un parapluie laisse une seule main libre.

Le jeu utilise l’état du drone en vol, indépendamment de la caméra. Le dessin et les contacts partagent les mêmes articulations. Les deux tâches CPU de la [phase 1](../v44/README.md) utilisent le même instant et le même état du vol. Un saut dans le temps ou un changement de point de vue conserve les choix des passants.

Les destinations restent locales aux voies existantes. Les passants ne calculent pas encore de trajet entre deux quartiers. Le test de hauteur sous les arcades évite une réaction à travers leur toit. Les autres façades ne font pas l’objet d’un test de visibilité général.

## Vérifications sur processeur

Le test étendu échantillonne les 234 marcheurs des circuits de Paris et les 44 marcheurs des quais de Perth, à 2 000 instants espacés de 175 ms. Il vérifie le sol, le volume dégagé autour du corps, la distance entre centres et les arrêts. Les décomptes portent sur des positions successives. Une rencontre peut donc compter plusieurs fois.

| Circuits | Positions | Écart maximal au sol | Distance minimale | Arrêt | Ralentissement derrière un groupe | Décalage au croisement |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Paris | 468 000 | 1,98 cm | 68,2 cm | 25 942 | 43 271 | 110 838 |
| Quais de Perth | 88 000 | 0,98 cm | 82,4 cm | 5 594 | 4 209 | 19 065 |

Aucun des volumes sondés n’a rencontré d’obstacle. Sur un joint de la passerelle de Perth, la verticale centrale a touché une face inclinée. Le contrôle accepte ce cas uniquement sur la passerelle, à moins de 8 mm du niveau attendu, si huit sondes à 1 cm autour trouvent toutes une surface praticable à 5 mm près. Cette tolérance concerne le test du sol. Le contrôle des obstacles et les collisions en jeu restent actifs. Les autres rues de Perth sont exclues de ce relevé d’espacement.

Le test séparé des rues de Perth suit les 14 662 passants du réseau à 16 instants espacés de 6,125 s. Sur 234 592 positions, il relève 20 242 arrêts et 27 002 gestes de croisement. Pour 575 de ces gestes, une requête locale de 10 cm retrouve la même personne à la même position, avec la même progression, le même objectif et la même inclinaison qu’en vue globale. Ce contrôle ne mesure pas la distance minimale entre passants dans les rues.

Les tests vérifient aussi les réactions des deux côtés du drone, l’usage de la main libre, les contacts de tête, la continuité sur un tour et l’identité de la géométrie entre les modes séquentiel et parallèle. La trace CPU de référence du vol freestyle Paris et Perth reste identique octet par octet sur 9 480 images.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 5 --target crowd_test gpu_perth_life_test
ctest --test-dir build -R '^(crowd|gpu_perth_life)$' --output-on-failure
build/crowd_test --sweep
build/crowd_test --serial
build/crowd_test --parallel
```

## Coût de préparation de la scène le 21 décembre 2026

Les [séries CPU](cpu.csv) comparent la phase 1 en parallèle, puis la phase 2 sur un ou deux fils de calcul. Chaque configuration passe quatre fois dans un ordre alterné. Pour chaque vue, 100 images de chauffe précèdent 800 mesures réparties entre temps sec et pluie. La préparation va de la soumission des tâches à la disponibilité de la géométrie assemblée. Le drone est inactif dans ce test. Les transferts et le rendu GPU sont exclus.

Les valeurs suivantes sont les médianes de quatre séries, en microsecondes. Les deux dernières colonnes décrivent la phase 2 en parallèle.

| Vue | Phase 1 parallèle | Phase 2 en série | Phase 2 parallèle | P95 | P99 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Rivoli | 750,7 | 876,0 | 691,5 | 890,2 | 1153,9 |
| Eiffel | 295,3 | 357,5 | 279,3 | 325,3 | 421,8 |
| Perth | 184,4 | 215,5 | 183,3 | 204,1 | 249,2 |
| Louvre | 355,7 | 439,2 | 332,3 | 379,2 | 488,3 |
| Seine | 80,5 | 77,6 | 77,1 | 90,5 | 106,8 |

À contenu identique, la préparation parallèle réduit la médiane de 14,9 % à 24,3 % sur les quatre vues avec foule. Sur la Seine, l’écart de 0,6 % est trop faible pour conclure.

La comparaison avec la phase 1 inclut un changement de géométrie et varie d’une série à l’autre. À Rivoli, la [première série](cpu-initial.csv), avant la diversification des gestes, plaçait la phase 2 à 742,5 µs contre 707,9 µs en phase 1. Sur la version finale, le sens de l’écart s’inverse. Ces mesures ne permettent pas d’attribuer un gain ou un surcoût stable aux nouveaux comportements.

## Vols de contrôle sur Radeon 780M

Le [relais du ThinkPad](../v16/relais-780m.md) contrôle le périphérique Vulkan choisi par le jeu à l’ouverture et à la fin de chaque essai. Les [rapports de trame](vulkan.csv) donnent le nom du moteur et le pilote. Chaque trajet dure 1 800 images en profil Moyen dynamique sous Wayland, avec météo variable, TAA, MSAA 4× et limite à 60 images/s. La fenêtre mesure 1 920 × 1 200 pixels. Il s’agit du temps de trame incluant l’attente du limiteur.

| Trajet | Images/s phase 1 | Images/s phase 2 | P99 phase 2 | Maximum phase 1 | Maximum phase 2 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Rivoli | 59,99 | 59,99 | 16,69 ms | 16,77 ms | 16,75 ms |
| Seine | 59,99 | 59,99 | 16,68 ms | 16,97 ms | 16,88 ms |
| Elizabeth Quay | 59,98 | 59,98 | 16,68 ms | 19,63 ms | 20,06 ms |
| Lac alpin | 59,99 | 59,99 | 16,68 ms | 17,09 ms | 16,69 ms |

Sur les 7 200 images de la phase 2, aucune n’a dépassé 20,83 ms. À Perth, quatre images ont demandé plus de 16,67 ms de travail, contre deux en phase 1. Les échelles de rendu de la scène et des reflets sont restées à 100 % sur les quatre vols. Un seul passage par trajet sur chaque version permet de vérifier la tenue de la cible. La limite à 60 images/s empêche d’en déduire le débit maximal.

Les mesures finales correspondent aux demandes `1ea666df7799cf128bfdb986` pour Paris et `a098df31185b77def0c8c59f` pour Perth et le lac. Le premier essai parisien `266c36fc77b85f4c33048f24` a révélé des gestes trop synchronisés dans la cour du Louvre. Les chiffres ci-dessus utilisent la version corrigée.

### Comparer les réactions

Après le chronométrage, le jeu enregistre deux vues de la même scène dans `captures/`. Les fichiers se terminent par `-passants.png` pour le drone éloigné et `-survol.png` pour le passage à 10 m/s. La caméra, le champ de vision et le temps de simulation restent fixes. Le point de vue est celui d’un observateur.

| Vol | Lieu de la capture | Instant simulé |
| --- | --- | ---: |
| Rivoli | Sous les arcades | 2,25 s |
| Seine | Cour du Louvre | 25,375 s |
| Perth | Passerelle d’Elizabeth Quay | 12,5 s |
