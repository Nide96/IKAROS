# IKAROS 0.23 · Anticiper les quartiers à Paris et Perth

Quand le drone tourne autour d’un monument, les prochains bâtiments se trouvent souvent à l’intérieur du virage. La [prévision de trajectoire](../../src/gpu/prefetch.hpp) suit les changements de direction de la vitesse au sol. Tourner la caméra sur place laisse cette prévision inchangée. Le moteur évalue le milieu et la fin d’un arc de trois secondes, limité à 192 m. Il oublie le virage après une coupure, un demi-tour brusque ou un saut dans une relecture.

Les [deux décodeurs de géométrie](../../src/gpu/city.hpp) privilégient les secteurs qui vont entrer dans le champ de chargement, en gardant une marge pour deux recentrages de 32 m et pour la montée. Un décodeur qui travaille loin du drone peut terminer en arrière-plan pendant un recentrage. Le moteur attend encore si un secteur devient indispensable à l’image. Les secteurs visibles conservent leurs distances de détail et leur marge de rétention.

À la jonction de quatre quartiers, le moteur prépare les [textures](../../src/gpu/textures.hpp) de la première bande traversée, chaussée et photo aérienne comprises, avant d’entamer la suivante. Une coupe prévue par le pilote peut réserver des emplacements pour le point d’arrivée. La préparation se limite à une tuile par image, hors changement d’atlas. Les réserves gardent leur capacité de 20 tuiles aériennes et 36 tuiles de voirie à Paris, 48 de voirie à Perth. Si une téléportation surprend le chargeur, il lit les tuiles manquantes avant d’afficher le nouveau quartier.

## Comparaison sur CPU

Le [test de relecture](../../tests/gpu_districts.cpp) compare la stratégie précédente et la nouvelle aux mêmes positions. Il contrôle les identifiants de tous les secteurs actifs et les sommes CRC32 des tuiles de l’atlas à chaque échantillon. Les textures proviennent des archives du jeu. Pour la géométrie, le test simule la disponibilité d’une page préparée par image, sans chronométrer les deux décodeurs.

Le parcours complet regroupe neuf trajets échantillonnés à 15, 30 et 60 Hz. Il comprend deux boucles de la Seine et d’Elizabeth Quay avec leurs coupes, un passage à Rivoli et, dans chaque ville, une orbite, un huit et un slalom. Les comptes excluent le remplissage initial.

| Sur les 27 lectures | Avant | Après |
|---|---:|---:|
| Pages de géométrie préparées à l’avance dans le modèle | 8 694 | 3 317 |
| Pages de géométrie requises immédiatement dans le modèle | 10 | 3 |
| Tuiles de texture préparées à l’avance | 5 524 | 3 109 |
| Tuiles de texture lues immédiatement | 32 | 26 |

Les secteurs actifs et les sommes de contrôle des atlas concordent à chaque instant. Les trois parcours intégrés au jeu conservent zéro chargement immédiat après le départ aux trois fréquences. Les chargements restants concernent les manœuvres synthétiques.

Deux contrôles supplémentaires couvrent les sauts libres entre 14 instants par ville et une traversée diagonale à Paris. Les sauts libres nécessitent encore des lectures immédiates. Dans le virage parisien, les treize images disponibles suffisent désormais à préparer la première bande, ce qui supprime les trois lectures immédiates observées auparavant.

Ces comptes mesurent le travail demandé au chargeur. Les [mesures sur la Radeon 780M](README.md) portent sur le jeu complet et ne permettent pas d’isoler le coût de cette seule modification.

Depuis la racine du jeu, après compilation des tests, la commande suivante lance les vérifications courtes puis la comparaison complète.

```sh
ctest --test-dir build --output-on-failure -R '^(gpu_city|gpu_districts|gpu_textures)$'
./build/gpu_districts_test --sweep
```
