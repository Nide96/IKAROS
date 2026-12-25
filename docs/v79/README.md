# Des Halles au pont au Change en FPV

Le départ se fait dans le jardin Nelson-Mandela. Pour voir le quartier en plein écran sur la machine de développement, lancer depuis la racine du jeu la commande suivante.

```sh
./jouer.sh --vulkan --visite-chatelet
```

La visite dure deux minutes en temps simulé. Le drone vole en mode Acro, avec le trafic et les collisions actifs. La touche Échap interrompt la visite. La caméra suit le drone sans coupure. Le profil de contrôle utilise un ciel dégagé, le rendu Moyen dynamique, le TAA et le MSAA 4×. La visite ne fournit pas de mesure de performance.

| Temps | Point de repère |
| --- | --- |
| 0 à 21 s | Passerelle sous la Canopée et voyageurs au-dessus du patio |
| 21 à 42 s | Porte Lescot, fontaine des Innocents et rue Saint-Denis |
| 42 à 51 s | Pavage et terrasses de la rue de la Ferronnerie |
| 51 à 64 s | Entrée de la porte Marguerite-de-Navarre, descente, demi-tour et sortie |
| 64 à 84 s | Sainte-Opportune et traversée de Rivoli |
| 84 à 106 s | Théâtre du Châtelet, parvis ouest puis Théâtre de la Ville |
| 106 à 120 s | Fontaine du Palmier puis recul vers le pont au Change |

## Ce qui a changé

- [La gare et les deux théâtres](navarre.md) ont des volumes recalés sur les relevés. La première volée de la gare est traversable. Les marches sont fixes. Le décor au fond évoque les correspondances, sans accès aux quais.
- [Le sol, le mobilier et la circulation](hallespie.md) distinguent les voies piétonnes des dessertes. Le circuit qui tournait autour de la fontaine du Palmier est retiré. Il reste un fourgon sur chacun des trois circuits de livraison retenus.
- [Les voyageurs et les promeneurs](halles-social.md) suivent des parcours locaux, avec des déplacements sur les paliers, les escaliers et les voies piétonnes. Chaque acteur conserve son identité entre affichage et détection de contacts.

## Contrôles de régression

Le [parcours](../../src/chatelet_course.hpp) fournit des cibles au contrôleur de vol. Le test CPU vérifie 13 passages dans l’ordre et consigne 7 200 positions et orientations, à huit pas de physique par image. Le contrôle de la visite compare cette référence avec la trace produite par le jeu, vérifie le mode plein écran et le périphérique Vulkan actif au début et à la fin.

```sh
cmake --build build --parallel 4 --target chatelet_test navarre_test hallespie_test halles_social_test halles_test coeur_test
ctest --test-dir build -R '^(chatelet|navarre|hallespie.*|halles_social|halles|coeur)$' --output-on-failure
python3 -B -m unittest discover -s tests -p test_chatelet_layers.py
```

Pour reconstruire la carte, générer d’abord le calque de Navarre, puis celui de voirie. Ils partagent la dalle 1904. La dalle 2032 conserve le lit de la Seine sous le pont au Change. Les contacts et les contrôles d’intégrité portent sur les calques chargés ensemble.

Après toute modification des calques, reconfigurer CMake et recalculer la lumière locale de Paris en suivant le [protocole de préparation](../v76/README.md). Si le lecteur commun des cartes a changé, régénérer également la lumière de Perth. Recompiler ensuite le jeu et contrôler le manifeste de distribution.

Les références LiDAR, les dates de prise de vue et les approximations utilisées pour les volumes non observables figurent dans les trois fiches ci-dessus. Les images du simulateur ne sont pas un relevé de terrain.
