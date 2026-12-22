# IKAROS 0.21 · Phase 6 · De Rivoli aux berges du lac

Choisis **Vol libre**, **Vulkan** et le profil **Moyen** dans le lanceur de la version de développement. Les scènes urbaines demandent la ville animée. Les réglages de vol et les commandes restent inchangés.

## Où regarder

| Départ | Repère et comportement |
|---|---|
| Paris · 17 · Rivoli · Tuileries | Longe la piste côté jardin. Les vélos ralentissent à des endroits différents et gardent leurs distances. La terrasse est à environ 82 m du départ en direction du Louvre. |
| Perth · 1 · Elizabeth Quay | Depuis le ponton, remonte environ 78 m vers le nord. Trois parasols abritent les tables du quai. |
| Paris et Perth | Observe un passage sans feu pendant au moins une minute. Un piéton peut rester sur le trottoir et laisser passer une voiture. Lorsqu’il traverse, il peut tourner la tête vers le conducteur et lever la main. |
| Lac alpin | Survole à moins d’un mètre les herbes qui bordent le lac. Désactive **Vent et rafales** pour isoler l’effet des rotors. Une inclinaison décale la zone de souffle. |

## Ce qui change

- **Cyclistes.** Les [58 vélos](../../src/street_motion.hpp) restent sur la piste relevée à Rivoli. Le rythme, le lieu du ralentissement éventuel et son intensité changent selon le cycliste et le trajet. Le suivant anticipe ce ralentissement. Les virages restent progressifs. Au passage du drone, le haut du corps s’écarte, les mains et les pieds gardent leurs appuis. [Dessin](../../src/paris_cycles.hpp) et [contacts](../../src/street_contacts.hpp) suivent la même pose. La phase 6 ne crée pas de réseau cyclable à Perth.
- **Traversées.** Aux 68 passages sans feu de Paris et 202 de Perth, le piéton laisse libre un créneau sur quatre, décalé selon le lieu. Le [même calcul](../../src/traffic_rules.hpp) pilote le piéton, la première voiture et la suivante. Aux 589 traversées avec feux, les règles de signalisation restent en vigueur. [Les regards et les gestes](../../src/paris_traffic.hpp) dépendent de la présence et du freinage des voitures à proximité. Les trajectoires peuvent être recalculées à tout instant pour une relecture.
- **Terrasses.** Chaque site compte trois tables, six chaises et six clients. Chaque duo alterne prise de parole, écoute et pauses pour boire. Les [positions relevées et les volumes du mobilier](../../src/terrace.hpp) sont partagés avec le [dessin](../../src/terrace_render.hpp). Le drone peut toucher le plateau, le pied, les sièges, le parasol et les personnes. Les corps restent représentés par des volumes simplifiés.
- **Végétation.** Le [calcul commun à Vulkan et OpenGL](../../src/vegetation.hpp) tient compte du vent, de la vitesse, du régime moteur et de l’orientation du drone. Le souffle se disperse sur quatre mètres le long de l’axe des rotors et s’arrête au sol, après un crash ou moteurs arrêtés. Les extrémités des herbes, des feuillages et des branches se déplacent. Au lac, les 39 042 brins se courbent en deux segments. La [base](../../src/alpine.hpp) suit chaque triangle du relief affiché. Les racines restent fixes. Cette déformation visuelle ne déplace pas les volumes de collision et ne modifie pas la physique de vol.

## Contrôles sur CPU

Après une compilation complète en mode Release, depuis la racine du dépôt, ces commandes testent la simulation et les géométries sans ouvrir de contexte graphique.

```sh
ctest --test-dir build --output-on-failure --parallel 4
python3 -B -m unittest discover -s tests -p 'test_*.py'
build/gpu_traffic_test --sweep
build/crowd_test --sweep
```

| Contrôle | Résultat observé |
|---|---|
| [Vélos](../../tests/gpu_cycles.cpp) et [impacts](../../tests/actor_contacts.cpp) | 464 contacts aux coudes et 464 passages témoins libres. Plus de 2,7 m d’écart le long du circuit sur les positions échantillonnées. |
| [Traversées](../../tests/traffic_rules.cpp) | 446 680 positions sur huit créneaux par traversée. Aucune entrée dans le volume de sécurité testé autour des véhicules. |
| [Deux terrasses et souffle](../../tests/phase6.cpp) | 486 sondes de sol, 3 840 poses assises, 58 esquives. Contrôles du vent coupé, de l’inclinaison, de la poussée et de l’arrêt des moteurs. |
| [Circulation](../../tests/gpu_traffic.cpp) et [foule](../../tests/crowd.cpp) | 6 201 344 positions successives de véhicules et 556 000 positions de marcheurs. Comparaison des géométries en calcul séquentiel et parallèle. |
| Suites de tests | 53 tests CTest et 46 tests Python réussis. Les quatre programmes de sommets Vulkan modifiés passent la validation SPIR-V. Les trois programmes OpenGL concernés passent la vérification de syntaxe hors ligne. |

Les [comptages détaillés](controles.txt) proviennent des tests de cette phase. Ces vérifications sur CPU ne mesurent pas la cadence du rendu.

## Mesures Vulkan sur Radeon 780M

La session Codex du ThinkPad a exécuté les vols avec le [relais local](../v16/relais-780m.md). Le programme a vérifié la carte au démarrage et à la fin de chaque trajet. Les six rapports confirment **AMD Radeon 780M Graphics (RADV PHOENIX)**, pilote RADV, sous Wayland. Chaque série comprend un passage de 30 secondes par trajet, 1 920 × 1 200, profil Moyen, ville animée, météo variable, TAA, MSAA 4× et limite à 60 images/s.

| Série | Vol | Moyenne (i/s) | 1 % bas (i/s) | P99 (ms) | Max (ms) | Travail médian (ms) | Images > 20,83 ms |
|---|---|---:|---:|---:|---:|---:|---:|
| A | Paris · Rivoli | 59,99 | 59,89 | 16,68 | 16,74 | 12,24 | 0 / 1800 |
| A | Paris · Seine | 59,99 | 59,78 | 16,69 | 16,99 | 11,76 | 0 / 1800 |
| A | Perth | 59,98 | 58,34 | 16,68 | 21,42 | 11,67 | 1 / 1800 |
| A | Lac alpin | 59,99 | 59,81 | 16,68 | 16,99 | 11,43 | 0 / 1800 |
| B | Perth | 59,98 | 58,61 | 16,68 | 20,74 | 11,53 | 0 / 1800 |
| B | Lac alpin | 59,99 | 59,93 | 16,68 | 16,74 | 11,57 | 0 / 1800 |

La scène et les reflets restent à 100 % de résolution sur les six passages. Le 1 % bas est calculé sur les images les plus lentes. Le P99 est le temps que 99 % des images ne dépassent pas. Le travail médian correspond au délai observé côté processeur jusqu’à la fin du rendu, hors limiteur. Les temps de trame incluent l’attente du limiteur.

La série **A** couvre les quatre trajets. La série **B** concerne les deux trajets touchés par les dernières retouches. La caméra de contrôle de Perth passe sous le feuillage qui bloquait la vue. Au lac, les brins fins et articulés remplacent les grandes faces triangulaires. La scène de Paris reste celle de la série A. Un seul passage par configuration renseigne sur ces vols et ne suffit pas à démontrer un gain de performance.

À Perth, les deux traces ont leur image la plus lente au même instant, à 26,003 s, lorsque le [trajet de démonstration](../../src/city_routes.hpp) bascule vers le survol des rues. L’image 1 560 prend 21,42 ms dans A et 20,74 ms dans B. Elle prenait 20,46 ms dans la [trace de la phase 3](../v47/vulkan.csv). Le délai observé est surtout concentré dans l’attente de fin du rendu. Le [correctif de Perth](perth.md) détaille les mesures prises ensuite à cet endroit et les nouveaux parcours du pont.

Les [données des six passages](vulkan.csv) conservent les références des rapports et des demandes. Le [protocole de capture](../../src/gpu/main.cpp) ajoute après chronométrage les deux poses de chaque terrasse, deux états du passage sans feu, un cycliste et les trois états de l’herbe du lac. Ces dernières vues gardent le même instant et le même cadrage, avec le drone à 76 cm du sol. On compare le calme, le vent seul et les rotors seuls à 11 500 tr/min. Les mesures matérielles portent sur Vulkan.
