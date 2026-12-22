# IKAROS 0.21 · Phase 3 · Feux et priorités

[Observer un passage à Paris et à Perth](priorites.html) dans un navigateur local. La vue de dessus permet de revoir le freinage, l’attente et le redémarrage. Elle utilise les positions du jeu sur 16 secondes, échantillonnées sur processeur. Les bâtiments et les voies hors de la traversée ne sont pas représentés.

En vol libre, choisis **17 · Rivoli · Tuileries** à Paris. Longe la rue de Rivoli sur environ 125 m en direction du Louvre. À Perth, pars de **03 · Terrasse Est** et vole environ 150 m vers le nord, légèrement à l’ouest. Regarde les feux stop de la deuxième voiture lorsque la première attend au passage.

## Couverture

| Aménagement simulé | Paris | Perth |
| --- | ---: | ---: |
| Carrefour à feux alternés | 82 | 5 |
| Cédez-le-passage | 34 | 22 |
| Passage piéton avec feux | 181 | 408 |
| Passage piéton sans feux | 68 | 202 |
| **Total des emplacements** | **365** | **637** |
| Circuits dont l’allure est adaptée | 447 sur 821 | 656 sur 2 872 |
| Véhicules sur ces circuits | 4 748 sur 8 789 | 6 979 sur 15 435 |

Le [générateur](../../tools/traffic_controls.py) cherche des intersections et des entrées en virage au même niveau. Il écarte les ponts, les files parallèles et les emplacements où les files d’attente, les poteaux ou les piétons gêneraient le passage. Il réserve chaque circuit à un seul aménagement. Deux approches du même circuit peuvent desservir une traversée. Les panneaux se placent à droite à Paris et à gauche à Perth.

Les emplacements, les priorités et les horaires sont simulés. Ils ne constituent pas un relevé de la signalisation réelle. À Perth, de nombreux circuits contournent un îlot ou font demi-tour sur une même voie. Les traversées piétonnes y sont plus nombreuses que les carrefours entre deux flux. Les autres circuits conservent leurs horaires précédents. Le secteur du ponton d’Elizabeth Quay est piéton dans cette carte.

## Comportement des conducteurs

- **File d’attente** · Le véhicule qui suit tient compte de la progression du premier avec un décalage de 1,55 s. La réserve à l’arrêt comprend une carrosserie de 4,48 m et 2 m de marge, convertis en temps au point le plus lent de l’approche.
- **Feux** · Les deux voies d’un carrefour reçoivent le vert à huit secondes d’intervalle. L’orange dure 1,4 s. Les deux voies passent au rouge avant l’ouverture de la suivante. L’arrêt et la reprise de vitesse se font sur trois secondes chacun. Le premier conducteur attend 0,35 s après le vert avant de repartir.
- **Priorité entre véhicules** · La voie principale garde son allure. La voie secondaire évalue l’heure de passage de la voiture prioritaire et ralentit en amont. L’écart mesuré au point de conflit va de 3,16 à 3,75 s à Paris et de 3,36 à 3,75 s à Perth, avec un échantillonnage à 64 Hz.
- **Priorité aux piétons** · Le temps de traversée dépend de la largeur. La voiture reste à l’arrêt jusqu’à 0,62 s après l’arrivée sur le bord opposé. Le piéton se retourne, attend puis repart dans l’autre sens. Les promeneurs des trottoirs conservent leurs destinations autonomes.

Le [calcul des mouvements](../../src/traffic_rules.hpp) part de l’heure de la scène. Les [positions des véhicules](../../src/paris_traffic.hpp), les roues, les feux stop, les contacts, le son et les [feux de circulation](../../src/traffic_signs.hpp) suivent la même horloge en vol et en relecture. Le programme peut relire un instant sans rejouer les images précédentes. Les arrivées sont périodiques et n’incluent ni accidents routiers ni déviations improvisées.

## Contrôles sur processeur

| Mesure | Paris | Perth |
| --- | ---: | ---: |
| Arrêts complets suivis d’une reprise | 413 | 970 |
| Approches avec réaction du conducteur suivant | 389 | 968 |
| Positions de piétons vérifiées dans les deux sens | 32 370 | 79 300 |
| Positions au sol vérifiées à 97 points par passage | 24 153 | 59 170 |
| Écart maximal entre les pieds et le sol interpolé | 2,60 cm | 0,73 cm |
| Déplacements de véhicules suivis à 16 Hz | 2 249 984 | 3 951 360 |
| Déplacement maximal sur 1/16 s | 83,5 cm | 95,0 cm |

Le [test des règles](../../tests/traffic_rules.cpp) contrôle aussi les phases incompatibles, les priorités, l’immobilité des roues, les feux stop, les vitesses de contact et le redémarrage. Le [balayage complet](../../tests/gpu_traffic.cpp) suit les véhicules sur 16 s et compare les carrosseries à 64 Hz. Aucun saut ni chevauchement n’a été observé aux instants testés. Les contrôles ne constituent pas une garantie pour tous les angles de prise de vue.

La trajectoire CPU de référence des 9 480 images freestyle reste identique octet par octet. Les 52 tests CTest et 46 tests Python passent.

```sh
cmake --build build --parallel 5 --target traffic_rules_test gpu_traffic_test
build/traffic_rules_test
build/gpu_traffic_test --sweep
```

Pour reconstruire les emplacements à partir des cartes installées avec NumPy, SciPy et un compilateur C++20, utiliser la commande suivante. Le [contrôle de dégagement](../../tools/traffic_clearance.cpp) emploie les mouvements du jeu. Une seconde génération a reproduit les deux fichiers à l’octet près. Les commandes écrivent les résultats à part pour permettre la comparaison.

```sh
python3 tools/traffic_controls.py --output .work/controle-carrefours
cmp assets/paris/junctions.ikj .work/controle-carrefours/paris/junctions.ikj
cmp assets/perth/junctions.ikj .work/controle-carrefours/perth/junctions.ikj
```

## Vols sur Radeon 780M

Une passe par trajet sur le ThinkPad sous Wayland et Vulkan, en 1 920 × 1 200, profil Moyen dynamique, météo variable, TAA, MSAA 4× et limite à 60 images/s. Le [tableau des mesures](vulkan.csv) compare chaque trajet de 1 800 images au [contrôle précédent](../v46/README.md), effectué avec le même profil. Les temps comprennent l’attente du limiteur.

| Trajet | Images/s avant | Images/s après | P99 après | Maximum avant | Maximum après |
| --- | ---: | ---: | ---: | ---: | ---: |
| Rivoli | 59,99 | 59,99 | 16,68 ms | 16,77 ms | 16,75 ms |
| Seine | 59,99 | 59,99 | 16,68 ms | 16,92 ms | 16,73 ms |
| Elizabeth Quay | 59,98 | 59,98 | 16,69 ms | 19,72 ms | 20,46 ms |
| Lac alpin | 59,99 | 59,99 | 16,68 ms | 16,79 ms | 17,08 ms |

Les 7 200 images de cette passe restent sous 20,83 ms, avec la scène et les reflets à 100 % de résolution. À Perth, le temps de calcul dépasse 16,67 ms sur trois images. Le temps de calcul médian augmente de 0,23 ms à Rivoli, de 0,10 ms sur la Seine et de 0,19 ms à Perth sur ces deux passes. Une seule passe par version, avec le limiteur, ne permet pas de mesurer le débit maximal ni d’attribuer ces écarts à une cause précise.

Le [relais du ThinkPad](../v16/relais-780m.md) a vérifié le périphérique Vulkan sélectionné, AMD Radeon 780M Graphics (RADV PHOENIX), avant et après chaque vol. Les demandes sont `d6f7238a489f5f076d85fe53` pour Paris et `13017a9da81be5b74511dda9` pour Perth et le lac. Le lac sert de témoin sans trafic routier. Les programmes de rendu OpenGL ont été compilés et leurs shaders vérifiés hors ligne. Les vols mesurés concernent Vulkan.
