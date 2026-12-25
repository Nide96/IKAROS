# IKAROS 0.23 · Voyageurs en gare

La mise en scène comprend 70 voyageurs répartis sur 14 voies de Paris. Les quais de la gare du Nord, de la gare de l’Est, de Saint-Lazare, de Montparnasse et d’Austerlitz accueillent des personnes seules et des binômes. À Bastille, les deux quais du métro suivent le tracé courbe du viaduc. La section aérienne sans quai à Austerlitz reste libre.

Les [parcours](../../src/voyageurs.hpp) suivent les positions des portes et le temps de chaque [rame](../../src/rail.hpp). Les voyageurs s’avancent à son arrivée et s’arrêtent sur le côté de la porte, en laissant le passage libre. Un compagnon rejoint l’autre avec un léger décalage. Pendant l’attente, certains consultent leur téléphone ou suivent la rame du regard. Après le départ ils reviennent vers leur point d’attente. Ils restent sur le quai durant tout le cycle. La montée à bord et le transport des voyageurs dans la rame restent hors de cette séquence.

La distance parcourue pilote le pas. La respiration, les mouvements des mains et les regards continuent pendant les pauses. Les personnages emploient les mêmes positions et les mêmes vitesses pour le rendu, la relecture et les contacts avec le drone.

Le [test CPU des voyageurs](../../tests/voyageurs.cpp) échantillonne chaque parcours à 51 positions et contrôle les structures au-dessus du quai. Il parcourt ensuite un cycle complet de la ligne la plus longue par pas de 125 ms pour vérifier la continuité, les espacements et la séparation avec les rames. Toutes les deux secondes, une sonde compare la vitesse reçue au contact à celle du piéton.

```sh
ctest --test-dir build --output-on-failure -R '^voyageurs$'
```
