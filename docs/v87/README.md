# Cinq défis FPV sous les verrières de Paris

[Grand-Cerf et Bourg-l’Abbé](../v85/vol.md) · [Panoramas, Jouffroy et Verdeau](../v86/vol.md)

## Essayer le slalom des Panoramas

Dans le lanceur, choisis **Vol → Paris → Défis chrono → Parcours**. Autre accès depuis la carte des départs de Paris, touche **M** dans le lanceur. Sélectionne le **47**, appuie sur **X**, puis choisis **Démarrer**.

Pour partir de la rue Saint-Marc en vol libre, lance la commande suivante puis appuie sur **F4** pour passer au défi.

```sh
./jouer.sh --vulkan --extreme-110 --paris 47
```

Le drone attend en stationnaire en **Sport FPV sans vent**. Traverse la porte turquoise pour démarrer le chrono. Chez Stern, la deuxième porte est à 29 m, un mètre plus bas et 1,15 m à gauche de la première. Anticipe le retour à droite pour la troisième. Le chrono s’arrête au passage de la quatrième.

## Choisir son défi

Remplace 47 dans la commande par le numéro de ton choix. Les distances sont mesurées sur l’axe entre le premier et le dernier anneau. Les temps limites incluent l’égalité.

| Départ et défi | Distance | Bronze | Argent | Or | Manœuvre |
| --- | ---: | ---: | ---: | ---: | --- |
| 45 · Grand-Cerf · Passerelles | 98 m | 9,4 s | 6,6 s | 5,4 s | Plonge sous les passerelles, puis remonte avant la rue Saint-Denis. |
| 46 · Bourg-l’Abbé · Sprint | 34 m | 3,3 s | 2,4 s | 2,1 s | Sors du coude de Palestro et redresse sous la voûte. |
| 47 · Panoramas · Slalom | 101 m | 9,7 s | 6,7 s | 5,5 s | Alterne gauche et droite dans des portes de 1,06 m de diamètre. |
| 48 · Jouffroy · Horloge | 77 m | 7,4 s | 5,2 s | 4,4 s | Monte vers l’horloge, redescends vers le carrelage et freine avant l’hôtel. |
| 49 · Verdeau · Bouquinistes | 64 m | 6,2 s | 4,4 s | 3,7 s | Descends côté Farfouille avant de remonter entre les libraires. |

Chaque défi suit un seul sens dans la partie rectiligne du passage. Les cinq passages restent traversables en vol libre dans les deux sens. Pour essayer les deux virages et les dix marches de Jouffroy, quitte le défi avec **F4**. Pour observer une traversée complète aller-retour, utilise `./jouer.sh --vulkan --visite-boulevards` ou `./jouer.sh --vulkan --visite-passages` pour les deux galeries de part et d’autre de la rue Saint-Denis.

## Progresser et partager un temps

- **R** reprend le secteur en cours. La tentative devient assistée et ne peut plus battre ton record.
- **Entrée** au bilan relance une tentative complète. Le chrono, les médailles et le fantôme personnel sont partagés entre Vulkan et OpenGL.
- Après un parcours complet sans assistance, **E** ou **R1 / RB** exporte le fantôme au bilan Vulkan ou dans la Blackbox OpenGL. Dépose le fichier `.ikg` de `runs/partage/` sur le lanceur pour le suivre. [Guide des fantômes](../v71/README.md).

## Intégration et contrôles

Les cinq [parcours](../../src/city_trials.hpp) ont chacun une clé de record distincte. Les cinq défis précédents et les 44 premiers départs parisiens conservent leurs identifiants. Le jeu propose désormais huit défis à Paris et deux à Perth. Le Val d’Or conserve ses propres exercices. Les départs 45 à 49 réutilisent les sols et les collisions des calques 102 et 103.

Le [test de pilotage](../../tests/trial_times.cpp) refait les trois vols de référence par parcours à 480 Hz. Les temps de référence proviennent du pilote de contrôle. Ils servent à fixer les seuils et ne sont pas des records de joueur. Les essais couvrent aussi les reprises de secteur, les sorties de couloir et la relecture des fantômes. Les films du lanceur durent 60 images par départ.

Les captures des défis montrent des vols de contrôle hors classement. La mesure en plein écran concerne l’aller-retour automatique en Acro de la révision précédente, avant l’ajout des portes.
