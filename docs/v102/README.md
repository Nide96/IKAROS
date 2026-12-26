# Paris · Départs et arrivées en gare

En vol libre, les douze rames des cinq terminus desservent chacune une voie. À Saint-Lazare, à l’heure zéro de la simulation, un régional ferme ses portes et démarre après 3 secondes. Sur l’autre voie, une rame arrive à quai après 16 secondes.

| Gare | Prolongements des voies actives | Durée d’un aller-retour, arrêts compris |
|---|---|---|
| Nord | 140, 85 et 310 m | 90 à 130 s |
| Est | 220, 135 et 160 m | 95 à 117 s |
| Saint-Lazare | 460 et 220 m | 101 à 149 s |
| Montparnasse | 470 et 470 m | 159 à 165 s |
| Austerlitz | 65 et 440 m | 100 à 157 s |

Les rames restent à quai 15 secondes pour la montée et la descente. Elles atteignent au maximum 37,8 km/h, dégagent complètement le quai, freinent et changent de cabine après un arrêt de 6 secondes en bout de parcours. Les feux, les portes, les voyageurs et les contacts suivent la même horloge. Les voies de raccordement de Saint-Lazare sont décoratives. Les trains effectuent des navettes locales sans rejoindre les autres gares. Les tracés et horaires sont approximatifs.

À Montparnasse, les deux voies actives passent sous la dalle dans le sens opposé à celui des anciens butoirs. À Austerlitz, l’express a échangé sa voie avec une rame garée. Le régional de trois voitures peut dégager le quai sur la courte section disponible.

## Reconstruction et contrôle sur CPU

Depuis la racine du projet, dans l’environnement Python de la carte de Paris, le générateur reprend les positions et altitudes de [la simulation](../../src/rail.hpp). Il produit [faisceaux.ikh](../../assets/paris/faisceaux.ikh) après ruesfin.ikh.

```sh
c++ -std=c++20 -Isrc tools/rail_paths.cpp -lglm -o /tmp/rail_paths
/tmp/rail_paths | python tools/paris_faisceaux.py
cmake --build build --parallel 4 --target rail_test gares_test voyageurs_test
ctest --test-dir build -R '^(rail|gares|voyageurs)$' --output-on-failure
```

Le contrôle ferroviaire balaie les caisses et vérifie que les bogies suivent les rails. Il contrôle aussi les sens de marche, les contacts, les vitesses, le dégagement des quais et la fermeture des portes. Le parcours FPV couvre les cinq arrivées. La mesure Radeon publiée dans [le bilan précédent](../v101/README.md) précède ces prolongements.
