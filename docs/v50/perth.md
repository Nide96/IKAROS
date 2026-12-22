# IKAROS 0.21 · Perth et la passerelle d’Elizabeth Quay

En vol libre, sélectionne **Perth · 1 · Elizabeth Quay** et active la ville animée. Suis la passerelle vers la rive est, puis regarde le sentier entre les arbres et les bancs. Les huit marcheurs du tablier sont toujours là. Dix-huit autres personnes se déplacent désormais sur la rive.

## Transition à 26 secondes

La [démo](../../src/city_routes.hpp) passe du panorama à une rue sous la pluie. Les anciennes traces montrent que les huit dalles et les ombres étaient déjà prêtes à cet instant. Deux modifications réduisent le travail de rendu de la ville sous Vulkan.

- Le [calcul de la rive](../../src/gpu/reflection.hpp) vérifie que les deux triangles complémentaires de chaque carré de terrain sont présents au-dessus de l’eau. La première vue de rue est entourée de 361 m de sol vérifié. Le rendu du reflet se limite aux lignes de l’écran susceptibles de montrer l’eau, avec une marge pour les vagues et le filtrage. La plage complète reste accessible sur les quais et dans les zones incertaines.
- Les [bâtiments proches](../../src/gpu/city.hpp) participent au calcul de profondeur avant la coloration des façades. Le niveau de détail est celui de la vue principale. Les surfaces cachées peuvent ainsi être écartées plus tôt.

Les [extraits des quatre vols](perth.csv) conservent les temps de trame autour de la transition. Les séries A et B proviennent des [essais initiaux](README.md#mesures-vulkan-sur-radeon-780m). La série C inclut le correctif et les trois nouveaux parcours. La série D ajoute un geste plus progressif au redémarrage des duos.

| Série | Image 1 560, limiteur inclus (ms) | Travail avant limitation (ms) | Travail maximal dans les 60 images à partir de la transition (ms) | 1 % bas sur le vol (i/s) |
|---|---:|---:|---:|---:|
| A | 21,42 | 21,36 | 21,36 | 58,34 |
| B | 20,74 | 20,70 | 20,70 | 58,61 |
| C | 16,67 | 9,26 | 11,78 | 59,83 |
| D | 16,67 | 9,41 | 11,90 | 59,91 |

Le programme lancé par le [relais du ThinkPad](../v16/relais-780m.md) contrôle le périphérique au démarrage puis dans chaque rapport. Les mesures portent sur **AMD Radeon 780M Graphics (RADV PHOENIX)**, Vulkan sous Wayland, en profil Moyen à 60 i/s, 1 920 × 1 200, TAA, MSAA 4× et météo variable. Chaque série comprend un passage de 30 secondes. La scène et les reflets restent à 100 % de résolution. La première image après 26 secondes conserve le même niveau de détail, 22 véhicules proches et les huit dalles réutilisées.

Le travail correspond au temps relevé côté processeur jusqu’à la fin du rendu, hors acquisition et limiteur. Ce protocole mesure un délai de bout en bout. Les deux optimisations ont été activées ensemble et leur contribution individuelle reste inconnue.

Lors des deux passages après correction, aucune des 1 800 images par trajet de Perth ne dépasse 16,67 ms de travail avant limitation. La série D atteint 59,99 i/s en moyenne et un intervalle maximal de 16,74 ms, limiteur inclus. Les trois premières images de rue prennent 16,67 ms chacune, contre 20,74, 18,86 et 17,09 ms dans la série B. Ces valeurs décrivent les vols mesurés sur ce ThinkPad.

## Les passants du pont

La carte contenait 18 personnages fixes sur la rive est. Au chargement, le [lecteur](../../src/perth.hpp) vérifie leur empreinte et écarte leurs 1 188 triangles du rendu et des collisions. Les positions des autres secteurs restent inchangées. Le fichier de carte distribué reste intact. Avec les données originales de conversion disponibles, `python3 tools/perth_pack.py --east-bank` retrouve les 20 plages de sommets et leur empreinte sans réécrire la carte.

Les [trois nouveaux circuits](../../src/water_motion.hpp) réutilisent la marche, les arrêts, l’évitement et les réactions au drone. Pendant les haltes, le regard, l’appui du corps et les gestes évoluent selon la personne. Le dessin et les contacts partagent la pose. Deux captures hors chronométrage, `-pont` et `-pont-suite`, montrent la même vue à 1,35 s et à 3,10 s.

## Contrôles sur CPU

- [Essai au pont](../../tests/gpu_perth_life.cpp) sur une minute à 120 pas par seconde. Les 18 promeneurs parcourent chacun plus de 40 m et reprennent la marche 56 fois au total. Le test vérifie les gestes lors de la reprise, la suppression des anciennes collisions et la présence du lampadaire.
- [Contrôle des contacts](../../tests/actor_contacts.cpp) sur les 62 promeneurs des quais à quatre instants, avec et sans animation.
- [Parcours étendu](../../tests/crowd.cpp) sur 124 000 positions à Perth et 468 000 à Paris. À Perth, l’espacement minimal mesuré entre les centres est de 82,4 cm. L’écart vertical maximal au sol atteint 9,8 mm dans cet échantillon.
- [Visibilité](../../tests/gpu_city.cpp) des bâtiments proches et des reflets, y compris au bord du fleuve. Les 53 tests CTest et 46 tests Python réussissent.

Depuis la racine du dépôt, après compilation, les commandes suivantes reproduisent les contrôles sans solliciter le GPU.

```sh
ctest --test-dir build --output-on-failure --parallel 4
python3 -B -m unittest discover -s tests -p 'test_*.py'
build/crowd_test --sweep
```
