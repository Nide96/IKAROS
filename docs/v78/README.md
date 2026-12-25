# Du pont du Carrousel à la rue de Rivoli

En arrivant de la rive gauche, longez le pont du Carrousel à quelques mètres de la chaussée. Visez une des trois grandes arches, traversez la place du Carrousel en laissant la pyramide à droite, puis prenez un des passages du pavillon de Rohan vers la rue de Rivoli. La géométrie autorise ce trajet dans le simulateur. Elle ne décrit ni la réglementation ni les conditions de passage réelles.

## D’où venait le mur

Les deux versions du palais utilisées en vol, de près et à l’horizon, reliaient les pavillons par des façades pleines. Des volumes génériques de la carte occupaient aussi une partie du passage nord. Le mur avait donc une collision. Le [générateur du Louvre](../../tools/paris_louvre.py) remplace ces façades par des piédroits et des voûtes ouverts sur toute leur profondeur. La [préparation du quartier](../../tools/paris_guichets.py) recoupe les volumes en double et écarte 24 arbres qui traversaient les ailes du musée.

| Côté | Grandes ouvertures | Passages latéraux | Points de repère |
| --- | ---: | ---: | --- |
| [Grands Guichets](../../tools/paris_guichets_sud.py), quai François-Mitterrand | 3 | 2 | Refuges, lanternes et arches du côté de la Seine |
| [Pavillon de Rohan](../../tools/paris_guichets_nord.py), rue de Rivoli | 4 | 2 | Portails obliques, voûtes et lanternon |

Les [chaussées et trottoirs](../../tools/paris_guichets_sol.py) remplacent le sol d’origine sur huit dalles. Les collisions, les textures et le relief utilisent les mêmes faces. Le passage piéton situé à l’est du quai a été décalé de 3,70 m dans cette direction pour préserver une place de stationnement déjà présente dans le jeu.

## Ce que les relevés permettent de lire

La sélection locale contient 2 182 875 points des dalles 0650_6863 et 0651_6863 du [LiDAR HD de l’IGN](https://www.ign.fr/institut/programme-lidar-hd-vers-une-nouvelle-cartographie-3d-du-territoire). Elle cale le niveau du sol, les corniches, les toits et les lanternons. Les altitudes dans la scène sont relatives à la Seine. Les niveaux de chaussée retenus avoisinent 6,8 m côté quai et 7,2 m côté Rivoli. Les axes des onze passages proviennent des [contributeurs d’OpenStreetMap](https://www.openstreetmap.org/copyright). Les bordures et traversées sont adaptées du [plan de voirie de la Ville de Paris](https://opendata.paris.fr/).

Les vues [depuis le pont](https://commons.wikimedia.org/wiki/File:Guichets_du_Louvre,_Paris_25_June_2011.jpg), [au pied de la façade](https://commons.wikimedia.org/wiki/File:South_facade_of_the_Grands_Guichets,_Louvre_Museum,_Paris_9_December_2014.jpg) et [depuis la place](https://commons.wikimedia.org/wiki/File:Paris_75001_Place_du_Carrousel_20060829_Guichets_du_Louvre.jpg) complètent les zones masquées depuis le ciel. La [vue du pavillon de Rohan](https://commons.wikimedia.org/wiki/File:Guichets_du_Louvre_nord_depuis_le_Carroussel.jpg) et les [détails des guichets](https://visites-guidees.net/les-guichets-du-louvre-2/) guident les proportions des arcades. Les sculptures et les profondeurs sous les voûtes restent des interprétations. Aucune photographie de référence n’est incluse dans ce quartier.

© IGN, LiDAR HD, Licence Ouverte 2.0. © Ville de Paris et contributeurs d’OpenStreetMap, ODbL 1.0. Voir la [notice de la carte](../../assets/paris/NOTICE.txt) et les [crédits](../../CREDITS.md).

## Reproduction et contrôle

Le jeu lit les ressources préparées hors ligne. Pour refaire cette étape avec les données sources du Louvre, les outils de préparation de Paris et les calques jusqu’aux [Champs-Élysées](../v77/README.md), utiliser `python3 tools/paris_guichets.py --source assets/paris --out DOSSIER_DE_SORTIE`. La reconstruction produit `seine.ikp` et `guichets.ikh`. La cellule du Louvre conserve les structures porteuses aux deux distances. Le calque local apporte les détails et les raccords du sol. Recalculer les volumes de lumière affectés avec `ikaros_local_light` avant d’actualiser les empreintes des cartes.

Le [test CPU des guichets](../../tests/guichets.cpp) vérifie 198 traversées dans les deux sens, 231 contacts au sol, 22 appuis et le raccord avec le pont. Pour le relancer sur le jeu compilé, utiliser `ctest --test-dir build -R '^guichets$' --output-on-failure`.

Sur la Radeon 780M, 35 paires de vues fixes avant et après correction ont été prises sous Vulkan en Extrême 110 % avec TAA. La comparaison locale en retient 20. Un vol FPV en Extrême 150 % emprunte aussi les deux passages. Ces contrôles portent sur le rendu et la continuité du trajet.
