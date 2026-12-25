# Le Marais en FPV

La visite part de la place de la République. Elle descend dans les rues commerçantes du Haut Marais, traverse les cours des musées et rejoint la place des Vosges en passant par les deux porches de l’hôtel de Sully. Sur la machine de développement, lancer depuis la racine du jeu la commande suivante.

```sh
./jouer.sh --vulkan --visite-marais
```

Le trajet fait **2,83 km en quatre minutes de simulation**. Le contrôleur pilote le drone en mode Acro, avec les contacts et la circulation actifs. La vue FPV reste attachée au drone. Taper Échap pour interrompre le vol. Le profil de contrôle utilise le plein écran, un ciel dégagé, le rendu Moyen dynamique, le TAA et le MSAA 4×. Le plafond de 60 images par seconde est un réglage. La visite ne chronomètre pas le rendu.

## Carnet de vol

| Temps simulé | À regarder |
| --- | --- |
| 0 min 00 à 0 min 25 | Décollage de République, virage au-dessus du square du Temple |
| 0 min 25 à 0 min 52 | Rue de Bretagne, étals du marché des Enfants-Rouges, rue Charlot et Debelleyme |
| 0 min 52 à 1 min 27 | Jardin du musée Picasso, cour de l’hôtel Salé et sortie par la porte cochère |
| 1 min 27 à 2 min 09 | Rue de Sévigné, bronze de Louis XIV, jardins et galeries de Carnavalet |
| 2 min 09 à 2 min 40 | Francs-Bourgeois puis rue Vieille-du-Temple |
| 2 min 40 à 3 min 13 | Rue des Rosiers, pâtisserie jaune, file devant l’As du Fallafel et rue Pavée |
| 3 min 13 à 3 min 36 | Piste cyclable à double sens, parvis de Saint-Paul-Saint-Louis et rue Saint-Antoine |
| 3 min 36 à 4 min 00 | Cour de Sully, jardin, passage de l’orangerie et sortie sous les arcades de la place des Vosges |

## Les trois chantiers

1. **Patrimoine.** Les [deux musées et le marché](maraisnord.md) et [Saint-Paul-Saint-Louis et Sully](maraissud.md) ont des silhouettes, des cours et des seuils qui suivent les relevés. À Saint-Paul, les trois portes desservent un vestibule. Le reste de la nef ne se visite pas. À Sully, le jardin et la cour sont sur deux axes distincts. La fontaine Wallace est dans le jardin nord de Carnavalet, visible en vol libre. La galerie aérienne emprunte le passage sud.
2. **Rues et circulation.** Le [travail de voirie](maraisrues.md) reprend les niveaux de 24 dalles et les raccords aux porches. On trouve notamment 28 vitrines et 12 terrasses. Un circuit de sept conducteurs qui coupait par un accès piéton de la rue Debelleyme et six places de stationnement en conflit ont été retirés. L’écart absolu médian des 222 stations de contrôle avec le sol LiDAR vaut 3,2 cm. La plus grande différence atteint 13,7 cm.
3. **Vie du quartier.** Les [274 piétons et 17 cyclistes supplémentaires](marais-vie.md) incluent des visiteurs des deux musées et deux files liées aux commerces. Les passants utilisent 32 circuits et les cyclistes une liaison bidirectionnelle. Les quatre allées du square Louis-XIII sont recalées. L’écart médian au LiDAR reste inférieur à 1 cm pour chacune des allées, avec des écarts locaux plus importants. Les douze bancs du square et un banc de Sully suivent le nouveau terrain.

Les positions et les hauteurs sont locales à la carte d’IKAROS. Les volumes, l’ornementation, les intérieurs des commerces et les personnages sont des interprétations. Les photos de référence et les mesures sont documentées dans chaque fiche. Les fichiers sources des photos et les nuages de points ne sont pas inclus dans le jeu.

## Lumière et composition de la carte

Les cinq volumes de lumière indirecte de Bretagne, Thorigny, Sévigné, Rosiers et Sully s’ajoutent à ceux des Halles et de Rivoli. Le moteur charge 14 880 792 octets de données de lumière locale à Paris, soit 5 073 672 octets supplémentaires. C’est la taille des données décodées par le moteur. Elle ne représente pas la consommation totale de la mémoire vidéo du jeu. Le [contrôle d’éclairage](../../tests/local_bake.cpp) échantillonne les seuils et les zones à découvert.

La reconstruction reprend le [relief de la place des Vosges](marais-vie.md#le-relief-du-square-louis-xiii), puis le [sud](maraissud.md), les [rues](maraisrues.md), enfin le [nord](maraisnord.md). Les reprises de dalles communes doivent conserver les faces de sol et les registres de collision antérieurs. On recalcule ensuite les appuis du mobilier et les profils de marche. Les trois nouveaux calques ajoutent 73 blocs aux 52 691 blocs précédents. La carte terminée en contient 52 764.

Après une retouche de géométrie, reconfigurer CMake avant de recalculer la lumière. Pour vérifier le résultat hors du répertoire des ressources, utiliser les commandes ci-dessous. Le générateur ne requiert pas de GPU.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4 --target ikaros_local_light
mkdir -p .work/controle-marais/lumiere
build/ikaros_local_light paris .work/controle-marais/lumiere 6
for zone in rivoli halles bretagne thorigny sevigne rosiers sully; do
    cmp ".work/controle-marais/lumiere/$zone.ikz" "assets/light/$zone.ikz" || exit 1
done
```

Si le lecteur commun des cartes a changé, vérifier également le volume `quay.ikz` de Perth. Pour distribuer des cartes modifiées, renouveler les volumes concernés et leurs empreintes, puis contrôler le manifeste de distribution.

## Contrôles de régression

```sh
cmake --build build --parallel 4
ctest --test-dir build -R '^(marais.*|paris_assets|furniture|local_bake|gpu_local)$' --output-on-failure
ctest --test-dir build -j4 --output-on-failure
PYTHONPATH=tools python3 -B -m unittest discover -s tests
sha256sum --quiet -c packaging/linux/SHA256SUMS
```

Le [test CPU du parcours](../../tests/marais.cpp) contrôle 21 passages dans l’ordre et la continuité de 14 400 états de vol. Chaque état suit huit pas de physique à 480 Hz. La visite sur le [relais de la 780M](../v16/relais-780m.md) contrôle la caméra embarquée, le périphérique Vulkan choisi et la correspondance avec ces états. Les vues fixes sont calculées séparément en Extrême 150 % avec un cadrage identique avant et après. Les captures FPV suivent les commandes du même [contrôleur](../../src/marais_course.hpp).

## Vérification du 25 décembre 2026

Un passage sur le ThinkPad a parcouru 2 826,85 m, de jour, avec la ville animée. Les trois contrôles de périphérique ont identifié AMD Radeon 780M Graphics, RADV PHOENIX, sous Wayland. Les 14 400 images en plein écran à 1 920 × 1 200 sont restées au premier plan. La trace de vol produite par le jeu et la référence CPU ont la même empreinte SHA-256, `dbe743a555aea78a260e3f73ebe25065211d3b4d54c4d584812b6c89b1d116cd`. La comparaison porte sur les positions, les orientations, les vitesses et les commandes. Elle ne compare pas les pixels du rendu.

Les 121 tests C++ et les 160 tests Python ont réussi. Les 55 cadrages fixes et les 116 vues embarquées ont été vérifiés sur la Radeon en qualité Extrême 150 %, avec un calcul interne à 2 880 × 1 800 et une sortie à 1 920 × 1 200. La galerie locale retient 21 paires avant/après, 26 instants du vol et six vues de détail.
