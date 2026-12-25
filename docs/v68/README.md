# IKAROS 0.23 · Phase 5 · Rendez-vous en ville

Sur le parvis des Halles, le guide s’immobilise alors que deux personnes marchent encore. Il se retourne. La dernière personne le rejoint, puis le groupe repart. À Murray Street, le livreur à pied les dépasse avant de consulter l’adresse sur son téléphone.

Cette phase de la version locale concerne quatre scènes pilotes à Paris et Perth. Le moteur, les commandes de vol et la simulation à 480 Hz restent en place. Les trajectoires, les contacts et les mouvements sont communs aux rendus Vulkan et OpenGL.

## Où regarder

Les temps sont ceux de la scène depuis son lancement. Les réglages de météo fixe et d’heure influencent la fréquentation. Au redécollage, l’horloge de la rue peut déjà avoir avancé.

| Lieu | Instant indicatif | Ce qu’on peut observer |
|---|---:|---|
| Paris · gare de l’Est | 11 à 13 s | Un voyageur longe la rame et s’arrête au seuil du hall. Deux autres voies ont leur propre horaire. |
| Paris · parvis des Halles | 39 à 46 s | Le guide attend et se tourne vers la personne qui s’est attardée. |
| Paris · fontaine des Innocents | 13 à 21 s | Le client longe la terrasse, passe à côté de la chaise, s’assoit et porte sa tasse aux lèvres. |
| Perth · Murray Street | 44 à 48 s | Le livreur au sac isotherme passe à côté des visiteurs. Il vérifie son téléphone entre 62 et 75 s. |
| Perth · Elizabeth Quay | 3 à 7 s sous la pluie | Le client rejoint l’abri le plus proche. Par temps sec, il s’assoit vers 13 s à l’autre bout de la rangée et boit vers 24 s. |
| Perth · promenade ouest | 32 à 39 s | Le guide rassemble son groupe avant de reprendre sa visite. |

## Trois travaux intégrés

- Les [destinations et rendez-vous](destinations.md) utilisent les horaires des trains et des promenades. Les trois parcours de sortie s’arrêtent côté quai, à environ 1,15 m de la façade du hall fermé. Le rapprochement des groupes s’applique aux six circuits de visiteurs. Le dépassement du livreur reste propre à Murray Street.
- Les [trajets vers les terrasses](navigation.md) viennent de deux zones de 10 × 18 m. Recast et DetourCrowd ont servi à tester les cheminements et des croisements hors ligne. Le jeu suit les points validés et conserve les derniers parcours disponibles si une nouvelle génération échoue. Il garde ses propres règles pour les carrefours, les portières et les files.
- Les [gestes de proximité](gestes.md) exploitent des mouvements originaux échantillonnés avec ozz-animation. Une seule pose détermine les appuis, le regard, la prise de la tasse et les volumes de contact. La géométrie se simplifie avec la distance.

Les deux bibliothèques de préparation sont facultatives. Les points et les courbes nécessaires au jeu sont dans le dépôt. La compilation normale ne télécharge rien pour ces fonctions.

## Comment une personne choisit sa place

À chaque terrasse pilote, les deux sièges extérieurs ont un accès depuis le même point de rendez-vous local. En journée, quand tous les groupes du quartier sont présents, un habitué occupe la place la plus proche. Le nouveau client rejoint l’autre siège. Quand la pluie est sélectionnée pour tout le vol, il prend le chemin le plus court jusqu’au parasol. Quand les deux sièges sont libres par temps sec, il alterne ses visites. Le retour suit le même couloir en sens inverse. La tasse reste sur sa soucoupe durant les déplacements.

Une averse passagère en météo variable conserve la décision prise au départ. Le [calcul du trajet](../../src/terrace_arrivals.hpp) utilise le temps de la scène. Un retour en arrière et un changement de niveau de détail ne changent ni l’identité du client ni la place réservée. La liaison depuis le parvis des Halles sur 181 m reste hors du périmètre. Le client arrive par l’allée de la fontaine, au voisinage immédiat de la terrasse.

## Contrôles sur processeur

Le [test des huit situations](../../tests/street_intentions.cpp) observe chaque scène pendant 120 s par temps sec puis sous la pluie, toutes les 100 ms, extrémités comprises. Il compare le résultat séquentiel avec huit fils indépendants. Les positions, orientations, mains, têtes, vitesses, états d’assise et destinations sont comparés à chaque échantillon. Le test vérifie également les contacts de la tête et de la tasse ainsi que la continuité d’une visite sous une météo changeante. Le [test des angles de vue](../../tests/street_views.cpp) vérifie que les personnes visées entrent dans le cadre et que le décor laisse la ligne de vue libre.

| Secteur | Personnes au sec / sous la pluie | Poses identiques au sec / sous la pluie |
|---|---:|---:|
| Gare de l’Est | 32 / 32 | 38 432 / 38 432 |
| Les Halles et les Innocents | 17 / 16 | 20 417 / 19 216 |
| Murray Street | 18 / 9 | 21 618 / 10 809 |
| Elizabeth Quay | 14 / 8 | 16 814 / 9 608 |

Les **175 346 poses** couvrent les groupes suivis et les trois tables de chaque terrasse pilote. Le premier relevé portait sur toutes les tables à moins de 250 m. Les totaux ne mesurent donc pas une variation de population. Les tests de foule, de portes et d’appuis utilisent aussi des fréquences plus élevées. Ces résultats décrivent la simulation sur processeur.

Le contrôle des gestes à trois distances retrouve les mêmes 14 412 maillages en série et sur huit fils. Les vérifications facultatives avec AddressSanitizer et UndefinedBehaviorSanitizer ont réussi sur les chemins et les gestes. La détection des fuites par LeakSanitizer ne fonctionnait pas dans la session de contrôle et reste à vérifier séparément.

Après la configuration de CMake, ces commandes lancent les neuf tests ciblés depuis la racine du jeu sans ouvrir de fenêtre.

~~~sh
cmake --build build --parallel 5 --target city_walks_test voyageurs_test crowd_test \
  actor_contacts_test actor_replay_test terrace_paths_test gestures_test street_intentions_test street_views_test
ctest --test-dir build --output-on-failure -R '^(city_walks|voyageurs|crowd|actor_contacts|actor_replay|terrace_paths|gestures|street_intentions|street_views)$'
~~~

## Contrôle à l’écran

En profil Moyen dynamique, la campagne affiche les [six plans de rue](../../src/gpu/street_views.hpp) après le dernier intervalle chronométré de chaque trajet urbain. La caméra observe la rue sans déclencher de réaction au drone. Ces plans de détail sont présentés en définition native et ne comptent ni dans le vol FPV de 30 secondes ni dans les séries des quatre caméras. Le lac sert de témoin sans scène piétonne supplémentaire.

### Résultats du 24 décembre 2026

La session Codex du ThinkPad a vérifié **AMD Radeon 780M Graphics (RADV PHOENIX)** à l’ouverture et à la fermeture de chaque contexte Vulkan. Les quatre rapports confirment ce périphérique. Les essais ont utilisé le plein écran Wayland à 1 920 × 1 200, le profil Moyen dynamique, la météo variable, le TAA, le MSAA 4× et une limite de 60 i/s. La scène et les reflets restent à 100 % pendant toutes les mesures. Le niveau de détail est adaptatif.

| Trajet | Images | Moyenne | P99 phase 4 | P99 phase 5 | Maximum phase 5 | Images > 20,83 ms |
|---|---:|---:|---:|---:|---:|---:|
| Rivoli | 1 800 | 59,97 i/s | 16,698 ms | 16,702 ms | 17,14 ms | 0 |
| Seine | 1 800 | 59,97 i/s | 16,738 ms | 16,745 ms | 18,13 ms | 0 |
| Perth | 1 800 | 59,98 i/s | 16,687 ms | 16,692 ms | 17,01 ms | 0 |
| Lac alpin | 1 800 | 59,98 i/s | 16,695 ms | 16,694 ms | 17,29 ms | 0 |

Le P99 correspond au temps sous lequel se situent 99 % des intervalles entre deux images. Ces intervalles sont relevés côté processeur, attente du limiteur comprise. L’écart de P99 avec la fin de la phase 4 reste inférieur à 0,01 ms par trajet. Un seul passage par trajet ne permet pas de conclure à un gain ou à une perte durable.

Les dix portions surveillées restent sous 16,75 ms. Sur la Seine, la plus haute valeur des cinq fenêtres est de 16,73 ms autour de 24,95 s. À Perth, le passage à hauteur de rue autour de 26 s reste sous 16,75 ms. Les 16 séries de caméras complètent les 7 200 images de vol avec 4 800 images, dont aucune au-delà de 20,83 ms. Les huit captures de détail montrent la sortie de quai, le groupe, les trois étapes aux Innocents, le détour à Murray Street et les deux tables d’Elizabeth Quay.

Les 85 tests du jeu, les 116 tests Python et les 35 validations hors ligne de programmes Vulkan ont réussi. Les images et les traces du relais sont conservées localement dans `captures/phase5-023` et `runs`.

[Feuille de route des phases 4 à 8](../v66/feuille-de-route.md) · [Contrôle précédent de fluidité](../v67/regularite.md)
