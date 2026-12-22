# IKAROS 0.21 · Phases 4 et 5 · Cyclistes et calcul parallèle à Rivoli

Pour retrouver la piste cyclable, choisir **Vol libre → Paris → 17 · Rivoli · Tuileries** en Vulkan, profil Moyen. Laisser la ville animée active. Suivre la piste du côté du jardin en caméra FPV.

## Phase 4 · Contacts du drone

Le calcul des contacts représentait les bras du cycliste par un volume central. À hauteur du coude, le drone pouvait empiéter sur le bras visible sans toucher ce volume. Le [dessin](../../src/paris_cycles.hpp) et la [physique](../../src/street_contacts.hpp) calculent maintenant les articulations à partir de la [même pose](../../src/cycle_pose.hpp), de la distance parcourue et de l’identité du cycliste. Les pieds suivent les deux manivelles opposées. Les points de contact tiennent compte de la pente.

La physique garde des formes simples pour le cadre, le guidon et les membres. Les roues restent des disques pleins au niveau des rayons. Les ombres sont exclues. La physique ne dépend ni de la caméra ni du niveau de détail.

### Diagnostic reproduit sur CPU

Les sondes utilisent les 58 vélos à 0, 7,999, 8 et 48,51 secondes. Le drone à plat a une portée horizontale de 19,7 cm et verticale de 7,9 cm. Pour les contrôles latéraux, son centre est à 1,16 m de haut et 18,7 cm en avant du milieu du vélo. On compare la présence de sommets du modèle dans le volume du drone à la réponse du simulateur.

| Position du drone | Contacts attendus | Avant | Après |
|---|---:|---:|---:|
| Au centre, à 1 m de haut | 232 | 232 | 232 |
| À 40 cm de l’axe, côté gauche et côté droit | 464 | 0 | 464 |
| À 60 cm de l’axe, côté témoin | 0 sur 232 | 0 | 0 |

Le [test de géométrie](../../tests/gpu_cycles.cpp) vérifie aussi le second côté à 60 cm. Le [test de physique](../../tests/actor_contacts.cpp) couvre les mains, les coudes, les genoux, les pieds et les pédales, un passage à 24 m/s, l’espace libre au-dessus de la roue arrière et la désactivation des cyclistes. Ces contrôles s’exécutent sans contexte graphique.

## Phase 5 · Préparation des scènes

Le [moteur d’animation](../../src/paris_life.hpp) répartit chaque instant entre une tâche principale pour la circulation et le décor, jusqu’à deux groupes de circuits piétons et jusqu’à deux groupes de cyclistes. Le nombre de fils disponibles est plafonné à cinq sur le Ryzen 7 PRO 8840HS. Le jeu réduit ce plafond sur les machines plus petites et conserve les fils déjà créés si le système refuse un fil supplémentaire. Au lac, un seul fil prépare la scène.

Chaque tâche dispose de ses propres listes de sommets et d’indices. Leur ordre est fixe, y compris pour les objets transparents. Le jeu attend la fin de toutes les tâches avant de réutiliser les listes. OpenGL reçoit un maillage assemblé. [Vulkan](../../src/gpu/actors.hpp) copie les parties dans le même tampon de transfert et conserve un seul appel de dessin pour cette géométrie.

Le [test de foule](../../tests/crowd.cpp) compare les sommets et indices octet par octet avec le calcul séquentiel. Il contrôle également les véhicules proches, les sillages, les précipitations et les compteurs lors de changements de carte, de qualité, d’heure et de mode de jeu.

### Reproduire les contrôles CPU

```sh
cmake --build build --parallel 5 --target actor_contacts_test gpu_cycles_test crowd_test
ctest --test-dir build -R '^(actor_contacts|gpu_cycles|crowd)$' --output-on-failure
build/crowd_test --stream-two
build/crowd_test --stream
```

Les deux dernières commandes préparent les données destinées à Vulkan sans les envoyer au GPU. Chaque ligne donne la vue, la médiane, le 95e et le 99e centile en microsecondes, le nombre moyen de sommets, le nombre moyen de tâches et le rapport entre temps CPU cumulé du processus et temps écoulé. Ce dernier mesure le parallélisme moyen pendant le test. Il ne permet pas d’identifier les cœurs physiques utilisés.

### Résultats CPU sur Ryzen 7 PRO 8840HS

Les [huit séries](cpu.csv) comparent le même exécutable Release avec un plafond de deux fils (A) puis le réglage automatique (B), dans l’ordre ABBA BAAB. Chaque vue commence par 100 instants de chauffe. Les vues fixes utilisent le détail élevé sur 800 instants, avec de la pluie sur la deuxième moitié. Le trajet FPV utilise le détail moyen fixe, les 1 800 positions du parcours de 30 secondes et sa météo variable. Les poses de caméra sont préparées avant le chronométrage. On mesure le délai entre la soumission du travail et la disponibilité de la géométrie.

Les durées ci-dessous sont les médianes de quatre séries par mode, en microsecondes. Le 99e centile (P99) indique la limite en dessous de laquelle se trouvent environ 99 % des temps observés.

| Vue | Médiane A | Médiane B | Écart | P99 A | P99 B |
|---|---:|---:|---:|---:|---:|
| Rivoli en vol FPV | 272,9 | 196,0 | −28,2 % | 531,4 | 321,8 |
| Rivoli en vue fixe | 523,7 | 209,6 | −60,0 % | 733,9 | 291,2 |
| Tour Eiffel | 260,9 | 140,1 | −46,3 % | 350,7 | 213,5 |
| Louvre | 307,2 | 198,2 | −35,5 % | 426,3 | 241,0 |
| Elizabeth Quay | 172,6 | 140,3 | −18,7 % | 240,0 | 180,2 |
| Seine | 93,0 | 92,6 | −0,5 % | 120,7 | 152,9 |

Sur le trajet de Rivoli, le nombre moyen de tâches passe de 2 à 3,78 et le rapport temps CPU sur temps écoulé de 1,50 à 2,37. Le gain de 28,2 % porte uniquement sur la préparation des acteurs. Dans la vue fixe sur la Seine, les deux modes utilisent un seul fil. L’écart médian est trop faible pour conclure et le P99 est plus élevé dans la série automatique.

Les 52 tests CTest et 46 tests Python passent. ThreadSanitizer ne signale aucun conflit pendant le test de foule. Le balayage étendu contrôle 468 000 positions piétonnes à Paris et 88 000 à Perth. La trace CPU du vol freestyle de 9 480 images reste identique octet par octet à celle du binaire précédent.

## Vols sur la Radeon 780M

Le 22 décembre 2026, le [relais du ThinkPad](../v16/relais-780m.md) a validé une passe de 30 secondes par trajet en 1 920 × 1 200 sous Wayland et Vulkan, profil Moyen dynamique, météo variable, TAA, MSAA 4× et limite à 60 images/s. Le jeu a contrôlé le périphérique Vulkan sélectionné au démarrage et en fin de parcours. Les deux rapports identifient la carte **AMD Radeon 780M Graphics (RADV PHOENIX)** et le pilote RADV.

| Trajet | Images | FPS moyens | 1 % bas | P99 | Maximum | Images au-delà de 20,83 ms |
|---|---:|---:|---:|---:|---:|---:|
| Rivoli | 1 800 | 59,99 | 59,87 | 16,68 ms | 16,78 ms | 0 |
| Seine | 1 800 | 59,99 | 59,70 | 16,69 ms | 17,19 ms | 0 |

La scène et les reflets restent à 100 % de résolution sur les deux vols. À Rivoli, les quatre contrôles de caméra de 300 images chacun restent également sous 20,83 ms. La vue de référence par temps clair est identique octet par octet à celle de la phase 3. Le trajet automatique survole la piste cyclable. Les contacts rapprochés sont testés séparément sur CPU.

Les [relevés Vulkan](vulkan.csv) séparent la [phase 3](../v47/README.md) et la version actuelle. À Rivoli, la médiane avant l’attente finale passe de 1,65 à 1,31 ms et celle de l’attente de 10,57 à 10,90 ms. Le travail médian hors limiteur reste voisin de 12,2 ms. Sur la Seine, ce travail passe de 11,38 à 11,80 ms et dépasse 16,67 ms sur une image. Avec une passe par version et un plafond à 60 images/s, ces chiffres ne permettent pas de conclure à un changement du débit maximal.
