# IKAROS 0.23 · Voitures et vélos

## Circulation à Paris et Perth

Les douze teintes du parc ordinaire correspondent maintenant à douze profils de carrosserie. Les berlines, coupés, utilitaires et breaks se distinguent par la pente des vitres, le pavillon, les montants et les roues. Les exemplaires proches montrent les lignes de portes, des plaques fictives, les projecteurs et les essuie-glaces. Le vitrage teinté laisse deviner les sièges par projection du regard dans le repère du véhicule. Cette approximation ne simule aucun occupant.

Les [modèles de route](../../src/paris_transport.hpp) et les [navettes](../../src/paris_vans.hpp) gardent leurs points d’appui et les mêmes lots de dessin. Les phares, clignotants, réflecteurs et le troisième feu stop sont séparés. Les clignotants anticipent les virages marqués à partir de la trajectoire prévue. L’avant braque selon la courbure locale, avec une limite de 0,12 radian pour rester dans le volume de contact. Les véhicules garés restent éteints.

Les roues et clignotants utilisent des tours entiers ajoutés à l’angle de rendu. La distance parcourue, le signal de freinage et les identifiants de suivi temporel conservent leurs valeurs. Le format reste de 32 octets par véhicule. [Vulkan](../../src/gpu/actor.vert) et [OpenGL](../../src/paris_animation.hpp) décodent la même pose. La 2 CV utilise ses propres essieux et une enveloppe de contact de 3,84 × 1,50 × 1,60 m.

## La piste de Rivoli

Les 58 [cyclistes](../../src/paris_cycles.hpp) se répartissent entre conduite sportive, déplacements urbains avec sac et posture intermédiaire. Les épaules compensent le transfert de poids du bassin. Les yeux, la jugulaire, les tenues, les commandes de frein, les rayons, les garde-boue et la chaîne se précisent quand le drone s’approche. La [pose commune](../../src/cycle_pose.hpp) conserve les deux mains sur le guidon et synchronise les jambes, les pieds et les pédales avec les collisions.

Les trajectoires, la gestion des files et les priorités continuent d’utiliser les circuits locaux du jeu. La sélection des détails n’intervient pas dans les horaires de circulation. Les trois postures de vélo concernent la piste parisienne déjà présente.

## Contrôles fonctionnels

- [mobility](../../tests/mobility.cpp) balaie les braquages, les clignotants et les gabarits. Les quatorze modèles ordinaires contrôlés restent sous 1 700 triangles de près et 300 au loin. La 2 CV est mesurée séparément.
- [gpu_vans](../../tests/gpu_vans.cpp) contrôle aussi les axes de roues et l’emplacement des optiques. [gpu_cycles](../../tests/gpu_cycles.cpp) compare les coudes du maillage et les impacts à Rivoli.
- [actor_contacts](../../tests/actor_contacts.cpp) et [phase6](../../tests/phase6.cpp) couvrent les réactions au drone et la position des articulations. Ces vérifications fonctionnent sur CPU.

```sh
ctest --test-dir build --output-on-failure -R '^(mobility|gpu_vans|gpu_cycles|gpu_traffic|actor_contacts|phase6)$'
```
