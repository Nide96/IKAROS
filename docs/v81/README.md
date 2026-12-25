# De Rivoli à la Seine · IKAROS 0.31.0

[Galerie du jeu](../media/paris-031/README.md) · [Les Halles et Châtelet](../v79/README.md) · [Le Marais](../v80/README.md)

Du pont Neuf à Morland, la visite relie onze secteurs en **4,21 km**. Pour retrouver les façades, regarder les pignons depuis le milieu de la rue François-Miron. Pour les passages, descendre au niveau de la chaussée avant d’arriver au Village Saint-Paul. À la place des Vosges, suivre les briques rouges sur la gauche en venant des Francs-Bourgeois.

## Carnet de vol

| Temps simulé | Lieu | Détail à repérer |
| --- | --- | --- |
| 0 min 00 | Pont Neuf et [quai de la Mégisserie](releves.md#quai-de-la-mégisserie) | Éventaires, sachets de graines et stores des boutiques face à la Seine |
| 1 min 10 | [Rue François-Miron](miron.md) | Pignons des deux maisons en bois, Ourscamp et façade de Beauvais |
| 1 min 34 | [Hôtel de Chalon-Luxembourg](asnier.md) | Descente entre les lucarnes et la cour |
| 1 min 51 | [Hôtel de Sens](sens.md) | Jardin de la bibliothèque Forney, porche, tourelle et cour |
| 2 min 15 | [Rue Charlemagne](releves.md#rue-charlemagne) | Tour, mur d’enceinte et terrain de sport |
| 2 min 41 | [Village Saint-Paul](village.md) | Commerces et porches entre les cours |
| 3 min 02 | [Rue Éginhard](passages.md) | Passage sous l’immeuble, grille et fontaine |
| 3 min 29 | [Place des Vosges](releves.md#place-des-vosges) | Entrée depuis les Francs-Bourgeois et sortie vers le Pas-de-la-Mule |
| 4 min 13 | Bastille | Virage près de la colonne de Juillet et descente vers l’Arsenal |
| 4 min 41 à 5 min 26 | [Morland](morland.md) | Jardin, halle puis passage voûté vers la Seine |

## Comment le quartier est construit

Le circuit réutilise le Louvre, l’Hôtel de Ville, Bastille et les autres repères déjà présents. Le travail de détail se concentre sur les éléments génériques qui subsistaient entre Rivoli et la Seine. Les huit nouveaux calques de ce secteur sont chargés dans l’[ordre de la carte](../../src/metro.hpp). Les édifices déjà traités gardent leur géométrie, sauf les raccords nécessaires aux passages. La correction des deux rues de la place des Vosges est intégrée directement au calque de la place.

Le [LiDAR HD de l’IGN](https://geoservices.ign.fr/lidarhd) sert à mesurer les altitudes et les profils. Les emprises et itinéraires s’appuient sur les données © [contributeurs d’OpenStreetMap](https://www.openstreetmap.org/copyright). Les photos aident à interpréter les détails invisibles du ciel. Les ouvertures sous les immeubles, les sculptures, les boutiques et certaines hauteurs sont des restitutions. Une porte ouverte dans le jeu ne renseigne pas sur son accès réel.

Le rendu Vulkan utilise [six nouvelles zones de lumière indirecte](lumiere.md) sur ce parcours. L’[audit des voies](passages.md) distingue les passages libres, les impasses réelles et les galeries au nord de Rivoli qui restent à examiner.

## Contrôles reproductibles

Après compilation, depuis la racine du projet, ces contrôles vérifient les collisions et la trajectoire sur CPU.

```sh
ctest --test-dir build --output-on-failure -R '^(reperes|sens|miron|morland|village|asnier|passages|rive_sites|rivedroite|gpu_city|gpu_local)$'
build/rivedroite_test --trace /tmp/ikaros-rive-droite.csv
```

La [trajectoire](../../src/rivedroite_course.hpp) couvre 19 560 images et 156 480 pas physiques à 480 Hz. Le [test](../../tests/rivedroite.cpp) impose 18 points de passage. Le [contrôle des surfaces](../../tests/gpu_city.cpp) détecte les triangles superposés dans les décors détaillés. Il s’exécute sur CPU.

Pour inspecter la même trajectoire à l’écran sur la machine de développement compatible avec le mode de vérification, utiliser `./jouer.sh --vulkan --visite-rivedroite`. La visite est en caméra FPV, mode Acro, circulation active et ciel dégagé. Échap l’interrompt. Le temps simulé et le nombre d’images servent à comparer les trajectoires. Ils ne mesurent pas la fluidité du rendu.

## Vol de contrôle de la 0.31.0

Sur Radeon 780M avec RADV et Wayland, le parcours est allé du pont Neuf à la Seine en plein écran, en 1 920 × 1 200, profil Moyen dynamique, MSAA 4× et TAA. Les 19 560 images sont restées au premier plan. La trace complète des positions et des commandes est identique octet par octet à la référence CPU. Cette vérification porte sur le pilotage et les passages. Les [captures fixes](../media/paris-031/README.md) utilisent séparément le profil Extrême 150 %.
