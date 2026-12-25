# IKAROS 0.23 · Passants et terrasses

À Paris et à Perth, la distance parcourue règle la cadence des jambes. Le temps de la simulation règle la respiration, les regards et les gestes. Au feu rouge ou sur un quai, un passant peut changer d’appui sans déplacer ses pieds. Deux compagnons se tournent l’un vers l’autre. Certains consultent un téléphone. Un passage bas du drone interrompt le geste, y compris au café.

Les [postures](../../src/street_motion.hpp) sont communes au rendu et aux [contacts](../../src/street_contacts.hpp). La même personne retrouve sa pose quand on revient au même instant du vol. Les vêtements et les petits accessoires sont décoratifs. Les contacts suivent le corps, le sac, la tasse et le parapluie.

## En vol près du trottoir

Les [silhouettes](../../src/people_detail.hpp) varient avec la taille, la coupe du manteau, la coiffure et les accessoires. De près, les passants clignent des yeux et changent d’expression. Les vêtements épousent les coudes et les genoux pliés. Les semelles suivent la pente. La tenue, la direction du regard et les articulations restent cohérentes aux trois niveaux de détail.

Aux [terrasses](../../src/terrace_render.hpp), les clients se répondent, bougent la tête et interrompent leur geste pour boire une gorgée. Près des tables, on distingue les chaises en rotin tressé, le bord cuivré, les soucoupes, les cuillères, le menu et un vase ou une carafe. On peut les voir le long de Rivoli et à Elizabeth Quay. Les [voyageurs](voyageurs.md) utilisent les mêmes postures debout en gare.

## Contrôles CPU

Le [test des passants](../../tests/people.cpp) vérifie les appuis sur pente, la continuité à l’arrêt, le changement de distance et la reproductibilité de 256 personnages par trois météos. Sur l’échantillon par temps sec, les modèles intermédiaires comptent en moyenne 244 triangles et les plus éloignés 131. Le maximum relevé de près, accessoires et météo compris, est de 2 248 triangles.

Le même test compte les sommets et les indices générés en qualité moyenne. Chaque vue correspond à une position et à un instant simulés. Les relevés excluent les bâtiments, les trains et le reste de la rue.

| Élément mesuré | Vues | Triangles par vue en moyenne | Données de géométrie par vue en moyenne |
| --- | ---: | ---: | ---: |
| Voyageurs sur les quais | 504 | 3 942 | 143 033 octets |
| Clients et mobilier des terrasses | 16 | 10 165 | 497 564 octets |

Ces volumes décrivent les maillages construits sur CPU. La consommation totale de mémoire graphique et la fluidité nécessitent une mesure sur la machine de jeu.

```sh
ctest --test-dir build --output-on-failure -R '^(people|crowd|phase6|actor_contacts|voyageurs)$'
```
