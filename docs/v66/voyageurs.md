# IKAROS 0.23 · Montées et descentes en gare

Sur les 14 voies de service dotées d’un quai, 140 voyageurs se relaient à 70 portes. La gare du Nord, la gare de l’Est, Saint-Lazare, Montparnasse et Austerlitz accueillent des trains régionaux et des express. À Bastille, le métro dessert les deux quais courbes. Le tronçon aérien de la ligne 5 à Austerlitz reste libre de voyageurs, puisqu’il ne comporte aucun quai.

## Observer un échange

Le temps correspond à l’horloge de la scène en secondes. Ces instants concernent la première rame, à la porte arrière de la voiture de tête.

| Lieu | Attente | Descente | Montée | Fermeture |
|---|---:|---:|---:|---:|
| Gare de l’Est | 1,30 | 3,22 | 9,34 | 13,00 |
| Bastille | 1,30 | 3,06 | 6,28 | 8,00 |

Une personne attend à côté de la porte pendant que l’autre sort. Le premier voyageur traverse le marchepied, tourne et s’éloigne le long du quai. L’autre entre à son tour dans le vestibule et accompagne le mouvement de la rame. Les rôles s’inversent au prochain arrêt. Le même voyageur garde ses habits et son identité tout au long des deux trajets.

Les [trajectoires](../../src/voyageurs.hpp) suivent les [horaires et les dimensions des rames](../../src/rail.hpp). Le mouvement des jambes dépend de la distance parcourue à pied. Au retour, le pas reprend depuis la dernière foulée. Le moteur peut retrouver cette pose à tout instant dans une relecture. Le contact avec le drone utilise la vitesse de la personne, y compris dans le virage du métro et sur la pente du marchepied.

Les [portes coulissantes et les passerelles](../../src/rail_render.hpp) occupent des volumes distincts. À Bastille, le plancher du métro domine le quai de 32 cm dans le décor. La passerelle se déploie au-dessus de la bande de vigilance pour adoucir la pente. C’est une adaptation au modèle 3D du jeu. La simulation reste limitée aux vestibules et aux quais, sans circulation dans les couloirs intérieurs ni correspondances entre les gares.

Depuis le quai, on distingue les vitrages de la cloison du fond et le schéma de ligne près des barres de maintien. Les panneaux latéraux se détachent du mur pour éviter le scintillement en vue oblique. Les modèles proches et lointains occupent ensemble 1 017 584 octets de sommets et d’indices. Ces détails sont construits une fois au chargement.

## Contrôles sur CPU

Le [test des voyageurs](../../tests/voyageurs.cpp) suit deux cycles complets. Il vérifie les espacements, la continuité des trajectoires, les gestes à l’arrêt, la vitesse aux contacts, les portes ouvertes et le passage des chaussures sur les marches. Le [test ferroviaire](../../tests/rail.cpp) contrôle aussi les vantaux à mi-course, les contacts sur la pente et le retrait des marchepieds au départ.

```sh
ctest --test-dir build --output-on-failure -R '^(people|rail|voyageurs)$'
```
