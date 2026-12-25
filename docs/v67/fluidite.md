# IKAROS 0.23 · Fluidité à Rivoli et sur la Seine

Le [bilan de la phase 3](../v66/phase-4.md) identifie huit fenêtres parisiennes à revoir. Les six trames au-delà de 20,83 ms de la phase 2 n’ont pas réapparu sur le passage suivant. Deux autres vues ont toutefois atteint 19,33 ms à Rivoli et 20,53 ms sur la Seine. À 28,73 s sur la Seine, le processeur a passé 2,02 ms à préparer les commandes et 18,46 ms dans l’attente finale. Aucun bloc de quartier n’a été chargé directement pendant cette pointe.

## Ce qui coûte du temps

Une série de 884 rendus hors écran a isolé les effets les plus coûteux sur les deux parcours. Chaque comparaison rejoue la même position à la même heure, avec la météo et le niveau de détail enregistrés en phase 3. Elle couvre les six trames de part et d’autre de chaque repère, pour un total de 13 positions par repère. L’ordre des variantes change avec la position puis s’inverse au deuxième passage. Les préparations et les copies d’images sont exclues.

Le temps commence à l’acquisition des commandes et s’arrête quand le processeur a reçu le signal de fin du rendu. Il comprend la préparation, la soumission et l’attente, sans présentation à l’écran ni limiteur. Le banc vérifie **AMD Radeon 780M Graphics**, Vulkan RADV, Wayland, 1 920 × 1 200, scène et miroir à 100 %, MSAA 4× et TAA. Chaque série possède sa propre référence. Les variantes sont réservées au diagnostic.

| Modification temporaire | Paires | Économie médiane par paire | Paires plus rapides |
|---|---:|---:|---:|
| Seine · réutilisation du miroir calculé à la même position | 130 | 7,517 ms | 130 |
| Seine · réutilisation des ombres de cette position | 130 | 0,040 ms | 70 |
| Seine · suppression des précipitations visibles | 130 | −0,039 ms | 61 |
| Seine · suppression des précipitations et de leur effet sur les surfaces | 130 | 0,329 ms | 102 |
| Rivoli · retrait du dessin des acteurs, simulation et ombres conservées | 78 | 0,086 ms | 44 |
| Rivoli · matériau de secours à la place du cache de la galerie | 78 | −0,026 ms | 37 |

Les cinq repères de la Seine se situent à 23,96 s, 24,23 s, 24,95 s, 26,61 s et 28,73 s. Les trois de Rivoli sont à 4,04 s, 24,87 s et 26,32 s. Le temps médian de la référence vaut respectivement 14,37 et 14,30 ms. Sur la Seine, même en ne gardant que les 117 paires sans activité de chargement, l’écart médian associé au miroir atteint 7,48 ms. Cette mesure situe le coût du reflet dans les vues testées. Elle ne permet ni d’attribuer chaque ancienne pointe au miroir ni de prévoir le gain d’une optimisation réelle.

## Calculs évités à l’identique

Le [tri des quartiers](../../src/gpu/city.hpp) calcule directement la projection maximale d’une boîte sur chaque plan du champ de vision. L’ordre des additions reste le même, notamment pour les blocs à la limite du champ. Un essai CPU compare les deux calculs sur une position sur trois des vols de référence, en vue directe et réfléchie, ainsi qu’au recentrage des ombres proches. Les **31 853 296 décisions** coïncident.

| Trajet | Boîtes testées | Temps moyen par boîte avant | Après |
|---|---:|---:|---:|
| Rivoli | 2 257 432 | 7,49 ns | 5,84 ns |
| Seine | 1 823 953 | 6,94 ns | 5,21 ns |
| Perth | 27 771 911 | 5,17 ns | 3,64 ns |

Les temps sont les médianes de six passages CPU compilés avec `-O3`, dans un ordre alterné. Ces chiffres portent sur le calcul de visibilité seul. Le terrain du lac utilise un autre parcours. Le [test de visibilité](../../tests/gpu_city.cpp) contrôle aussi les résultats par comparaison avec les huit sommets de chaque boîte.

Dans le [rendu des sillages](../../src/gpu/river.frag), les deux exponentielles de l’écume sont désormais évitées quand la crête et l’écume valent déjà zéro. Les bornes de la formule restent inchangées, y compris les facteurs spécifiques aux kayaks. Un calcul CPU indépendant vérifie les valeurs limites et les flottants voisins, puis échantillonne une position sur cinq et un rayon tous les 36 pixels par axe.

| Trajet | Couples rayon et sillage potentiellement visibles | Cas sans contribution |
|---|---:|---:|
| Seine | 304 268 | 95,4 % |
| Perth | 599 306 | 96,8 % |
| Lac | 626 354 | 97,0 % |

Sur la Seine, la proportion tombe à 76,0 % entre 23,75 et 28,95 s. Aucun sillage n’était actif à Rivoli. Cette estimation géométrique ignore les masquages fins et l’exécution groupée des pixels sur la carte graphique.

## Jonctions des arcades

À 24 jonctions, les lots voisins de Rivoli dessinaient chacun un pilier pratiquement au même endroit. Le [raccord des piliers](../../src/rivoli_gallery.hpp) attend de retrouver les cinq volumes complets avec leurs matériaux concordants avant de réunir les surfaces. Il conserve la fondation la plus profonde et raccorde la voûte aux coordonnées exactes du pilier retenu. Les archives de ville restent intactes.

Le résultat compte 189 piliers distincts. La correction retire 1 440 triangles en double dans 39 blocs. Le [contrôle de Rivoli](../../tests/rivoli.cpp) retrouve 724 arêtes verticales jointes à la voûte et 32 au bord des 16 débouchés. Les 144 rayons de contrôle des passages restent libres. Voir aussi les [matériaux de la galerie](matieres.md) et le [calcul de la lumière locale](cuisson.md).

## Limiter le reflet aux régions utiles

Sur la Seine, une [grille de 64 × 40 cases](../../src/gpu/reflection.hpp) projette les quatre coins de chaque case sur le plan d’eau. Les cases susceptibles de contenir de l’eau conservent une marge pour le déplacement des vagues, les échantillons de bord et les niveaux de texture. Une [passe de profondeur](../../src/gpu/reflection_mask.vert) masque le reste avant le dessin des quartiers. Le test utilise l’empreinte au sol entière de la case. Une rive hors du relevé reste potentiellement humide.

Quand l’eau se trouve à plus de 450 m, comme aux trois repères de Rivoli, le déplacement par les vagues est déjà nul. Le moteur peut alors resserrer la bande du reflet sans utiliser la grille. Dans les deux cas, le miroir garde sa résolution, ses quatre échantillons et sa mise à jour à chaque image. À moins de 4 m de hauteur, le moteur conserve la bande initiale. Il évite aussi la grille si l’image est trop petite ou si elle masque très peu de pixels. Perth et le lac conservent leur découpe précédente. Le témoin radial de la mesure de la Seine conserve les deux optimisations désactivées.

Le banc hors écran a comparé 832 images par paires à pose, météo et niveau de détail identiques sur les huit repères. Chaque groupe de quatre images comprend le témoin et trois variantes. Les médianes portent sur les écarts entre chaque variante et le témoin de la même pose. Une économie positive indique un temps de travail plus court.

| Trajet et variante retenue | Paires | Économie médiane | Paires plus rapides | Économie au repère le plus lent de la phase 3 |
|---|---:|---:|---:|---:|
| Seine · masque sans tri supplémentaire des blocs | 130 | 1,600 ms | 123 | 1,703 ms à 28,73 s |
| Rivoli · bande seule | 78 | 2,455 ms | 75 | 2,241 ms à 26,32 s |

Aux huit positions centrales, les variantes retenues ont donné les mêmes **18 432 000 pixels RGBA** et les mêmes texels conservés du miroir que leurs témoins. Le tri supplémentaire des blocs derrière le masque économisait moins de temps sur la Seine et a été écarté. L’intégration choisit la stratégie d’après la géométrie visible. Ces gains isolés ne prédisent ni les images par seconde en plein écran ni les variations de charge du reste du vol.

Un contrôle CPU distinct a parcouru 534 poses, dont des plongées et des vols inversés. Sur 4 311 824 rayons, 337 798 croisent une zone potentiellement humide. Les 6 893 877 contrôles des marges passent. Le [test de stabilité](../../tests/gpu_stability.cpp) conserve des cas de régression sur les deux trajets. Une série complémentaire compare les captures avant et après intégration du masque sur les mêmes scènes de la phase 4. Les six images de la Seine et de l’Arc et 18 des 20 vues de Rivoli et des Halles sont identiques. Les deux autres présentent au total cinq pixels modifiés d’un niveau sur 255.

## Essais écartés

Trois prépasses de profondeur ont été essayées séparément dans le miroir. Les 832 rendus hors écran ont conservé les positions, le niveau de détail et le protocole précédents. Écrire d’abord la profondeur du sol sec ajoute 0,51 ms par paire sur la Seine. En ajoutant les volumes opaques secs, le surcoût atteint 0,94 ms. En découpant les volumes à la hauteur de l’eau, il atteint 0,84 ms. À Rivoli, les surcoûts respectifs sont de 0,78, 1,21 et 0,85 ms. Les trois variantes ont été écartées.

Les résultats hors écran restent distincts des mesures en vol. Pour suivre la fluidité réelle, conserver le [protocole de la Radeon](../v16/relais-780m.md), le temps sous lequel se situent 99 % des trames, le nombre de trames au-delà de 20,83 ms et le contrôle de la résolution effective sur les quatre parcours.
